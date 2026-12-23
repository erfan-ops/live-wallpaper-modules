#include <video_player.hpp>


VideoPlayer::VideoPlayer(std::string videoPath)
    : videoPath_(std::move(videoPath))
    , decoder_(videoPath_)
    , hasCurrentFrame_(false)
    , hasPendingFrame_(false)
    , initialized_(false)
    , newFrame_(true)
{
}


bool VideoPlayer::initialize()
{
    if (!decoder_.open())
    {
        return false;
    }

    clock_.start();

    initialized_ = true;
    return true;
}


void VideoPlayer::update()
{
    if (!initialized_)
    {
        return;
    }

    double now = clock_.elapsed();

    promotePendingToCurrent(now);

    tryReadFrames(now);
}


void VideoPlayer::promotePendingToCurrent(double now)
{
    if (!hasPendingFrame_)
    {
        return;
    }

    if (pendingFrame_.timestamp() <= now)
    {
        av_frame_move_ref(currentFrame_.frame(), pendingFrame_.frame());
        currentFrame_.setTimestamp(pendingFrame_.timestamp());
        av_frame_unref(pendingFrame_.frame());
        pendingFrame_.setTimestamp(0.0);

        hasCurrentFrame_ = true;
        hasPendingFrame_ = false;
        newFrame_ = true;
    }
}


void VideoPlayer::tryReadFrames(double now)
{
    while (!hasPendingFrame_)
    {
        VideoFrame nextFrame;

        if (!decoder_.readFrame(nextFrame))
        {
            if (decoder_.finished())
            {
                loopPlayback();
                now = clock_.elapsed();
                continue;
            }

            break;
        }

        if (nextFrame.timestamp() <= now)
        {
            av_frame_move_ref(currentFrame_.frame(), nextFrame.frame());
            currentFrame_.setTimestamp(nextFrame.timestamp());
            hasCurrentFrame_ = true;
        }
        else
        {
            av_frame_move_ref(pendingFrame_.frame(), nextFrame.frame());
            pendingFrame_.setTimestamp(nextFrame.timestamp());
            hasPendingFrame_ = true;
        }
    }
}


void VideoPlayer::loopPlayback()
{
    decoder_.seek(0.0);
    clock_.reset();

    hasPendingFrame_ = false;
}


VideoFrame& VideoPlayer::currentFrame()
{
    return currentFrame_;
}


double VideoPlayer::fps() const
{
    return decoder_.fps();
}

double VideoPlayer::timeUntilNextFrame() const
{
    if (hasPendingFrame_)
    {
        return pendingFrame_.timestamp() - clock_.elapsed();
    }

    return 0.0;
}

bool VideoPlayer::consumeNewFrame()
{
    if (!hasCurrentFrame_)
        return false;

    if (!newFrame_)
        return false;

    newFrame_ = false;
    return true;
}