#pragma once

#include <array>

#include <nlohmann/json.hpp>

/**
 * User-configurable parameters for the Fluid Flow wallpaper.
 *
 * All defaults mirror the original WebGL Fluid Simulation configuration.
 * Parsing is tolerant: missing, mistyped or out-of-range values fall back
 * to defaults / are clamped to the ranges advertised in resource/schema.json.
 */
struct Settings {
    float targetFps = 60.0f;
    bool  vsync     = true;

    // Simulation (original `config` values)
    int   simResolution        = 128;
    int   dyeResolution        = 1024;
    float densityDissipation   = 1.0f;
    float velocityDissipation  = 0.2f;
    float pressure             = 0.8f;
    int   pressureIterations   = 20;
    float curl                 = 30.0f;
    bool  shading              = true;
    bool  colorful             = true;
    float colorUpdateSpeed     = 10.0f;
    bool  paused               = false;

    // Interaction / splats
    bool  mouseInteraction     = true;
    float splatRadius          = 0.25f;
    float splatForce           = 6000.0f;
    bool  autoSplats           = true;
    float autoSplatInterval    = 5.0f;
    int   autoSplatCount       = 5;

    // Bloom
    bool  bloom                = true;
    float bloomIntensity       = 0.8f;
    float bloomThreshold       = 0.6f;
    int   bloomIterations      = 8;
    int   bloomResolution      = 256;
    float bloomSoftKnee        = 0.7f;

    // Sunrays
    bool  sunrays              = true;
    float sunraysWeight        = 1.0f;
    int   sunraysResolution    = 196;

    // Background
    std::array<float, 4> backColor{0.0f, 0.0f, 0.0f, 1.0f};
    bool transparent = false;

    static Settings fromJson(const nlohmann::json& root);
};
