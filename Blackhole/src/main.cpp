#include "Application.hpp"
#include "path_utils.hpp"

#include <fstream>
#include <Windows.h>

int main() {
  try {
    std::ifstream file(resolveResourcePath("settings.json"));
    nlohmann::json j;
    file >> j;
    Settings::Instance(j).loadFromJson(j);
    Application app(j);
    SetWindowPos(app.hwnd(), HWND_TOP, GetSystemMetrics(SM_XVIRTUALSCREEN),
                 GetSystemMetrics(SM_YVIRTUALSCREEN),
                 GetSystemMetrics(SM_CXVIRTUALSCREEN),
                 GetSystemMetrics(SM_CYVIRTUALSCREEN),
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
    app.run();
    return 0;
  } catch (std::exception &e) {
    MessageBoxA(nullptr, e.what(), "Error", MB_OK | MB_ICONERROR);
  }
}
