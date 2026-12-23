#pragma once

#include <Windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>

#include <cstdint>
#include <vector>


bool queryDefaultMixFormat(int& outSampleRate, int& outChannels);


class WASAPIRenderer
{
public:

    WASAPIRenderer();

    ~WASAPIRenderer();

    WASAPIRenderer(const WASAPIRenderer&) = delete;
    WASAPIRenderer& operator=(const WASAPIRenderer&) = delete;
    WASAPIRenderer(WASAPIRenderer&&) = delete;
    WASAPIRenderer& operator=(WASAPIRenderer&&) = delete;

    bool initialize(int sampleRate, int channels);

    void start();

    void stop();

    int writeSamples(const float* data, int frameCount);

    int  bufferSizeFrames() const;

    HANDLE eventHandle() const;

private:

    void releaseResources();

    IMMDeviceEnumerator* enumerator_;
    IMMDevice*           device_;
    IAudioClient*        audioClient_;
    IAudioRenderClient*  renderClient_;

    HANDLE               eventHandle_;

    UINT32               bufferFrames_;

    int                  sampleRate_;
    int                  channels_;

    bool                 initialized_;
    bool                 started_;
};
