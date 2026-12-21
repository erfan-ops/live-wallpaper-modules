#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <exdisp.h>
#include <shlguid.h>
#include <shlwapi.h>

#include <atlbase.h>
#include <atlalloc.h>

#include <iostream>
#include <string>
#include <cmath>
#include <algorithm>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "uuid.lib")

// ------------------------------------------------------------
// Configuration
// ------------------------------------------------------------

constexpr wchar_t TARGET_ICON[] = L"Steam";

constexpr double SPEED_X = 5.0;
constexpr double SPEED_Y = 3.5;

constexpr DWORD FRAME_DELAY_MS = 16;

// ------------------------------------------------------------
// Find desktop IFolderView
// ------------------------------------------------------------

HRESULT FindDesktopFolderView(
    REFIID riid,
    void** ppv)
{
    CComPtr<IShellWindows> shellWindows;

    HRESULT hr = CoCreateInstance(
        CLSID_ShellWindows,
        nullptr,
        CLSCTX_LOCAL_SERVER,
        IID_PPV_ARGS(&shellWindows)
    );

    if (FAILED(hr))
        return hr;

    CComVariant location(CSIDL_DESKTOP);
    CComVariant empty;

    long hwnd = 0;
    CComPtr<IDispatch> dispatch;

    hr = shellWindows->FindWindowSW(
        &location,
        &empty,
        SWC_DESKTOP,
        &hwnd,
        SWFO_NEEDDISPATCH,
        &dispatch
    );

    if (FAILED(hr))
        return hr;

    CComQIPtr<IServiceProvider> serviceProvider(dispatch);

    if (!serviceProvider)
        return E_NOINTERFACE;

    CComPtr<IShellBrowser> browser;

    hr = serviceProvider->QueryService(
        SID_STopLevelBrowser,
        IID_PPV_ARGS(&browser)
    );

    if (FAILED(hr))
        return hr;

    CComPtr<IShellView> shellView;

    hr = browser->QueryActiveShellView(&shellView);

    if (FAILED(hr))
        return hr;

    return shellView->QueryInterface(riid, ppv);
}

// ------------------------------------------------------------
// Find desktop item by display name
// ------------------------------------------------------------

HRESULT FindDesktopItem(
    IFolderView* view,
    const wchar_t* target,
    CComHeapPtr<ITEMID_CHILD>& result)
{
    CComPtr<IShellFolder> folder;

    HRESULT hr = view->GetFolder(
        IID_PPV_ARGS(&folder)
    );

    if (FAILED(hr))
        return hr;

    CComPtr<IEnumIDList> enumerator;

    hr = view->Items(
        SVGIO_ALLVIEW,
        IID_PPV_ARGS(&enumerator)
    );

    if (FAILED(hr))
        return hr;

    CComHeapPtr<ITEMID_CHILD> item;

    while (enumerator->Next(1, &item, nullptr) == S_OK)
    {
        STRRET displayName{};
        wchar_t name[MAX_PATH]{};

        hr = folder->GetDisplayNameOf(
            item,
            SHGDN_INFOLDER,
            &displayName
        );

        if (SUCCEEDED(hr))
        {
            hr = StrRetToBufW(
                &displayName,
                item,
                name,
                MAX_PATH
            );

            if (SUCCEEDED(hr) &&
                _wcsicmp(name, target) == 0)
            {
                result.Attach(item.Detach());
                return S_OK;
            }
        }

        item.Free();
    }

    return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
}

// ------------------------------------------------------------
// Move desktop item
// ------------------------------------------------------------

HRESULT MoveDesktopItem(
    IFolderView* view,
    PCUITEMID_CHILD item,
    POINT& position)
{
    PCUITEMID_CHILD items[] = { item };

    return view->SelectAndPositionItems(
        1,
        items,
        &position,
        SVSI_POSITIONITEM
    );
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

int __cdecl wmain()
{
    HRESULT coHr = CoInitializeEx(
        nullptr,
        COINIT_APARTMENTTHREADED
    );

    if (FAILED(coHr))
    {
        std::wcerr << L"COM initialization failed: "
                   << std::hex << coHr << L"\n";
        return -1;
    }

    CComPtr<IFolderView> view;

    HRESULT hr = FindDesktopFolderView(
        IID_PPV_ARGS(&view)
    );

    if (FAILED(hr))
    {
        std::wcerr << L"Could not find desktop view.\n";
        CoUninitialize();
        return -1;
    }

    CComHeapPtr<ITEMID_CHILD> steamIcon;

    hr = FindDesktopItem(
        view,
        TARGET_ICON,
        steamIcon
    );

    if (FAILED(hr))
    {
        std::wcerr << L"Steam desktop icon not found.\n";
        CoUninitialize();
        return -1;
    }

    // Initial position
    POINT position{};

    hr = view->GetItemPosition(
        steamIcon,
        &position
    );

    if (FAILED(hr))
    {
        std::wcerr << L"Could not get icon position.\n";
        CoUninitialize();
        return -1;
    }

    // Virtual desktop dimensions (supports multiple monitors)
    const int screenLeft = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int screenTop = GetSystemMetrics(SM_YVIRTUALSCREEN);

    const int screenWidth = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int screenHeight = GetSystemMetrics(SM_CYVIRTUALSCREEN);

    // Approximate icon bounding dimensions
    const int iconWidth = GetSystemMetrics(SM_CXICON);
    const int iconHeight = GetSystemMetrics(SM_CYICON);

    // Movement state
    double x = position.x;
    double y = position.y;

    double vx = SPEED_X;
    double vy = SPEED_Y;

    const double minX = screenLeft;
    const double minY = screenTop;

    const double maxX = screenLeft + screenWidth - iconWidth;
    const double maxY = screenTop + screenHeight - iconHeight;

    std::wcout << L"Moving Steam icon. Press ESC to stop.\n";

    // --------------------------------------------------------
    // Animation loop
    // --------------------------------------------------------

    while (!(GetAsyncKeyState(VK_ESCAPE) & 0x8000))
    {
        x += vx;
        y += vy;

        // Horizontal collision
        if (x <= minX)
        {
            x = minX;
            vx = std::abs(vx);
        }
        else if (x >= maxX)
        {
            x = maxX;
            vx = -std::abs(vx);
        }

        // Vertical collision
        if (y <= minY)
        {
            y = minY;
            vy = std::abs(vy);
        }
        else if (y >= maxY)
        {
            y = maxY;
            vy = -std::abs(vy);
        }

        position.x = static_cast<LONG>(std::round(x));
        position.y = static_cast<LONG>(std::round(y));

        hr = MoveDesktopItem(
            view,
            steamIcon,
            position
        );

        HWND desktop = GetShellWindow();

        if (desktop)
        {
            InvalidateRect(desktop, nullptr, TRUE);
            UpdateWindow(desktop);
        }

        if (FAILED(hr))
        {
            std::wcerr << L"Failed to move Steam icon: "
                       << std::hex << hr << L"\n";
            break;
        }

        Sleep(FRAME_DELAY_MS);
    }

    CoUninitialize();
    return 0;
}
