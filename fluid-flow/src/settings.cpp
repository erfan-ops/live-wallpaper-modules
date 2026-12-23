#include <settings.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>

namespace {

const nlohmann::json& group(const nlohmann::json& root, const char* key) {
    static const nlohmann::json empty = nlohmann::json::object();
    if (!root.is_object()) return empty;
    const auto it = root.find(key);
    if (it == root.end() || !it->is_object()) return empty;
    return *it;
}

float getFloat(const nlohmann::json& obj, const char* key, float fallback,
               float lo, float hi) {
    if (!obj.is_object()) return fallback;
    const auto it = obj.find(key);
    if (it == obj.end() || !it->is_number()) return fallback;
    const float value = it->get<float>();
    if (!std::isfinite(value)) return fallback;
    return std::clamp(value, lo, hi);
}

int getInt(const nlohmann::json& obj, const char* key, int fallback,
           int lo, int hi) {
    if (!obj.is_object()) return fallback;
    const auto it = obj.find(key);
    if (it == obj.end() || !it->is_number()) return fallback;
    const double raw = it->get<double>();
    if (!std::isfinite(raw)) return fallback;
    const double rounded = std::round(raw);
    if (rounded < static_cast<double>(lo)) return lo;
    if (rounded > static_cast<double>(hi)) return hi;
    return static_cast<int>(rounded);
}

bool getBool(const nlohmann::json& obj, const char* key, bool fallback) {
    if (!obj.is_object()) return fallback;
    const auto it = obj.find(key);
    if (it == obj.end() || !it->is_boolean()) return fallback;
    return it->get<bool>();
}

int getSelectInt(const nlohmann::json& obj, const char* key, int fallback,
                 std::initializer_list<int> allowed) {
    const int raw = getInt(obj, key, fallback, -1000000, 1000000);
    int best = fallback;
    int bestDistance = 1000000000;
    bool first = true;
    for (const int option : allowed) {
        if (first) {
            best = option;
            first = false;
        }
        const int distance = std::abs(option - raw);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = option;
        }
    }
    return best;
}

std::array<float, 4> getColor(const nlohmann::json& obj, const char* key,
                              std::array<float, 4> fallback) {
    if (!obj.is_object()) return fallback;
    const auto it = obj.find(key);
    if (it == obj.end() || !it->is_array() || it->size() < 3) return fallback;

    std::array<float, 4> result = fallback;
    for (std::size_t i = 0; i < 4; ++i) {
        if (i < it->size() && (*it)[i].is_number()) {
            const float value = (*it)[i].get<float>();
            if (std::isfinite(value)) {
                result[i] = std::clamp(value, 0.0f, 1.0f);
            }
        }
    }
    result[3] = 1.0f; // background is always drawn opaque in the original
    return result;
}

} // namespace

Settings Settings::fromJson(const nlohmann::json& root) {
    Settings s;

    const nlohmann::json empty = nlohmann::json::object();
    const nlohmann::json& r = root.is_object() ? root : empty;
    const nlohmann::json& sim = group(r, "simulation");
    const nlohmann::json& inter = group(r, "interaction");
    const nlohmann::json& bloomGroup = group(r, "bloom");
    const nlohmann::json& sunGroup = group(r, "sunrays");
    const nlohmann::json& bg = group(r, "background");

    s.targetFps = getFloat(r, "fps", s.targetFps, 1.0f, 240.0f);
    s.vsync = getBool(r, "vsync", s.vsync);

    s.simResolution = getSelectInt(sim, "sim-resolution", s.simResolution,
                                   {32, 64, 128, 256});
    s.dyeResolution = getSelectInt(sim, "dye-resolution", s.dyeResolution,
                                   {128, 256, 512, 1024});
    s.densityDissipation = getFloat(sim, "density-dissipation",
                                    s.densityDissipation, 0.0f, 4.0f);
    s.velocityDissipation = getFloat(sim, "velocity-dissipation",
                                     s.velocityDissipation, 0.0f, 4.0f);
    s.pressure = getFloat(sim, "pressure", s.pressure, 0.0f, 1.0f);
    s.pressureIterations = getInt(sim, "pressure-iterations",
                                  s.pressureIterations, 1, 100);
    s.curl = getFloat(sim, "vorticity", s.curl, 0.0f, 50.0f);
    s.shading = getBool(sim, "shading", s.shading);
    s.colorful = getBool(sim, "colorful", s.colorful);
    s.colorUpdateSpeed = getFloat(sim, "color-update-speed",
                                  s.colorUpdateSpeed, 0.0f, 60.0f);
    s.paused = getBool(sim, "paused", s.paused);

    s.mouseInteraction = getBool(inter, "mouse-interaction", s.mouseInteraction);
    s.splatRadius = getFloat(inter, "splat-radius", s.splatRadius, 0.01f, 1.0f);
    s.splatForce = getFloat(inter, "splat-force", s.splatForce, 0.0f, 20000.0f);
    s.autoSplats = getBool(inter, "auto-splats", s.autoSplats);
    s.autoSplatInterval = getFloat(inter, "auto-splat-interval",
                                   s.autoSplatInterval, 0.5f, 60.0f);
    s.autoSplatCount = getInt(inter, "auto-splat-count", s.autoSplatCount, 1, 20);

    s.bloom = getBool(bloomGroup, "enabled", s.bloom);
    s.bloomIntensity = getFloat(bloomGroup, "intensity",
                                s.bloomIntensity, 0.1f, 2.0f);
    s.bloomThreshold = getFloat(bloomGroup, "threshold",
                                s.bloomThreshold, 0.0f, 1.0f);
    s.bloomIterations = getInt(bloomGroup, "iterations",
                               s.bloomIterations, 1, 10);
    s.bloomResolution = getInt(bloomGroup, "resolution",
                               s.bloomResolution, 32, 512);
    s.bloomSoftKnee = getFloat(bloomGroup, "soft-knee",
                               s.bloomSoftKnee, 0.0f, 1.0f);

    s.sunrays = getBool(sunGroup, "enabled", s.sunrays);
    s.sunraysWeight = getFloat(sunGroup, "weight",
                               s.sunraysWeight, 0.3f, 1.0f);
    s.sunraysResolution = getInt(sunGroup, "resolution",
                                 s.sunraysResolution, 32, 512);

    s.backColor = getColor(bg, "color", s.backColor);
    s.transparent = getBool(bg, "transparent", s.transparent);

    return s;
}
