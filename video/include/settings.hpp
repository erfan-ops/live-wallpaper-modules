#pragma once

#include <string>
#include <nlohmann/json.hpp>


class Settings {
public:
    static Settings& Instance(const nlohmann::json& j);

    void loadFromJson(const nlohmann::json& j);

    Settings(const Settings&) = delete;
    Settings& operator=(const Settings&) = delete;
    Settings(Settings&&) = delete;
    Settings& operator=(Settings&&) = delete;

private:
    Settings(const nlohmann::json& j);

public:
    std::string videoPath       = "";
    std::string scalingMode     = "fit";
    double      audioAmplitude  = 1.0;
    int         audioChunkSize  = 512;
};
