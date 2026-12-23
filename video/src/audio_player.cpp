#include <audio_player.hpp>

#include <audioclient.h>

#include <algorithm>
#include <cmath>
#include <cstdio>


AudioPlayer::AudioPlayer(std::string path, double amplitude)
    : path_      (std::move(path))
    , amplitude_ (amplitude)
    , decoder_   (path_)
    , running_   (false)
    , initialized_(false)
{
}


AudioPlayer::~AudioPlayer()
{
    stop();
}


bool AudioPlayer::initialize()
{
    if (!decoder_.open())
    {
        return false;
    }

    initialized_ = true;
    return true;
}


void AudioPlayer::play()
{
    if (!initialized_ || !decoder_.hasAudio())
    {
        return;
    }

    if (running_)
    {
        return;
    }

    running_ = true;
    audioThread_ = std::thread(&AudioPlayer::audioThreadFunc, this);
}


void AudioPlayer::stop()
{
    running_ = false;

    if (renderer_.eventHandle())
    {
        SetEvent(renderer_.eventHandle());
    }

    if (audioThread_.joinable())
    {
        audioThread_.join();
    }
}


bool AudioPlayer::hasAudio() const
{
    return decoder_.hasAudio();
}


void AudioPlayer::audioThreadFunc()
{
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE)
    {
        return;
    }

    if (!decoder_.hasAudio())
    {
        CoUninitialize();
        return;
    }

    int mixSampleRate = 0;
    int mixChannels   = 0;

    if (!queryDefaultMixFormat(mixSampleRate, mixChannels))
    {
        CoUninitialize();
        return;
    }

    decoder_.setOutputFormat(mixSampleRate, mixChannels);

    if (!renderer_.initialize(mixSampleRate, mixChannels))
    {
        CoUninitialize();
        return;
    }

    int channels = mixChannels;
    if (channels <= 0) channels = 2;

    std::vector<float> silence(SILENCE_CHUNK_FRAMES * channels, 0.0f);

    std::vector<float> sampleQueue;
    size_t              queueReadPos = 0;

    AudioFrame decodedFrame;

    renderer_.start();

    HANDLE event = renderer_.eventHandle();
    if (!event)
    {
        renderer_.stop();
        CoUninitialize();
        return;
    }

    UINT32 totalFramesWritten = 0;
    int    eventCount         = 0;

    while (running_)
    {
        DWORD waitResult = WaitForSingleObject(event, 500);

        if (!running_)
        {
            break;
        }

        if (waitResult != WAIT_OBJECT_0)
        {
            continue;
        }

        ++eventCount;

        UINT32 framesWrittenThisEvent = 0;

        {
            UINT32 framesNeeded = SILENCE_CHUNK_FRAMES;

            size_t framesInQueue = (sampleQueue.size() - queueReadPos)
                                   / static_cast<size_t>(channels);

            while (framesInQueue < framesNeeded && running_)
            {
                if (!decoder_.readFrame(decodedFrame))
                {
                    if (decoder_.finished())
                    {
                        decoder_.seek(0.0);
                        continue;
                    }

                    break;
                }

                int frameSamples = decodedFrame.sampleCount();
                if (frameSamples <= 0)
                {
                    continue;
                }

                int frameChannels = decodedFrame.channelCount();

                if (frameChannels == channels)
                {
                    sampleQueue.insert(
                        sampleQueue.end(),
                        decodedFrame.data(),
                        decodedFrame.data() + frameSamples
                    );
                }
                else
                {
                    int frameFrames = frameSamples / frameChannels;

                    for (int f = 0; f < frameFrames; ++f)
                    {
                        for (int c = 0; c < channels; ++c)
                        {
                            if (c < frameChannels)
                            {
                                sampleQueue.push_back(
                                    decodedFrame.data()[f * frameChannels + c]
                                );
                            }
                            else
                            {
                                sampleQueue.push_back(0.0f);
                            }
                        }
                    }
                }

                framesInQueue = (sampleQueue.size() - queueReadPos)
                                / static_cast<size_t>(channels);
            }

            size_t framesAvailable = (sampleQueue.size() - queueReadPos)
                                     / static_cast<size_t>(channels);

            UINT32 framesToWrite;
            bool    useSilence = false;

            if (framesAvailable >= framesNeeded)
            {
                framesToWrite = framesNeeded;
            }
            else if (framesAvailable > 0)
            {
                framesToWrite = static_cast<UINT32>(framesAvailable);
            }
            else
            {
                framesToWrite = framesNeeded;
                useSilence    = true;
            }

            int actuallyWritten = 0;

            if (useSilence)
            {
                if (amplitude_ != 1.0 && amplitude_ != 0.0)
                {
                    float amp = static_cast<float>(amplitude_);
                    std::vector<float> scaledSilence(silence.size());

                    for (size_t i = 0; i < silence.size(); ++i)
                    {
                        scaledSilence[i] = silence[i] * amp;
                    }

                    actuallyWritten = renderer_.writeSamples(
                        scaledSilence.data(),
                        static_cast<int>(framesToWrite)
                    );
                }
                else
                {
                    actuallyWritten = renderer_.writeSamples(
                        silence.data(),
                        static_cast<int>(framesToWrite)
                    );
                }
            }
            else
            {
                size_t sampleCount = framesToWrite * channels;

                if (amplitude_ != 1.0)
                {
                    float amp = static_cast<float>(amplitude_);

                    for (size_t i = 0; i < sampleCount; ++i)
                    {
                        sampleQueue[queueReadPos + i] *= amp;
                    }
                }

                actuallyWritten = renderer_.writeSamples(
                    sampleQueue.data() + queueReadPos,
                    static_cast<int>(framesToWrite)
                );

                queueReadPos += static_cast<size_t>(actuallyWritten) * channels;
            }

            framesWrittenThisEvent += actuallyWritten;

            if (!useSilence && queueReadPos > SILENCE_CHUNK_FRAMES * channels * 4)
            {
                sampleQueue.erase(
                    sampleQueue.begin(),
                    sampleQueue.begin() + queueReadPos
                );
                queueReadPos = 0;
            }
        }

        totalFramesWritten += framesWrittenThisEvent;

        if (eventCount % 50 == 0)
        {
            printf("[AudioThread] event=%d  wrote=%u frames this cycle  "
                   "total=%u  queueSize=%zu\n",
                   eventCount,
                   framesWrittenThisEvent,
                   totalFramesWritten,
                   (sampleQueue.size() - queueReadPos) / channels);
        }
    }

    printf("[AudioThread] exiting: %d events  %u total frames  "
           "~%.1f seconds of audio\n",
           eventCount,
           totalFramesWritten,
           totalFramesWritten / static_cast<double>(decoder_.sampleRate()));

    renderer_.stop();
    CoUninitialize();
}
