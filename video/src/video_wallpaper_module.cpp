#include <video_wallpaper_module.hpp>

#include <iostream>
#include <chrono>

const wchar_t* VideoWallpaperModule::WINDOW_CLASS_NAME = L"AnimuraVideoWallpaper";


VideoWallpaperModule::VideoWallpaperModule(const nlohmann::json& settingsJson)
    : settings_(Settings::Instance(settingsJson))
    , hwnd_(nullptr)
    , running_(false)
    , initialized_(false)
{
    if (!createWindow())
    {
        return;
    }

    player_ = std::make_unique<VideoPlayer>(settings_.videoPath);

    if (!player_->initialize())
    {
        return;
    }

    renderer_ = std::make_unique<D3D11Renderer>(hwnd_);

    if (!renderer_->initialize())
    {
        return;
    }

    renderer_->setScalingMode(settings_.scalingMode);

    audioPlayer_ = std::make_unique<AudioPlayer>(
        settings_.videoPath,
        settings_.audioAmplitude
    );

    if (!audioPlayer_->initialize())
    {
        return;
    }

    initialized_ = true;
}


VideoWallpaperModule::~VideoWallpaperModule()
{
    stop();  // Ensure render loop is signaled to stop

    if (hwnd_ && IsWindow(hwnd_))
    {
        DestroyWindow(hwnd_);   // ← ADD: sends WM_DESTROY, cleans up window
        hwnd_ = nullptr;
    }

    UnregisterClassW(WINDOW_CLASS_NAME, GetModuleHandle(nullptr));  // ← ADD
}


bool VideoWallpaperModule::createWindow()
{
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = wndProc;
    wc.hInstance     = GetModuleHandle(nullptr);
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = WINDOW_CLASS_NAME;

    ATOM atom = RegisterClassExW(&wc);
    if (atom == 0)
    {
        // Class already registered? Try to unregister and re-register.
        UnregisterClassW(WINDOW_CLASS_NAME, GetModuleHandle(nullptr));
        atom = RegisterClassExW(&wc);
        if (atom == 0)
            return false;
    }

    hwnd_ = CreateWindowExW(
        0,
        WINDOW_CLASS_NAME,
        L"Animura Video Wallpaper",
        WS_POPUP,
        0, 0,
        GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN),
        nullptr,
        nullptr,
        GetModuleHandle(nullptr),
        this
    );

    if (!hwnd_)
    {
        return false;
    }

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);

    return true;
}


void VideoWallpaperModule::run()
{
    if (!initialized_)
    {
        return;
    }

    running_ = true;

    audioPlayer_->play();

    renderLoop();

    audioPlayer_->stop();

    running_ = false;
}


void VideoWallpaperModule::renderLoop()
{
    while (running_) {
        MSG msg;
        while (PeekMessage(&msg, hwnd_, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);

            if (msg.message == WM_QUIT) {
                running_ = false;
                break;
            }
        }

        player_->update();

        if (player_->consumeNewFrame()) {
            renderer_->render(player_->currentFrame());
        }
    }
}


void VideoWallpaperModule::stop()
{
    running_ = false;
}


HWND VideoWallpaperModule::hwnd() const
{
    return hwnd_;
}


LRESULT CALLBACK VideoWallpaperModule::wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto* self = reinterpret_cast<VideoWallpaperModule*>(
        GetWindowLongPtr(hwnd, GWLP_USERDATA)
    );

    switch (msg)
    {
        case WM_CREATE:
        {
            auto* createStruct = reinterpret_cast<CREATESTRUCT*>(lParam);
            self = static_cast<VideoWallpaperModule*>(createStruct->lpCreateParams);
            SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return 0;
        }

        case WM_DESTROY:
        {
            PostQuitMessage(0);
            return 0;
        }

        case WM_SIZE:
        {
            if (self && self->renderer_)
            {
                self->renderer_->resize();
            }
            return 0;
        }

        case WM_ERASEBKGND:
        {
            return 1;
        }
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}
