#pragma once

#include <nlohmann/json.hpp>

class Settings {
public:
  static Settings &Instance(const nlohmann::json &j) noexcept;

  void loadFromJson(const nlohmann::json &j);
  nlohmann::json toJson() const;

  Settings(const Settings &) = delete;
  Settings &operator=(const Settings &) = delete;
  Settings(Settings &&) = delete;
  Settings &operator=(Settings &&) = delete;

private:
  Settings(const nlohmann::json &j);

public:
  float fps = 60.0f;
  bool vsync = true;

  bool gravatationalLensing = true;
  bool renderBlackHole = true;

  bool mouseControl = false;
  float cameraRoll = 0.0f;
  bool frontView = false;
  bool topView = false;
  float initialRotationX = 0.0f;
  float initialRotationY = 0.0f;
  float initialRotationZ = 20.0f;
  float rotationSpeedX = 6.0f;
  float rotationSpeedY = 0.0f;
  float rotationSpeedZ = 0.0f;

  bool adiskEnabled = true;
  bool adiskParticle = true;
  float adiskDensityV = 2.0f;
  float adiskDensityH = 4.0f;
  float adiskHeight = 0.55f;
  float adiskLit = 0.25f;
  float adiskNoiseLOD = 5.0f;
  float adiskNoiseScale = 0.8f;
  float adiskSpeed = 0.5f;

  int bloomIterations = 8;
  float bloomStrength = 0.1f;

  bool tonemappingEnabled = true;
  float gamma = 2.5f;
};
