#include "settings.hpp"

Settings::Settings(const nlohmann::json &j) { loadFromJson(j); }

Settings &Settings::Instance(const nlohmann::json &j) noexcept {
  static Settings instance(j);
  return instance;
}

void Settings::loadFromJson(const nlohmann::json &j) {
  fps = j["fps"];
  vsync = j["vsync"];

  const auto &blackhole = j["blackhole"];
  gravatationalLensing = blackhole["gravatational-lensing"];
  renderBlackHole = blackhole["render-black-hole"];

  const auto &camera = j["camera"];
  mouseControl = camera["mouse-control"];
  cameraRoll = camera["camera-roll"];
  frontView = camera["front-view"];
  topView = camera["top-view"];
  initialRotationX = camera["initial-rotation-x"];
  initialRotationY = camera["initial-rotation-y"];
  initialRotationZ = camera["initial-rotation-z"];
  rotationSpeedX = camera["rotation-speed-x"];
  rotationSpeedY = camera["rotation-speed-y"];
  rotationSpeedZ = camera["rotation-speed-z"];

  const auto &adisk = j["adisk"];
  adiskEnabled = adisk["enabled"];
  adiskParticle = adisk["particle"];
  adiskDensityV = adisk["density-v"];
  adiskDensityH = adisk["density-h"];
  adiskHeight = adisk["height"];
  adiskLit = adisk["lit"];
  adiskNoiseLOD = adisk["noise-lod"];
  adiskNoiseScale = adisk["noise-scale"];
  adiskSpeed = adisk["speed"];

  const auto &bloom = j["bloom"];
  bloomIterations = bloom["iterations"];
  bloomStrength = bloom["strength"];

  const auto &tonemapping = j["tonemapping"];
  tonemappingEnabled = tonemapping["enabled"];
  gamma = tonemapping["gamma"];
}

nlohmann::json Settings::toJson() const {
  return nlohmann::json{
      {"fps", fps},
      {"vsync", vsync},
      {"blackhole",
       {{"gravatational-lensing", gravatationalLensing},
        {"render-black-hole", renderBlackHole}}},
      {"camera",
       {{"mouse-control", mouseControl},
        {"camera-roll", cameraRoll},
        {"front-view", frontView},
        {"top-view", topView},
        {"initial-rotation-x", initialRotationX},
        {"initial-rotation-y", initialRotationY},
        {"initial-rotation-z", initialRotationZ},
        {"rotation-speed-x", rotationSpeedX},
        {"rotation-speed-y", rotationSpeedY},
        {"rotation-speed-z", rotationSpeedZ}}},
      {"adisk",
       {{"enabled", adiskEnabled},
        {"particle", adiskParticle},
        {"density-v", adiskDensityV},
        {"density-h", adiskDensityH},
        {"height", adiskHeight},
        {"lit", adiskLit},
        {"noise-lod", adiskNoiseLOD},
        {"noise-scale", adiskNoiseScale},
        {"speed", adiskSpeed}}},
      {"bloom", {{"iterations", bloomIterations}, {"strength", bloomStrength}}},
      {"tonemapping", {{"enabled", tonemappingEnabled}, {"gamma", gamma}}}};
}
