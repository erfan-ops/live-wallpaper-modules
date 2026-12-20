#include <settings.hpp>

Settings::Settings(const nlohmann::json& j)
{
    loadFromJson(j);
}

Settings& Settings::Instance(const nlohmann::json& j)
{
    static Settings instance(j);
    return instance;
}

void Settings::loadFromJson(const nlohmann::json& j)
{
    path = j.value("path", "");
}
