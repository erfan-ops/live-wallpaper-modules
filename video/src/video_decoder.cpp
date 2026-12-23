#include <video_decoder.hpp>

extern "C" {
#include <libavutil/imgutils.h>
}


VideoDecoder::VideoDecoder(std::string videoPath)
    : videoPath_(std::move(videoPath))
    , packet_(nullptr)
    , tempFrame_(nullptr)
    , swTransferFrame_(nullptr)
    , finished_(true)
    , opened_(false)
{
}


bool VideoDecoder::open()
{
    close();

    if (!context_.open(videoPath_))
    {
        return false;
    }

    packet_ = av_packet_alloc();
    if (!packet_)
    {
        close();
        return false;
    }

    tempFrame_ = av_frame_alloc();
    if (!tempFrame_)
    {
        close();
        return false;
    }

    if (context_.usesHardwareDecoding())
    {
        swTransferFrame_ = av_frame_alloc();
        if (!swTransferFrame_)
        {
            close();
            return false;
        }
    }

    finished_ = false;
    opened_ = true;
    return true;
}


void VideoDecoder::close()
{
    if (tempFrame_)
    {
        av_frame_free(&tempFrame_);
        tempFrame_ = nullptr;
    }

    if (swTransferFrame_)
    {
        av_frame_free(&swTransferFrame_);
        swTransferFrame_ = nullptr;
    }

    if (packet_)
    {
        av_packet_free(&packet_);
        packet_ = nullptr;
    }

    context_.close();

    finished_ = true;
    opened_ = false;
}


bool VideoDecoder::readFrame(VideoFrame& frame)
{
    if (!opened_ || finished_)
    {
        return false;
    }

    while (true)
    {
        int recvResult = avcodec_receive_frame(context_.codec(), tempFrame_);

        if (recvResult == 0)
        {
            break;
        }

        if (recvResult == AVERROR(EAGAIN))
        {
            int readResult = av_read_frame(context_.format(), packet_);

            if (readResult < 0)
            {
                if (readResult == AVERROR_EOF)
                {
                    avcodec_send_packet(context_.codec(), nullptr);

                    int flushResult = avcodec_receive_frame(context_.codec(), tempFrame_);
                    if (flushResult == 0)
                    {
                        break;
                    }
                }

                finished_ = true;
                return false;
            }

            if (packet_->stream_index != context_.streamIndex())
            {
                av_packet_unref(packet_);
                continue;
            }

            int sendResult = avcodec_send_packet(context_.codec(), packet_);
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

    if (!receiveAndStore(frame))
    {
        return false;
    }

    AVStream* stream = context_.stream();
    AVRational timeBase = stream->time_base;

    if (frame.frame()->pts != AV_NOPTS_VALUE)
    {
        frame.setTimestamp(frame.frame()->pts * av_q2d(timeBase));
    }
    else if (frame.frame()->best_effort_timestamp != AV_NOPTS_VALUE)
    {
        frame.setTimestamp(frame.frame()->best_effort_timestamp * av_q2d(timeBase));
    }

    return true;
}


bool VideoDecoder::receiveAndStore(VideoFrame& frame)
{
    AVFrame* sourceFrame = tempFrame_;

    if (context_.usesHardwareDecoding() && swTransferFrame_)
    {
        if (!transferToSwFrame(tempFrame_, swTransferFrame_))
        {
            return false;
        }

        sourceFrame = swTransferFrame_;
    }

    av_frame_unref(frame.frame());

    if (av_frame_ref(frame.frame(), sourceFrame) < 0)
    {
        return false;
    }

    av_frame_unref(tempFrame_);

    return true;
}


bool VideoDecoder::transferToSwFrame(AVFrame* hwFrame, AVFrame* swFrame)
{
    int err = av_hwframe_transfer_data(swFrame, hwFrame, 0);
    if (err < 0)
    {
        return false;
    }

    swFrame->pts       = hwFrame->pts;
    swFrame->pkt_dts   = hwFrame->pkt_dts;
    swFrame->duration  = hwFrame->duration;

    av_frame_copy_props(swFrame, hwFrame);

    return true;
}


bool VideoDecoder::seek(double seconds)
{
    if (!opened_)
    {
        return false;
    }

    AVStream* stream = context_.stream();
    if (!stream)
    {
        return false;
    }

    int64_t timestamp = static_cast<int64_t>(seconds / av_q2d(stream->time_base));

    int result = av_seek_frame(
        context_.format(),
        context_.streamIndex(),
        timestamp,
        AVSEEK_FLAG_BACKWARD
    );

    if (result < 0)
    {
        return false;
    }

    avcodec_flush_buffers(context_.codec());

    finished_ = false;

    return true;
}


bool VideoDecoder::finished() const
{
    return finished_;
}


int VideoDecoder::width() const
{
    const AVCodecContext* codec = context_.codec();
    return codec ? codec->width : 0;
}


int VideoDecoder::height() const
{
    const AVCodecContext* codec = context_.codec();
    return codec ? codec->height : 0;
}


double VideoDecoder::fps() const
{
    const AVStream* stream = context_.stream();
    if (!stream)
    {
        return 0.0;
    }

    if (stream->avg_frame_rate.num > 0 && stream->avg_frame_rate.den > 0)
    {
        return av_q2d(stream->avg_frame_rate);
    }

    if (stream->r_frame_rate.num > 0 && stream->r_frame_rate.den > 0)
    {
        return av_q2d(stream->r_frame_rate);
    }

    return 0.0;
}


double VideoDecoder::duration() const
{
    const AVFormatContext* fmt = context_.format();
    if (!fmt)
    {
        return 0.0;
    }

    if (fmt->duration > 0)
    {
        return static_cast<double>(fmt->duration) / static_cast<double>(AV_TIME_BASE);
    }

    const AVStream* stream = context_.stream();
    if (stream && stream->duration > 0)
    {
        return stream->duration * av_q2d(stream->time_base);
    }

    return 0.0;
}
