#pragma once

#include <atomic>
#include <chrono>

#include <Windows.h>

#include <GL/glew.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include "GLDebugMessageCallback.h"
#include "IWallpaperModule.hpp"
#include "render.h"
#include "settings.hpp"
#include "shader.h"
#include "texture.h"

class Application : public IWallpaperModule {
public:
  Application(const nlohmann::json &settingsJson);
  ~Application() override;
  Application(const Application &) = delete;
  Application &operator=(const Application &) = delete;

  void run() override;
  void stop() override;

  HWND hwnd() const override { return hwnd_; }

private:
  using GameTickDuration = std::chrono::duration<float>;

  static constexpr int kMaxBloomIter = 8;

  static void mouseCallback(GLFWwindow *window, double x, double y);

  void initRenderResources();
  void destroyRenderResources();
  void renderPassthrough(GLuint inputColorTexture, GLuint destFramebuffer = 0);

  HWND hwnd_{nullptr};
  Settings &settings_;
  std::atomic<bool> running{true};
  GLFWwindow *window{nullptr};

  int scrWidth_{0};
  int scrHeight_{0};
  float mouseX_{0.0f};
  float mouseY_{0.0f};

  GameTickDuration stepInterval_{};
  float fractionalTime_{0.0f};

  RenderCache renderCache_;
  GLuint quadVAO_{0};
  GLuint galaxy_{0};
  GLuint colorMap_{0};
  GLuint texBlackhole_{0};
  GLuint texBrightness_{0};
  GLuint texBloomFinal_{0};
  GLuint texTonemapped_{0};
  GLuint texDownsampled_[kMaxBloomIter]{};
  GLuint texUpsampled_[kMaxBloomIter]{};
  GLuint passthroughProgram_{0};
};
