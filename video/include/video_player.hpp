#pragma once

#include <string>

#include <video_frame.hpp>
#include <video_decoder.hpp>
#include <playback_clock.hpp>

class VideoPlayer
{
public:

    explicit VideoPlayer(std::string videoPath);

    bool initialize();

    void update();

    VideoFrame& currentFrame();

    double fps() const;

    double timeUntilNextFrame() const;

    bool consumeNewFrame();

private:

    void loopPlayback();

    void promotePendingToCurrent(double now);

    void tryReadFrames(double now);

    std::string videoPath_;

    VideoDecoder decoder_;

    PlaybackClock clock_;

    VideoFrame currentFrame_;

    VideoFrame pendingFrame_;

    bool hasCurrentFrame_;

    bool hasPendingFrame_;

    bool initialized_;

    bool newFrame_;
};
