#include <audio_decoder.hpp>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
}

#include <cstdio>
#include <cstring>


AudioDecoder::AudioDecoder(std::string path)
    : path_          (std::move(path))
    , formatCtx_     (nullptr)
    , codecCtx_      (nullptr)
    , audioStreamIndex_(-1)
    , swrCtx_        (nullptr)
    , outputSampleRate_(0)
    , outputChannels_  (0)
    , packet_        (nullptr)
    , tempFrame_     (nullptr)
    , resampledFrame_(nullptr)
    , hasAudio_      (false)
    , finished_      (true)
    , opened_        (false)
{
}


AudioDecoder::~AudioDecoder()
{
    close();
}


bool AudioDecoder::open()
{
    close();

    if (avformat_open_input(&formatCtx_, path_.c_str(), nullptr, nullptr) < 0)
    {
        return false;
    }

    if (avformat_find_stream_info(formatCtx_, nullptr) < 0)
    {
        close();
        return false;
    }

    const AVCodec* codec = nullptr;
    audioStreamIndex_ = av_find_best_stream(
        formatCtx_, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0
    );

    if (audioStreamIndex_ < 0 || !codec)
    {
        hasAudio_ = false;
        opened_   = true;
        return true;
    }

    codecCtx_ = avcodec_alloc_context3(codec);
    if (!codecCtx_)
    {
        close();
        return false;
    }

    AVStream* audioStream = formatCtx_->streams[audioStreamIndex_];

    if (avcodec_parameters_to_context(codecCtx_, audioStream->codecpar) < 0)
    {
        close();
        return false;
    }

    codecCtx_->pkt_timebase = audioStream->time_base;

    if (avcodec_open2(codecCtx_, codec, nullptr) < 0)
    {
        close();
        return false;
    }

    if (!initSwresample(codecCtx_))
    {
        close();
        return false;
    }

    packet_ = av_packet_alloc();
    tempFrame_ = av_frame_alloc();
    resampledFrame_ = av_frame_alloc();

    if (!packet_ || !tempFrame_ || !resampledFrame_)
    {
        close();
        return false;
    }

    hasAudio_ = true;
    finished_ = false;
    opened_   = true;

    printf("[AudioDecoder] codec : %d Hz  %d ch  fmt=%d\n",
           codecCtx_->sample_rate,
           codecCtx_->ch_layout.nb_channels,
           codecCtx_->sample_fmt);
    printf("[AudioDecoder] output: %d Hz  %d ch  float interleaved\n",
           outputSampleRate_, outputChannels_);

    return true;
}


bool AudioDecoder::initSwresample(AVCodecContext* codecCtx)
{
    outputSampleRate_ = codecCtx->sample_rate;
    if (outputSampleRate_ <= 0) outputSampleRate_ = 48000;

    outputChannels_ = codecCtx->ch_layout.nb_channels;
    if (outputChannels_ <= 0) outputChannels_ = 2;

    AVChannelLayout outLayout;
    av_channel_layout_default(&outLayout, outputChannels_);

    int result = swr_alloc_set_opts2(
        &swrCtx_,
        &outLayout,
        AV_SAMPLE_FMT_FLT,
        outputSampleRate_,
        &codecCtx->ch_layout,
        codecCtx->sample_fmt,
        codecCtx->sample_rate,
        0,
        nullptr
    );

    av_channel_layout_uninit(&outLayout);

    if (result < 0 || !swrCtx_)
    {
        return false;
    }

    if (swr_init(swrCtx_) < 0)
    {
        swr_free(&swrCtx_);
        swrCtx_ = nullptr;
        return false;
    }

    return true;
}


void AudioDecoder::close()
{
    if (resampledFrame_)
    {
        av_frame_free(&resampledFrame_);
        resampledFrame_ = nullptr;
    }

    if (tempFrame_)
    {
        av_frame_free(&tempFrame_);
        tempFrame_ = nullptr;
    }

    if (packet_)
    {
        av_packet_free(&packet_);
        packet_ = nullptr;
    }

    if (swrCtx_)
    {
        swr_free(&swrCtx_);
        swrCtx_ = nullptr;
    }

    if (codecCtx_)
    {
        avcodec_free_context(&codecCtx_);
        codecCtx_ = nullptr;
    }

    if (formatCtx_)
    {
        avformat_close_input(&formatCtx_);
        formatCtx_ = nullptr;
    }

    audioStreamIndex_ = -1;
    outputSampleRate_ = 0;
    outputChannels_   = 0;
    hasAudio_  = false;
    finished_  = true;
    opened_    = false;
}


bool AudioDecoder::hasAudio() const
{
    return hasAudio_;
}


bool AudioDecoder::readFrame(AudioFrame& frame)
{
    frame.clear();

    if (!opened_ || !hasAudio_ || finished_)
    {
        return false;
    }

    while (true)
    {
        int recvResult = avcodec_receive_frame(codecCtx_, tempFrame_);

        if (recvResult == 0)
        {
            break;
        }

        if (recvResult == AVERROR(EAGAIN))
        {
            int readResult = av_read_frame(formatCtx_, packet_);

            if (readResult < 0)
            {
                if (readResult == AVERROR_EOF)
                {
                    avcodec_send_packet(codecCtx_, nullptr);

                    int flushResult = avcodec_receive_frame(codecCtx_, tempFrame_);
                    if (flushResult == 0)
                    {
                        break;
                    }
                }

                finished_ = true;
                return false;
            }

            if (packet_->stream_index != audioStreamIndex_)
            {
                av_packet_unref(packet_);
                continue;
            }

            int sendResult = avcodec_send_packet(codecCtx_, packet_);
            av_packet_unref(packet_);

            if (sendResult < 0)
            {
                continue;
            }
        }
        else
        {
            finished_ = true;
            return false;
        }
    }

    int dstSampleCount = static_cast<int>(
        av_rescale_rnd(
            swr_get_delay(swrCtx_, codecCtx_->sample_rate) + tempFrame_->nb_samples,
            outputSampleRate_,
            codecCtx_->sample_rate,
            AV_ROUND_UP
        )
    );

    resampledFrame_->sample_rate    = outputSampleRate_;
    resampledFrame_->ch_layout      = tempFrame_->ch_layout;
    resampledFrame_->format         = AV_SAMPLE_FMT_FLT;
    resampledFrame_->nb_samples     = dstSampleCount;

    av_channel_layout_copy(&resampledFrame_->ch_layout, &tempFrame_->ch_layout);

    if (av_frame_get_buffer(resampledFrame_, 0) < 0)
    {
        av_frame_unref(tempFrame_);
        return false;
    }

    int converted = swr_convert_frame(swrCtx_, resampledFrame_, tempFrame_);
    av_frame_unref(tempFrame_);

    if (converted < 0)
    {
        return false;
    }

    int actualSamples = resampledFrame_->nb_samples;
    int channels      = outputChannels_;
    int totalSamples  = actualSamples * channels;

    frame.resize(totalSamples);
    frame.setSampleRate(outputSampleRate_);
    frame.setChannelCount(channels);

    std::memcpy(
        frame.data(),
        resampledFrame_->data[0],
        totalSamples * sizeof(float)
    );

    double timestamp = 0.0;
    if (resampledFrame_->pts != AV_NOPTS_VALUE)
    {
        AVStream* stream = formatCtx_->streams[audioStreamIndex_];
        timestamp = resampledFrame_->pts * av_q2d(stream->time_base);
    }

    frame.setTimestamp(timestamp);

    av_frame_unref(resampledFrame_);

    return true;
}


bool AudioDecoder::seek(double seconds)
{
    if (!opened_ || !hasAudio_)
    {
        return false;
    }

    AVStream* stream = formatCtx_->streams[audioStreamIndex_];
    if (!stream)
    {
        return false;
    }

    int64_t timestamp = static_cast<int64_t>(seconds / av_q2d(stream->time_base));

    int result = av_seek_frame(
        formatCtx_,
        audioStreamIndex_,
        timestamp,
        AVSEEK_FLAG_BACKWARD
    );

    if (result < 0)
    {
        return false;
    }

    avcodec_flush_buffers(codecCtx_);

    finished_ = false;

    return true;
}


bool AudioDecoder::finished() const
{
    return finished_;
}


int AudioDecoder::sampleRate() const
{
    return outputSampleRate_;
}


int AudioDecoder::channelCount() const
{
    return outputChannels_;
}


void AudioDecoder::setOutputFormat(int sampleRate, int channels)
{
    if (!opened_ || !hasAudio_ || !codecCtx_)
    {
        return;
    }

    if (sampleRate == outputSampleRate_ && channels == outputChannels_)
    {
        return;
    }

    outputSampleRate_ = sampleRate;
    outputChannels_   = channels;

    if (swrCtx_)
    {
        swr_free(&swrCtx_);
        swrCtx_ = nullptr;
    }

    AVChannelLayout outLayout;
    av_channel_layout_default(&outLayout, outputChannels_);

    int result = swr_alloc_set_opts2(
        &swrCtx_,
        &outLayout,
        AV_SAMPLE_FMT_FLT,
        outputSampleRate_,
        &codecCtx_->ch_layout,
        codecCtx_->sample_fmt,
        codecCtx_->sample_rate,
        0,
        nullptr
    );

    av_channel_layout_uninit(&outLayout);

    if (result < 0 || !swrCtx_)
    {
        return;
    }

    swr_init(swrCtx_);

    printf("[AudioDecoder] reconfigured output: %d Hz  %d ch\n",
           outputSampleRate_, outputChannels_);
}
