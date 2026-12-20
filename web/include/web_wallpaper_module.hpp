#pragma once

#include <IWallpaperModule.hpp>
#include <nlohmann/json.hpp>

#include <Windows.h>
#include <wrl/client.h>

#include <atomic>
#include <string>

// Forward declarations for WebView2 COM interfaces
struct ICoreWebView2Environment;
struct ICoreWebView2Controller;
struct ICoreWebView2;

class WebWallpaperModule : public IWallpaperModule {
public:
    explicit WebWallpaperModule(const nlohmann::json& settings);
    ~WebWallpaperModule() override;

    void run() override;
    void stop() override;
    HWND hwnd() const override;

    std::atomic<bool> running_ = false;

private:
    void createWindow();
    bool initWebView2();
    void navigateToFile();
    void cleanupWebView2();

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HWND hwnd_ = nullptr;

    Microsoft::WRL::ComPtr<ICoreWebView2Environment>  env_;
    Microsoft::WRL::ComPtr<ICoreWebView2Controller>   controller_;
    Microsoft::WRL::ComPtr<ICoreWebView2>             webview_;

    std::string htmlPath_;
};
