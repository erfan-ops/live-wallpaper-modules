#include <application.hpp>

#include <fstream>

int main() {
    try {
        std::ifstream file("settings.json");
        nlohmann::json j;
        file >> j;
        Application app(j);
        app.run();
        return 0;
    }
    catch (std::exception& e) {
        MessageBoxA(nullptr, e.what(), "Error", MB_OK | MB_ICONERROR);
    }
}