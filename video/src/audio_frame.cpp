#include <audio_frame.hpp>

#include <algorithm>
#include <cstring>


AudioFrame::AudioFrame()
    : sampleRate_  (0)
    , channelCount_(0)
    , timestamp_   (0.0)
{
}


float* AudioFrame::data()
{
    return samples_.data();
}


const float* AudioFrame::data() const
{
    return samples_.data();
}


int AudioFrame::sampleRate() const
{
    return sampleRate_;
}


int AudioFrame::channelCount() const
{
    return channelCount_;
}


int AudioFrame::sampleCount() const
{
    return static_cast<int>(samples_.size());
}


double AudioFrame::timestamp() const
{
    return timestamp_;
}


void AudioFrame::setSampleRate(int rate)
{
    sampleRate_ = rate;
}


void AudioFrame::setChannelCount(int channels)
{
    channelCount_ = channels;
}


void AudioFrame::setTimestamp(double ts)
{
    timestamp_ = ts;
}


void AudioFrame::resize(size_t sampleCount)
{
    samples_.resize(sampleCount);
}


bool AudioFrame::valid() const
{
    return !samples_.empty()
        && sampleRate_  > 0
        && channelCount_ > 0;
}


void AudioFrame::clear()
{
    samples_.clear();
    sampleRate_   = 0;
    channelCount_ = 0;
    timestamp_    = 0.0;
}
