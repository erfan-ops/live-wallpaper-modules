#include <web_wallpaper_module.hpp>
#include <settings.hpp>

#include <Windows.h>
#include <WinInet.h>
#include <WebView2.h>
#include <wrl/client.h>
#include <wrl/event.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <PathCch.h>

#include <atomic>
#include <filesystem>
#include <string>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "version.lib")

using namespace Microsoft::WRL;

// ============================================================================
// Global hook state — low-level mouse / keyboard hooks forward system-wide
// input to the WebView2 child window regardless of z-order or focus.
// ============================================================================
static HHOOK                g_mouseHook       = nullptr;
static HHOOK                g_keyboardHook    = nullptr;
static HWND                 g_webviewChild    = nullptr;
static WebWallpaperModule*  g_moduleInstance  = nullptr;

// ============================================================================
// Helpers
// ============================================================================

static std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring ws(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &ws[0], len);
    ws.resize(len - 1); // remove null terminator
    return ws;
}

static std::string wideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return "";
    int len = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &s[0], len, nullptr, nullptr);
    s.resize(len - 1);
    return s;
}

static std::wstring pathToFileUri(const std::filesystem::path& path) {
    std::wstring widePath = path.wstring();

    // UrlCreateFromPathW needs a buffer
    WCHAR uri[INTERNET_MAX_URL_LENGTH] = {};
    DWORD uriLen = INTERNET_MAX_URL_LENGTH;
    HRESULT hr = UrlCreateFromPathW(widePath.c_str(), uri, &uriLen, 0);
    if (SUCCEEDED(hr)) {
        return uri;
    }

    // Fallback: manual conversion
    std::wstring result = L"file:///";
    for (wchar_t ch : widePath) {
        if (ch == L'\\') {
            result += L'/';
        } else {
            result += ch;
        }
    }
    return result;
}

static bool validateHtmlPath(const std::string& path) {
    if (path.empty()) return false;

    // Convert UTF-8 to wide for filesystem API
    std::wstring ws = utf8ToWide(path);
    std::filesystem::path fsPath(ws);

    std::error_code ec;

    // Must exist
    if (!std::filesystem::exists(fsPath, ec)) return false;
    if (ec) return false;

    // Must be a regular file, not a directory
    if (std::filesystem::is_directory(fsPath, ec)) return false;
    if (!std::filesystem::is_regular_file(fsPath, ec)) return false;
    if (ec) return false;

    // Must have .html or .htm extension (case-insensitive)
    std::wstring ext = fsPath.extension().wstring();
    if (ext != L".html" && ext != L".htm" &&
        ext != L".HTML" && ext != L".HTM") {
        return false;
    }

    return true;
}

// ============================================================================
// Forward-declare hook procedures (defined below)
// ============================================================================
static LRESULT CALLBACK lowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK lowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);

// ============================================================================
// Find the WebView2 widget child HWND
// ============================================================================
static BOOL CALLBACK findFirstChildProc(HWND hwnd, LPARAM lParam) {
    HWND* out = reinterpret_cast<HWND*>(lParam);
    *out = hwnd;
    return FALSE; // stop after the first child
}

static HWND findWebViewChild(HWND parent) {
    HWND child = nullptr;
    EnumChildWindows(parent, findFirstChildProc, reinterpret_cast<LPARAM>(&child));
    return child;
}

// ============================================================================
// Low-level mouse hook — forwards mouse events to the WebView2 child HWND
// ============================================================================
static LRESULT CALLBACK lowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0 && g_webviewChild && g_moduleInstance && g_moduleInstance->running_) {
        MSLLHOOKSTRUCT* ms = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);

        // Convert screen coords to client coords relative to the WebView2 child
        POINT pt = ms->pt;
        ScreenToClient(g_webviewChild, &pt);

        UINT   msg   = 0;
        WPARAM wp    = 0;
        LPARAM lp    = MAKELPARAM(static_cast<WORD>(pt.x), static_cast<WORD>(pt.y));

        switch (wParam) {
        case WM_MOUSEMOVE:
            msg = WM_MOUSEMOVE;
            wp  = 0;
            if (ms->flags & LLMHF_INJECTED) break; // skip injected events to avoid loops
            break;
        case WM_LBUTTONDOWN:    msg = WM_LBUTTONDOWN;    wp = MK_LBUTTON; break;
        case WM_LBUTTONUP:      msg = WM_LBUTTONUP;      wp = 0;          break;
        case WM_RBUTTONDOWN:    msg = WM_RBUTTONDOWN;    wp = MK_RBUTTON; break;
        case WM_RBUTTONUP:      msg = WM_RBUTTONUP;      wp = 0;          break;
        case WM_MBUTTONDOWN:    msg = WM_MBUTTONDOWN;    wp = MK_MBUTTON; break;
        case WM_MBUTTONUP:      msg = WM_MBUTTONUP;      wp = 0;          break;
        case WM_MOUSEWHEEL:
            msg = WM_MOUSEWHEEL;
            wp  = static_cast<WPARAM>(GET_WHEEL_DELTA_WPARAM(ms->mouseData));
            break;
        case WM_XBUTTONDOWN:
            msg = WM_XBUTTONDOWN;
            wp  = static_cast<WPARAM>(GET_XBUTTON_WPARAM(ms->mouseData));
            break;
        case WM_XBUTTONUP:
            msg = WM_XBUTTONUP;
            wp  = static_cast<WPARAM>(GET_XBUTTON_WPARAM(ms->mouseData));
            break;
        default:
            break;
        }

        if (msg != 0) {
            PostMessageW(g_webviewChild, msg, wp, lp);
        }
    }

    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

// ============================================================================
// Low-level keyboard hook — forwards keystrokes to the WebView2 child HWND
// ============================================================================
static LRESULT CALLBACK lowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0 && g_webviewChild && g_moduleInstance && g_moduleInstance->running_) {
        KBDLLHOOKSTRUCT* kb = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);

        if (!(kb->flags & LLKHF_INJECTED)) { // skip injected events
            UINT   msg = 0;
            LPARAM lp  = 0;

            // Build lParam:
            //   bits  0-15: repeat count
            //   bits 16-23: scan code
            //   bit     24: extended key
            //   bit     29: context code (1 for Alt pressed)
            //   bit     30: previous key state
            //   bit     31: transition (0 = press, 1 = release)
            lp  = (kb->scanCode & 0xFF) << 16;
            if (kb->flags & LLKHF_EXTENDED) lp |= (1 << 24);
            if (kb->flags & LLKHF_ALTDOWN)  lp |= (1 << 29);

            switch (wParam) {
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
                msg = (kb->flags & LLKHF_ALTDOWN) ? WM_SYSKEYDOWN : WM_KEYDOWN;
                // bit 30 = previous state, bit 31 = 0 (press)
                if (!(kb->flags & LLKHF_UP)) {
                    lp |= (kb->flags & LLKHF_UP ? 0 : 0); // bit 31 = 0
                }
                break;
            case WM_KEYUP:
            case WM_SYSKEYUP:
                msg  = (kb->flags & LLKHF_ALTDOWN) ? WM_SYSKEYUP : WM_KEYUP;
                lp  |= (1 << 30) | (1 << 31); // previous down + transition release
                break;
            }

            if (msg != 0) {
                PostMessageW(g_webviewChild, msg, kb->vkCode, lp);
            }
        }
    }

    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

// ============================================================================
// Window class name — unique per module
// ============================================================================
static constexpr const wchar_t* WINDOW_CLASS_NAME = L"AnimuraWebWallpaperModule";

// ============================================================================
// WebWallpaperModule — Constructor
// ============================================================================
WebWallpaperModule::WebWallpaperModule(const nlohmann::json& settings) {
    const auto& s = Settings::Instance(settings);
    htmlPath_ = s.path;
    createWindow();
}

// ============================================================================
// WebWallpaperModule — Destructor
// ============================================================================
WebWallpaperModule::~WebWallpaperModule() {
    cleanupWebView2();

    if (hwnd_) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }

    UnregisterClassW(WINDOW_CLASS_NAME, GetModuleHandle(nullptr));
}

// ============================================================================
// WebWallpaperModule — hwnd()
// ============================================================================
HWND WebWallpaperModule::hwnd() const {
    return hwnd_;
}

// ============================================================================
// WebWallpaperModule — createWindow()
// ============================================================================
void WebWallpaperModule::createWindow() {
    HINSTANCE hInstance = GetModuleHandle(nullptr);

    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = wndProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = WINDOW_CLASS_NAME;

    ATOM atom = RegisterClassExW(&wc);
    if (!atom) {
        MessageBoxA(nullptr,
                    "Failed to register window class.",
                    "Web Wallpaper — Error",
                    MB_OK | MB_ICONERROR);
        return;
    }

    int width  = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    int x      = GetSystemMetrics(SM_XVIRTUALSCREEN);
    int y      = GetSystemMetrics(SM_YVIRTUALSCREEN);

    hwnd_ = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        WINDOW_CLASS_NAME,
        L"Web Wallpaper",
        WS_POPUP,
        x, y, width, height,
        nullptr,
        nullptr,
        hInstance,
        this                      // pass 'this' as lpParam
    );

    if (!hwnd_) {
        MessageBoxA(nullptr,
                    "Failed to create wallpaper window.",
                    "Web Wallpaper — Error",
                    MB_OK | MB_ICONERROR);
        return;
    }

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
}

// ============================================================================
// WebWallpaperModule — initWebView2()  (blocking init with message pump)
// ============================================================================
bool WebWallpaperModule::initWebView2() {
    // Create a per-module user data folder
    WCHAR tempPath[MAX_PATH];
    GetTempPathW(MAX_PATH, tempPath);
    std::wstring userDataDir = std::wstring(tempPath) + L"AnimuraWebWallpaper\\";
    CreateDirectoryW(userDataDir.c_str(), nullptr);

    // Synchronisation event for the async init chain
    HANDLE initEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!initEvent) return false;

    bool initSuccess = false;

    // ---------- Step 1: create the WebView2 environment ----------
    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr,                          // browserExecutableFolder (use system default)
        userDataDir.c_str(),             // userDataFolder
        nullptr,                          // environmentOptions
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [this, &initSuccess, initEvent](HRESULT result,
                                             ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(result) || !env) {
                    SetEvent(initEvent);
                    return S_OK;
                }

                env_ = env;

                // ---------- Step 2: create the controller ----------
                HRESULT ctrlHr = env->CreateCoreWebView2Controller(
                    hwnd_,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [this, &initSuccess, initEvent](
                            HRESULT result2,
                            ICoreWebView2Controller* controller) -> HRESULT {
                            if (SUCCEEDED(result2) && controller) {
                                controller_ = controller;
                                controller_->get_CoreWebView2(webview_.GetAddressOf());
                                initSuccess = true;
                            }
                            SetEvent(initEvent);
                            return S_OK;
                        }).Get()
                );

                if (FAILED(ctrlHr)) {
                    SetEvent(initEvent);
                }

                return S_OK;
            }).Get()
    );

    if (FAILED(hr)) {
        CloseHandle(initEvent);
        return false;
    }

    // ---------- Pump messages until init completes or shutdown ----------
    while (running_) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) {
                running_ = false;
                break;
            }
        }

        DWORD waitResult = MsgWaitForMultipleObjects(1, &initEvent, FALSE, 10, QS_ALLINPUT);
        if (waitResult == WAIT_OBJECT_0) {
            break;  // event signalled — init done (success or failure)
        }
        // Otherwise, more messages or timeout — keep pumping
    }

    CloseHandle(initEvent);

    if (!initSuccess) {
        MessageBoxA(nullptr,
                    "Failed to initialize WebView2.\n\n"
                    "Please ensure the WebView2 Runtime is installed.\n"
                    "Download: https://go.microsoft.com/fwlink/p/?LinkId=2124703",
                    "Web Wallpaper — WebView2 Error",
                    MB_OK | MB_ICONERROR);
        return false;
    }

    // ---------- Configure WebView2 settings ----------
    ICoreWebView2Settings* settings = nullptr;
    if (SUCCEEDED(webview_->get_Settings(&settings)) && settings) {
        settings->put_IsScriptEnabled(TRUE);
        settings->put_AreDefaultScriptDialogsEnabled(TRUE);
        settings->put_IsWebMessageEnabled(FALSE);
        settings->put_AreDevToolsEnabled(FALSE);
        settings->put_IsStatusBarEnabled(FALSE);
    }

    // Resize controller to fill the parent window
    RECT bounds;
    GetClientRect(hwnd_, &bounds);
    controller_->put_Bounds(bounds);

    // Find and cache the WebView2 widget child HWND for input forwarding
    g_webviewChild = findWebViewChild(hwnd_);

    return true;
}

// ============================================================================
// WebWallpaperModule — navigateToFile()
// ============================================================================
void WebWallpaperModule::navigateToFile() {
    std::wstring widePath = utf8ToWide(htmlPath_);
    std::filesystem::path fsPath(widePath);

    if (!std::filesystem::exists(fsPath)) {
        MessageBoxA(nullptr,
                    "The specified HTML file does not exist.",
                    "Web Wallpaper — Error",
                    MB_OK | MB_ICONERROR);
        running_ = false;
        return;
    }

    std::wstring uri = pathToFileUri(fsPath);
    webview_->Navigate(uri.c_str());
}

// ============================================================================
// WebWallpaperModule — cleanupWebView2()
// ============================================================================
void WebWallpaperModule::cleanupWebView2() {
    // Remove input hooks first — they reference g_webviewChild
    if (g_mouseHook) {
        UnhookWindowsHookEx(g_mouseHook);
        g_mouseHook = nullptr;
    }
    if (g_keyboardHook) {
        UnhookWindowsHookEx(g_keyboardHook);
        g_keyboardHook = nullptr;
    }
    g_webviewChild = nullptr;

    // Release in correct order: WebView first, then Controller, then Environment
    webview_.Reset();
    controller_.Reset();
    env_.Reset();
}

// ============================================================================
// WebWallpaperModule — run()
// ============================================================================
void WebWallpaperModule::run() {
    // Validate settings
    if (htmlPath_.empty()) {
        MessageBoxA(nullptr,
                    "No HTML file path specified in settings.",
                    "Web Wallpaper — Error",
                    MB_OK | MB_ICONERROR);
        return;
    }

    if (!validateHtmlPath(htmlPath_)) {
        std::string msg = "Invalid HTML file:\n\n";
        msg += htmlPath_;
        msg += "\n\nThe file must exist and have a .html extension.";
        MessageBoxA(nullptr, msg.c_str(),
                    "Web Wallpaper — Error",
                    MB_OK | MB_ICONERROR);
        return;
    }

    if (!hwnd_) {
        MessageBoxA(nullptr,
                    "Window was not created — module construction may have failed.",
                    "Web Wallpaper — Error",
                    MB_OK | MB_ICONERROR);
        return;
    }

    // COM must be initialised on this thread (WebView2 requires STA)
    HRESULT coHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(coHr)) {
        MessageBoxA(nullptr,
                    "Failed to initialize COM.",
                    "Web Wallpaper — Error",
                    MB_OK | MB_ICONERROR);
        return;
    }

    running_   = true;
    g_moduleInstance = this;

    if (!initWebView2()) {
        running_ = false;
        g_moduleInstance = nullptr;
        cleanupWebView2();
        CoUninitialize();
        return;
    }

    navigateToFile();

    // Install low-level global hooks to capture input system-wide
    HINSTANCE hMod = GetModuleHandle(nullptr);
    g_mouseHook    = SetWindowsHookExW(WH_MOUSE_LL,    lowLevelMouseProc,    hMod, 0);
    g_keyboardHook = SetWindowsHookExW(WH_KEYBOARD_LL, lowLevelKeyboardProc, hMod, 0);

    // ---------- Main message loop ----------
    MSG msg = {};
    while (running_ && GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    // ---------- Cleanup ----------
    cleanupWebView2();

    CoUninitialize();
    running_        = false;
    g_moduleInstance = nullptr;
}

// ============================================================================
// WebWallpaperModule — stop()
// ============================================================================
void WebWallpaperModule::stop() {
    running_ = false;
    // Post a benign message to unblock GetMessage if the loop is idle
    if (hwnd_) {
        PostMessageW(hwnd_, WM_NULL, 0, 0);
    }
}

// ============================================================================
// WebWallpaperModule — wndProc()
// ============================================================================
LRESULT CALLBACK WebWallpaperModule::wndProc(HWND hwnd,
                                              UINT msg,
                                              WPARAM wParam,
                                              LPARAM lParam) {
    // Retrieve 'this' pointer on creation
    WebWallpaperModule* self = reinterpret_cast<WebWallpaperModule*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<WebWallpaperModule*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return 0;
    }

    case WM_SIZE:
        // Resize the WebView2 controller to fill the client area
        if (self && self->controller_) {
            RECT bounds;
            GetClientRect(hwnd, &bounds);
            self->controller_->put_Bounds(bounds);
        }
        return 0;

    case WM_ERASEBKGND:
        // Prevent flicker — WebView2 paints the entire client area
        return 1;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
