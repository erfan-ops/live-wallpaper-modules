#pragma once

#include <string>
#include <memory>

#include <audio_frame.hpp>

struct AVFormatContext;
struct AVCodecContext;
struct AVPacket;
struct AVFrame;
struct SwrContext;
struct AVBufferRef;

class AudioDecoder
{
public:

    explicit AudioDecoder(std::string path);

    ~AudioDecoder();

    AudioDecoder(const AudioDecoder&) = delete;
    AudioDecoder& operator=(const AudioDecoder&) = delete;
    AudioDecoder(AudioDecoder&&) = delete;
    AudioDecoder& operator=(AudioDecoder&&) = delete;

    bool open();

    void close();

    bool hasAudio() const;

    bool readFrame(AudioFrame& frame);

    bool seek(double seconds);

    bool finished() const;

    int sampleRate() const;
    int channelCount() const;

    void setOutputFormat(int sampleRate, int channels);

private:

    bool initSwresample(AVCodecContext* codecCtx);

    std::string path_;

    AVFormatContext* formatCtx_;
    AVCodecContext*  codecCtx_;
    int              audioStreamIndex_;

    SwrContext*      swrCtx_;
    int              outputSampleRate_;
    int              outputChannels_;

    AVPacket*        packet_;
    AVFrame*         tempFrame_;
    AVFrame*         resampledFrame_;

    bool             hasAudio_;
    bool             finished_;
    bool             opened_;
};
