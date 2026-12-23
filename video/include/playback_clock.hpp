#pragma once

#include <chrono>

class PlaybackClock
{
public:

    PlaybackClock();

    void start();

    void stop();

    void reset();

    double elapsed() const;

private:

    double elapsedSinceLastStart() const;

    std::chrono::steady_clock::time_point startTime_;

    double elapsed_;

    bool running_;
};
