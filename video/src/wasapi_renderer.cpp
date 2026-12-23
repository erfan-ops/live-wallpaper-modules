#include <wasapi_renderer.hpp>

#include <cstdio>
#include <cstring>
#include <stdexcept>


bool queryDefaultMixFormat(int& outSampleRate, int& outChannels)
{
    outSampleRate = 0;
    outChannels   = 0;

    // ── COM init ──────────────────────────────────────────────
    // On first call the audio thread will already have called
    // CoInitializeEx, so this will return S_FALSE (refcount+1).
    // Either way we must pair it with CoUninitialize on every
    // exit path — including early returns.
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool needsComUninit = (hr == S_OK || hr == S_FALSE);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE)
    {
        return false;  // COM not initialised → no CoUninitialize
    }

    bool success = false;

    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDevice*           device     = nullptr;
    IAudioClient*        audioClient = nullptr;
    WAVEFORMATEX*        mixFormat  = nullptr;

    hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator),
        reinterpret_cast<void**>(&enumerator)
    );
    if (FAILED(hr) || !enumerator)  goto cleanup;

    hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
    if (FAILED(hr) || !device)      goto cleanup;

    hr = device->Activate(
        __uuidof(IAudioClient), CLSCTX_ALL, nullptr,
        reinterpret_cast<void**>(&audioClient)
    );
    if (FAILED(hr) || !audioClient) goto cleanup;

    hr = audioClient->GetMixFormat(&mixFormat);
    if (SUCCEEDED(hr) && mixFormat)
    {
        outSampleRate = static_cast<int>(mixFormat->nSamplesPerSec);
        outChannels   = static_cast<int>(mixFormat->nChannels);

        printf("[WASAPI] default mix format: %d Hz  %d ch  tag=%u  bits=%u\n",
               outSampleRate, outChannels,
               mixFormat->wFormatTag, mixFormat->wBitsPerSample);
    }

    success = (outSampleRate > 0 && outChannels > 0);

cleanup:
    if (mixFormat)   CoTaskMemFree(mixFormat);
    if (audioClient) audioClient->Release();
    if (device)      device->Release();
    if (enumerator)  enumerator->Release();

    if (needsComUninit)
        CoUninitialize();

    return success;
}


WASAPIRenderer::WASAPIRenderer()
    : enumerator_  (nullptr)
    , device_      (nullptr)
    , audioClient_ (nullptr)
    , renderClient_(nullptr)
    , eventHandle_ (nullptr)
    , bufferFrames_(0)
    , sampleRate_  (0)
    , channels_    (0)
    , initialized_ (false)
    , started_     (false)
{
}


WASAPIRenderer::~WASAPIRenderer()
{
    stop();
    releaseResources();
}


bool WASAPIRenderer::initialize(int sampleRate, int channels)
{
    sampleRate_ = sampleRate;
    channels_   = channels;

    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator),
        nullptr,
        CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator),
        reinterpret_cast<void**>(&enumerator_)
    );

    if (FAILED(hr) || !enumerator_)
    {
        return false;
    }

    hr = enumerator_->GetDefaultAudioEndpoint(
        eRender, eConsole, &device_
    );

    if (FAILED(hr) || !device_)
    {
        releaseResources();
        return false;
    }

    hr = device_->Activate(
        __uuidof(IAudioClient),
        CLSCTX_ALL,
        nullptr,
        reinterpret_cast<void**>(&audioClient_)
    );

    if (FAILED(hr) || !audioClient_)
    {
        releaseResources();
        return false;
    }

    WAVEFORMATEXTENSIBLE wfx = {};
    wfx.Format.wFormatTag           = WAVE_FORMAT_EXTENSIBLE;
    wfx.Format.nChannels            = static_cast<WORD>(channels_);
    wfx.Format.nSamplesPerSec       = static_cast<DWORD>(sampleRate_);
    wfx.Format.nBlockAlign          = static_cast<WORD>(channels_ * sizeof(float));
    wfx.Format.nAvgBytesPerSec      = static_cast<DWORD>(sampleRate_) * wfx.Format.nBlockAlign;
    wfx.Format.wBitsPerSample       = sizeof(float) * 8;
    wfx.Format.cbSize               = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
    wfx.Samples.wValidBitsPerSample = sizeof(float) * 8;
    wfx.dwChannelMask               = channels_ == 1 ? SPEAKER_FRONT_CENTER
                                                      : SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
    wfx.SubFormat                   = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;

    hr = audioClient_->Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
        2000000,
        0,
        reinterpret_cast<WAVEFORMATEX*>(&wfx),
        nullptr
    );

    if (FAILED(hr))
    {
        releaseResources();
        return false;
    }

    hr = audioClient_->GetBufferSize(&bufferFrames_);
    if (FAILED(hr))
    {
        releaseResources();
        return false;
    }

    WAVEFORMATEX* mixFormat = nullptr;
    hr = audioClient_->GetMixFormat(&mixFormat);

    if (SUCCEEDED(hr) && mixFormat)
    {
        printf("[WASAPI] mix format  : %u Hz  %u ch  wBits=%u  tag=%u  cbSize=%u\n",
               mixFormat->nSamplesPerSec,
               mixFormat->nChannels,
               mixFormat->wBitsPerSample,
               mixFormat->wFormatTag,
               mixFormat->cbSize);

        if (mixFormat->wFormatTag == WAVE_FORMAT_EXTENSIBLE && mixFormat->cbSize >= 22)
        {
            auto* wfxExt = reinterpret_cast<WAVEFORMATEXTENSIBLE*>(mixFormat);
            printf("[WASAPI] mix ext fmt : SubFormat=%.8x-%.4x-%.4x-%.2x%.2x%.2x%.2x%.2x%.2x%.2x%.2x\n",
                   wfxExt->SubFormat.Data1,
                   wfxExt->SubFormat.Data2,
                   wfxExt->SubFormat.Data3,
                   wfxExt->SubFormat.Data4[0], wfxExt->SubFormat.Data4[1],
                   wfxExt->SubFormat.Data4[2], wfxExt->SubFormat.Data4[3],
                   wfxExt->SubFormat.Data4[4], wfxExt->SubFormat.Data4[5],
                   wfxExt->SubFormat.Data4[6], wfxExt->SubFormat.Data4[7]);
        }

        printf("[WASAPI] requested fmt: %u Hz  %u ch  float  bufFrames=%u\n",
               sampleRate_, channels_, bufferFrames_);

        CoTaskMemFree(mixFormat);
    }

    hr = audioClient_->GetService(
        __uuidof(IAudioRenderClient),
        reinterpret_cast<void**>(&renderClient_)
    );

    if (FAILED(hr) || !renderClient_)
    {
        releaseResources();
        return false;
    }

    eventHandle_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!eventHandle_)
    {
        releaseResources();
        return false;
    }

    hr = audioClient_->SetEventHandle(eventHandle_);
    if (FAILED(hr))
    {
        releaseResources();
        return false;
    }

    initialized_ = true;
    return true;
}


void WASAPIRenderer::start()
{
    if (!initialized_ || started_)
    {
        return;
    }

    if (audioClient_)
    {
        audioClient_->Start();
        started_ = true;
    }
}


void WASAPIRenderer::stop()
{
    if (!started_)
    {
        return;
    }

    started_ = false;

    if (audioClient_)
    {
        audioClient_->Stop();
        audioClient_->Reset();
    }
}


int WASAPIRenderer::writeSamples(const float* data, int frameCount)
{
    if (!initialized_ || !renderClient_ || frameCount <= 0 || !data)
    {
        return 0;
    }

    HRESULT hr;
    UINT32 padding = 0;
    hr = audioClient_->GetCurrentPadding(&padding);
    if (FAILED(hr))
    {
        return 0;
    }

    UINT32 available = bufferFrames_ - padding;

    UINT32 framesToWrite = static_cast<UINT32>(frameCount);
    if (framesToWrite > available)
    {
        framesToWrite = available;
    }

    if (framesToWrite == 0)
    {
        return 0;
    }

    BYTE* buffer = nullptr;
    hr = renderClient_->GetBuffer(framesToWrite, &buffer);
    if (FAILED(hr) || !buffer)
    {
        return 0;
    }

    UINT32 bytesToCopy = framesToWrite * channels_ * sizeof(float);
    std::memcpy(buffer, data, bytesToCopy);

    hr = renderClient_->ReleaseBuffer(framesToWrite, 0);

    if (FAILED(hr))
    {
        return 0;
    }

    return static_cast<int>(framesToWrite);
}


int WASAPIRenderer::bufferSizeFrames() const
{
    return static_cast<int>(bufferFrames_);
}


HANDLE WASAPIRenderer::eventHandle() const
{
    return eventHandle_;
}


void WASAPIRenderer::releaseResources()
{
    if (eventHandle_)
    {
        CloseHandle(eventHandle_);
        eventHandle_ = nullptr;
    }

    if (renderClient_)
    {
        renderClient_->Release();
        renderClient_ = nullptr;
    }

    if (audioClient_)
    {
        audioClient_->Release();
        audioClient_ = nullptr;
    }

    if (device_)
    {
        device_->Release();
        device_ = nullptr;
    }

    if (enumerator_)
    {
        enumerator_->Release();
        enumerator_ = nullptr;
    }

    initialized_ = false;
    started_     = false;
}
