#include <video_frame.hpp>

#include <utility>


VideoFrame::VideoFrame()
    : frame_(av_frame_alloc()),
      timestamp_(0.0)
{
}


VideoFrame::~VideoFrame()
{
    if (frame_)
    {
        av_frame_free(&frame_);
    }
}


AVFrame* VideoFrame::frame()
{
    return frame_;
}


const AVFrame* VideoFrame::frame() const
{
    return frame_;
}


bool VideoFrame::valid() const
{
    return frame_ != nullptr && frame_->data[0] != nullptr;
}


int VideoFrame::width() const
{
    return frame_ ? frame_->width : 0;
}


int VideoFrame::height() const
{
    return frame_ ? frame_->height : 0;
}


AVPixelFormat VideoFrame::pixelFormat() const
{
    if (!frame_)
    {
        return AV_PIX_FMT_NONE;
    }

    return static_cast<AVPixelFormat>(frame_->format);
}


int64_t VideoFrame::pts() const
{
    return frame_ ? frame_->pts : AV_NOPTS_VALUE;
}


double VideoFrame::timestamp() const
{
    return timestamp_;
}

void VideoFrame::setTimestamp(double timestamp)
{
    timestamp_ = timestamp;
}