#pragma once

extern "C" {
#include <libavutil/frame.h>
}

class VideoFrame
{
public:
    VideoFrame();
    ~VideoFrame();

    AVFrame* frame();
    const AVFrame* frame() const;

    bool valid() const;

    int width() const;
    int height() const;

    AVPixelFormat pixelFormat() const;

    int64_t pts() const;

    void setTimestamp(double timestamp);
    double timestamp() const;

private:
    AVFrame* frame_;

    double timestamp_;
};