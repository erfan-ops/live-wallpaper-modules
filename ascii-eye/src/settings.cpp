#include <settings.hpp>

#include <algorithm>
#include <cctype>
#include <stdexcept>


namespace {
template <typename T>
T readValue(const nlohmann::json& j, const char* key, T fallback) {
    const auto it = j.find(key);
    if (it == j.end() || it->is_null()) {
        return fallback;
    }
    return it->get<T>();
}

std::string normalizeKey(const std::string& value) {
    std::string key;
    key.reserve(value.size());
    for (const unsigned char character : value) {
        if (std::isalnum(character) != 0) {
            key.push_back(static_cast<char>(std::tolower(character)));
        }
    }
    return key;
}
} // namespace


MatchingMode resolveMatchingMode(const nlohmann::json& value) {
    if (value.is_string()) {
        const std::string key = normalizeKey(value.get<std::string>());
        if (key == "brightness" || key == "luminance") {
            return MatchingMode::Brightness;
        }
        if (key == "squarederror") {
            return MatchingMode::SquaredError;
        }
        if (key == "correlation") {
            return MatchingMode::Correlation;
        }
        if (key == "weightederror") {
            return MatchingMode::WeightedError;
        }
        throw std::invalid_argument(
            "Unknown matching-mode: " + value.get<std::string>()
        );
    }

    if (value.is_number_integer()) {
        const int raw = value.get<int>();
        if (raw >= static_cast<int>(MatchingMode::Brightness)
            && raw <= static_cast<int>(MatchingMode::WeightedError)) {
            return static_cast<MatchingMode>(raw);
        }
    }

    throw std::invalid_argument("Invalid matching-mode value");
}

std::string resolveCharacterRamp(const std::string& value) {
    static const std::string standard = " .`-:+*_=|/\\(){}[]&%#@";
    static const std::string classic = " .,:;irs2hX39A#HS&GBM%@$";
    static const std::string sparse = " .:-=+*#%@";

    if (value == "standard") {
        return standard;
    }
    if (value == "classic") {
        return classic;
    }
    if (value == "sparse") {
        return sparse;
    }
    if (value == "reverse-standard") {
        std::string reversed = standard;
        std::reverse(reversed.begin(), reversed.end());
        return reversed;
    }
    return value;
}


Settings::Settings(const nlohmann::json& j) {
    loadFromJson(j);
}

Settings& Settings::Instance(const nlohmann::json& j) {
    static Settings instance(j);
    return instance;
}

void Settings::loadFromJson(const nlohmann::json& j) {
    targetFPS = 120.0f;
    vsync = false;
    timeScale = 3.0f;
    ascii = AsciiSettings{};
    bloom = BloomSettings{};

    targetFPS = readValue<float>(j, "fps", targetFPS);
    vsync = readValue<bool>(j, "vsync", vsync);
    timeScale = readValue<float>(j, "time-scale", timeScale);

    const nlohmann::json& ja =
        (j.contains("ascii") && j["ascii"].is_object()) ? j["ascii"] : j;

    ascii.enabled = readValue<bool>(ja, "enabled", ascii.enabled);
    ascii.cellWidth = readValue<int>(ja, "cell-width", ascii.cellWidth);
    ascii.cellHeight = readValue<int>(ja, "cell-height", ascii.cellHeight);
    ascii.contrast = readValue<float>(ja, "contrast", ascii.contrast);
    ascii.brightness = readValue<float>(ja, "brightness", ascii.brightness);
    ascii.colorIntensity = readValue<float>(
        ja,
        "color-intensity",
        ascii.colorIntensity
    );
    ascii.glyphThreshold = readValue<float>(
        ja,
        "glyph-threshold",
        ascii.glyphThreshold
    );
    ascii.sampleCount = readValue<int>(
        ja,
        "sample-count",
        ascii.sampleCount
    );
    ascii.matchingResolution = readValue<int>(
        ja,
        "matching-resolution",
        ascii.matchingResolution
    );
    ascii.glyphGain = readValue<float>(ja, "glyph-gain", ascii.glyphGain);

    if (ja.contains("matching-mode")) {
        ascii.matchingMode = resolveMatchingMode(ja["matching-mode"]);
    }

    if (ja.contains("character-ramp") && ja["character-ramp"].is_string()) {
        ascii.characterRamp = resolveCharacterRamp(
            ja["character-ramp"].get<std::string>()
        );
    }

    if (ja.contains("background-color") && ja["background-color"].is_array()) {
        const auto& color = ja["background-color"];
        if (color.size() == 3 || color.size() == 4) {
            ascii.backgroundColor = {
                color.at(0).get<float>(),
                color.at(1).get<float>(),
                color.at(2).get<float>(),
                color.size() == 4 ? color.at(3).get<float>() : 1.0f
            };
        }
    }

    if (j.contains("bloom") && j["bloom"].is_object()) {
        const auto& jb = j["bloom"];
        bloom.enabled = readValue<bool>(jb, "enabled", bloom.enabled);
        bloom.threshold = readValue<float>(jb, "threshold", bloom.threshold);
        bloom.softThreshold = readValue<float>(
            jb,
            "soft-threshold",
            bloom.softThreshold
        );
        bloom.intensity = readValue<float>(jb, "intensity", bloom.intensity);
        bloom.radius = readValue<int>(jb, "radius", bloom.radius);
        bloom.downsample = readValue<int>(jb, "downsample", bloom.downsample);
    }
}
