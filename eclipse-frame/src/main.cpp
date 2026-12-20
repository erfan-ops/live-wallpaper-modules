#include <application.hpp>

#include <fstream>

int main() {
    try {
        std::ifstream file("settings.json");
        nlohmann::json j;
        file >> j;
        Application app(j);
        SetWindowPos(
            app.hwnd(),
            HWND_TOP,
            GetSystemMetrics(SM_XVIRTUALSCREEN),
            GetSystemMetrics(SM_YVIRTUALSCREEN),
            GetSystemMetrics(SM_CXVIRTUALSCREEN),
            GetSystemMetrics(SM_CYVIRTUALSCREEN),
            SWP_NOACTIVATE | SWP_SHOWWINDOW
        );
        app.run();
        return 0;
    }
    catch (std::exception& e) {
        MessageBoxA(nullptr, e.what(), "Error", MB_OK | MB_ICONERROR);
    }
}