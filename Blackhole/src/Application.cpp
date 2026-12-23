#include <Application.hpp>
#include <shaders.hpp>

#include <thread>

namespace {

float boolUniform(bool value) { return value ? 1.0f : 0.0f; }

void glfwErrorCallback(int error, const char *description) {
  fprintf(stderr, "Glfw Error %d: %s\n", error, description);
}

} // namespace

void Application::mouseCallback(GLFWwindow *window, double x, double y) {
  if (auto *app = static_cast<Application *>(glfwGetWindowUserPointer(window))) {
    app->mouseX_ = static_cast<float>(x);
    app->mouseY_ = static_cast<float>(y);
  }
}

Application::Application(const nlohmann::json &settingsJson)
    : settings_(Settings::Instance(settingsJson)),
      scrWidth_(GetSystemMetrics(SM_CXVIRTUALSCREEN)),
      scrHeight_(GetSystemMetrics(SM_CYVIRTUALSCREEN)),
      stepInterval_(1.0f / settings_.fps) {
  glfwSetErrorCallback(glfwErrorCallback);
  if (!glfwInit())
    throw std::runtime_error("Failed to initialize GLFW.");

  glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
  window = glfwCreateWindow(scrWidth_, scrHeight_, "Wormhole", NULL, NULL);
  if (window == NULL)
    throw std::runtime_error("Failed to create GLFW window.");

  hwnd_ = glfwGetWin32Window(window);
  glfwSetWindowUserPointer(window, this);
  glfwMakeContextCurrent(window);
  glfwSwapInterval(settings_.vsync ? 1 : 0);
  glfwSetCursorPosCallback(window, Application::mouseCallback);
  glfwSetWindowPos(window, 0, 0);

  if (glewInit() != GLEW_OK) {
    fprintf(stderr, "Failed to initialize OpenGL loader!\n");
    throw std::runtime_error("Failed to initialize GLEW.");
  }

  if (0) {
    glEnable(GL_DEBUG_OUTPUT);
    glDebugMessageCallback(GLDebugMessageCallback, nullptr);
  }

  initRenderResources();
}

void Application::initRenderResources() {
  quadVAO_ = createQuadVAO();
  glBindVertexArray(quadVAO_);

  galaxy_ = loadCubemap("assets/skybox_nebula_dark");
  colorMap_ = loadTexture2D("assets/color_map.png");

  texBlackhole_ = createColorTexture(scrWidth_, scrHeight_);
  texBrightness_ = createColorTexture(scrWidth_, scrHeight_);
  texBloomFinal_ = createColorTexture(scrWidth_, scrHeight_);
  texTonemapped_ = createColorTexture(scrWidth_, scrHeight_);

  for (int i = 0; i < kMaxBloomIter; i++) {
    texDownsampled_[i] =
        createColorTexture(scrWidth_ >> (i + 1), scrHeight_ >> (i + 1));
    texUpsampled_[i] = createColorTexture(scrWidth_ >> i, scrHeight_ >> i);
  }

  passthroughProgram_ = createShaderProgram(simple_vert, passthrough_frag);
  glUseProgram(passthroughProgram_);
  glUniform1i(glGetUniformLocation(passthroughProgram_, "texture0"), 0);
  glUseProgram(0);
}

void Application::destroyRenderResources() {
  renderCache_.destroy();

  auto deleteTexture = [](GLuint texture) {
    if (texture != 0) {
      glDeleteTextures(1, &texture);
    }
  };

  deleteTexture(galaxy_);
  deleteTexture(colorMap_);
  deleteTexture(texBlackhole_);
  deleteTexture(texBrightness_);
  deleteTexture(texBloomFinal_);
  deleteTexture(texTonemapped_);

  for (int i = 0; i < kMaxBloomIter; i++) {
    deleteTexture(texDownsampled_[i]);
    deleteTexture(texUpsampled_[i]);
    texDownsampled_[i] = 0;
    texUpsampled_[i] = 0;
  }

  galaxy_ = 0;
  colorMap_ = 0;
  texBlackhole_ = 0;
  texBrightness_ = 0;
  texBloomFinal_ = 0;
  texTonemapped_ = 0;

  if (passthroughProgram_ != 0) {
    glDeleteProgram(passthroughProgram_);
    passthroughProgram_ = 0;
  }

  if (quadVAO_ != 0) {
    glDeleteVertexArrays(1, &quadVAO_);
    quadVAO_ = 0;
  }
}

void Application::renderPassthrough(GLuint inputColorTexture,
                                    GLuint destFramebuffer) {
  glBindFramebuffer(GL_FRAMEBUFFER, destFramebuffer);
  glDisable(GL_DEPTH_TEST);
  glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  glUseProgram(passthroughProgram_);
  glUniform2f(glGetUniformLocation(passthroughProgram_, "resolution"),
              static_cast<float>(scrWidth_), static_cast<float>(scrHeight_));
  glUniform1f(glGetUniformLocation(passthroughProgram_, "time"),
              static_cast<float>(glfwGetTime()));

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, inputColorTexture);
  glDrawArrays(GL_TRIANGLES, 0, 6);
  glUseProgram(0);
}

void Application::run() {
  glfwMakeContextCurrent(window);
  glBindVertexArray(quadVAO_);

  auto previous = std::chrono::high_resolution_clock::now();

  while (this->running) {
    const auto now = std::chrono::high_resolution_clock::now();
    const GameTickDuration dt = now - previous;
    previous = now;

    glfwPollEvents();

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);

    double dMouseX, dMouseY;
    glfwGetCursorPos(window, &dMouseX, &dMouseY);
    mouseX_ = static_cast<float>(dMouseX);
    mouseY_ = static_cast<float>(dMouseY);

    {
      RenderToTextureInfo rtti;
      rtti.fragShader = blackhole_main_frag;
      rtti.cubemapUniforms["galaxy"] = galaxy_;
      rtti.textureUniforms["colorMap"] = colorMap_;
      rtti.floatUniforms["mouseX"] = mouseX_;
      rtti.floatUniforms["mouseY"] = mouseY_;
      rtti.targetTexture = texBlackhole_;
      rtti.width = scrWidth_;
      rtti.height = scrHeight_;

      rtti.floatUniforms["gravatationalLensing"] =
          boolUniform(settings_.gravatationalLensing);
      rtti.floatUniforms["renderBlackHole"] =
          boolUniform(settings_.renderBlackHole);
      rtti.floatUniforms["mouseControl"] = boolUniform(settings_.mouseControl);
      rtti.floatUniforms["cameraRoll"] = settings_.cameraRoll;
      rtti.floatUniforms["frontView"] = boolUniform(settings_.frontView);
      rtti.floatUniforms["topView"] = boolUniform(settings_.topView);
      rtti.floatUniforms["initialRotationX"] = settings_.initialRotationX;
      rtti.floatUniforms["initialRotationY"] = settings_.initialRotationY;
      rtti.floatUniforms["initialRotationZ"] = settings_.initialRotationZ;
      rtti.floatUniforms["rotationSpeedX"] = settings_.rotationSpeedX;
      rtti.floatUniforms["rotationSpeedY"] = settings_.rotationSpeedY;
      rtti.floatUniforms["rotationSpeedZ"] = settings_.rotationSpeedZ;
      rtti.floatUniforms["adiskEnabled"] = boolUniform(settings_.adiskEnabled);
      rtti.floatUniforms["adiskParticle"] = boolUniform(settings_.adiskParticle);
      rtti.floatUniforms["adiskDensityV"] = settings_.adiskDensityV;
      rtti.floatUniforms["adiskDensityH"] = settings_.adiskDensityH;
      rtti.floatUniforms["adiskHeight"] = settings_.adiskHeight;
      rtti.floatUniforms["adiskLit"] = settings_.adiskLit;
      rtti.floatUniforms["adiskNoiseLOD"] = settings_.adiskNoiseLOD;
      rtti.floatUniforms["adiskNoiseScale"] = settings_.adiskNoiseScale;
      rtti.floatUniforms["adiskSpeed"] = settings_.adiskSpeed;

      renderToTexture(rtti, renderCache_);
    }

    {
      RenderToTextureInfo rtti;
      rtti.fragShader = bloom_brightness_pass_frag;
      rtti.textureUniforms["texture0"] = texBlackhole_;
      rtti.targetTexture = texBrightness_;
      rtti.width = scrWidth_;
      rtti.height = scrHeight_;
      renderToTexture(rtti, renderCache_);
    }

    const int bloomIterations = settings_.bloomIterations;
    for (int level = 0; level < bloomIterations; level++) {
      RenderToTextureInfo rtti;
      rtti.fragShader = bloom_downsample_frag;
      rtti.textureUniforms["texture0"] =
          level == 0 ? texBrightness_ : texDownsampled_[level - 1];
      rtti.targetTexture = texDownsampled_[level];
      rtti.width = scrWidth_ >> (level + 1);
      rtti.height = scrHeight_ >> (level + 1);
      renderToTexture(rtti, renderCache_);
    }

    for (int level = bloomIterations - 1; level >= 0; level--) {
      RenderToTextureInfo rtti;
      rtti.fragShader = bloom_upsample_frag;
      rtti.textureUniforms["texture0"] = level == bloomIterations - 1
                                             ? texDownsampled_[level]
                                             : texUpsampled_[level + 1];
      rtti.textureUniforms["texture1"] =
          level == 0 ? texBrightness_ : texDownsampled_[level - 1];
      rtti.targetTexture = texUpsampled_[level];
      rtti.width = scrWidth_ >> level;
      rtti.height = scrHeight_ >> level;
      renderToTexture(rtti, renderCache_);
    }

    {
      RenderToTextureInfo rtti;
      rtti.fragShader = bloom_composite_frag;
      rtti.textureUniforms["texture0"] = texBlackhole_;
      rtti.textureUniforms["texture1"] = texUpsampled_[0];
      rtti.targetTexture = texBloomFinal_;
      rtti.width = scrWidth_;
      rtti.height = scrHeight_;
      rtti.floatUniforms["bloomStrength"] = settings_.bloomStrength;
      renderToTexture(rtti, renderCache_);
    }

    {
      RenderToTextureInfo rtti;
      rtti.fragShader = tonemapping_frag;
      rtti.textureUniforms["texture0"] = texBloomFinal_;
      rtti.targetTexture = texTonemapped_;
      rtti.width = scrWidth_;
      rtti.height = scrHeight_;
      rtti.floatUniforms["tonemappingEnabled"] =
          boolUniform(settings_.tonemappingEnabled);
      rtti.floatUniforms["gamma"] = settings_.gamma;
      renderToTexture(rtti, renderCache_);
    }

    renderPassthrough(texTonemapped_);

    glfwSwapBuffers(window);

    if (!settings_.vsync) {
      if (dt < stepInterval_) {
        const auto remaining = stepInterval_ - dt;
        const float total = remaining.count() + fractionalTime_;

        const int sleepMilliseconds = static_cast<int>(total * 1'000.0f);
        fractionalTime_ =
            total - static_cast<float>(sleepMilliseconds) * 0.001f;

        if (sleepMilliseconds > 0) {
          std::this_thread::sleep_for(
              std::chrono::milliseconds(sleepMilliseconds));
        }
      } else {
        fractionalTime_ -= (std::max)((dt - stepInterval_).count(), 0.0f);
      }
    }
  }

  if (window != nullptr) {
    glfwMakeContextCurrent(window);
    destroyRenderResources();
    glfwDestroyWindow(window);
    window = nullptr;
    hwnd_ = nullptr;
  }
  glfwTerminate();
}

void Application::stop() { this->running = false; }

Application::~Application() {
  if (window != nullptr) {
    glfwMakeContextCurrent(window);
    destroyRenderResources();
    glfwDestroyWindow(window);
    window = nullptr;
    hwnd_ = nullptr;
    glfwTerminate();
  }
}
