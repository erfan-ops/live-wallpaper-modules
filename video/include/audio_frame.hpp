#pragma once

#include <vector>
#include <cstdint>
#include <cstddef>

class AudioFrame
{
public:

    AudioFrame();

    float*       data();
    const float* data() const;

    int sampleRate()   const;
    int channelCount() const;
    int sampleCount()  const;
    double timestamp() const;

    void setSampleRate(int rate);
    void setChannelCount(int channels);
    void setTimestamp(double ts);

    void resize(size_t sampleCount);

    bool valid() const;

    void clear();

private:

    std::vector<float> samples_;

    int    sampleRate_;
    int    channelCount_;
    double timestamp_;
};
