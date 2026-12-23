#pragma once

#include <IWallpaperModule.hpp>
#include <settings.hpp>
#include <Windows.h>
#include <video_player.hpp>
#include <audio_player.hpp>
#include <d3d11_renderer.hpp>

#include <nlohmann/json.hpp>

#include <memory>
#include <atomic>
#include <string>


class VideoWallpaperModule
    : public IWallpaperModule
{
public:

    explicit VideoWallpaperModule(const nlohmann::json& settingsJson);

    ~VideoWallpaperModule() override;

    VideoWallpaperModule(const VideoWallpaperModule&) = delete;
    VideoWallpaperModule& operator=(const VideoWallpaperModule&) = delete;
    VideoWallpaperModule(VideoWallpaperModule&&) = delete;
    VideoWallpaperModule& operator=(VideoWallpaperModule&&) = delete;

    void run() override;
    void stop() override;

    HWND hwnd() const override;

private:

    bool createWindow();

    void renderLoop();

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    static const wchar_t* WINDOW_CLASS_NAME;

    Settings& settings_;

    HWND hwnd_;

    std::unique_ptr<VideoPlayer>    player_;
    std::unique_ptr<AudioPlayer>    audioPlayer_;
    std::unique_ptr<D3D11Renderer>  renderer_;

    std::atomic<bool> running_;

    bool initialized_;
};
