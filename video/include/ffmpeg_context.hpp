#pragma once

#include <string>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/hwcontext.h>
}

class FFmpegContext
{
public:

    FFmpegContext();
    ~FFmpegContext();

    bool open(const std::string& path);

    void close();

    AVFormatContext* format();
    const AVFormatContext* format() const;

    AVCodecContext* codec();
    const AVCodecContext* codec() const;

    AVStream* stream();
    const AVStream* stream() const;

    int streamIndex() const;

    AVBufferRef* hwDeviceContext() const;

    bool usesHardwareDecoding() const;

private:

    bool tryOpenCodec();

    bool tryInitHardwareDevice();

    AVFormatContext* formatContext_;

    AVCodecContext* codecContext_;

    AVStream* videoStream_;

    const AVCodec* codec_;

    int videoStreamIndex_;

    AVBufferRef* hwDeviceCtx_;

    bool usesHwDecoding_;
};
