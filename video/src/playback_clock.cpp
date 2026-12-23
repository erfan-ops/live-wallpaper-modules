#include <playback_clock.hpp>


PlaybackClock::PlaybackClock()
    : running_(false)
    , elapsed_ (0.0)
{
}


void PlaybackClock::start()
{
    if (running_)
    {
        return;
    }

    startTime_ = std::chrono::steady_clock::now();
    running_ = true;
}


void PlaybackClock::stop()
{
    if (!running_)
    {
        return;
    }

    elapsed_ += elapsedSinceLastStart();
    running_ = false;
}


void PlaybackClock::reset()
{
    elapsed_ = 0.0;

    if (running_)
    {
        startTime_ = std::chrono::steady_clock::now();
    }
}


double PlaybackClock::elapsed() const
{
    if (running_)
    {
        return elapsed_ + elapsedSinceLastStart();
    }

    return elapsed_;
}


double PlaybackClock::elapsedSinceLastStart() const
{
    auto now = std::chrono::steady_clock::now();
    auto diff = now - startTime_;
    auto seconds = std::chrono::duration<double>(diff);
    return seconds.count();
}
