# Fluid Flow — Animura Wallpaper Module

Native C++ / OpenGL 3.3 port of Pavel Dobryakov's
[WebGL Fluid Simulation](https://github.com/PavelDoGreat/WebGL-Fluid-Simulation).

The whole GPU simulation pipeline is reproduced without the browser:

- Velocity advection + dissipation, vorticity confinement (`curl`), divergence,
  pressure decay, Jacobi pressure solve, gradient subtraction
- Dye/color advection with dissipation and hue cycling
- Half-float (`RGBA16F` / `RG16F` / `R16F`) ping-pong framebuffers
- Bloom (prefilter + down/up blur chain with dithered compositing)
- Sunrays (mask + radial blur)
- Shading, background color, transparency
- Pointer-drag splats and random splats

Simulation logic (`FluidSimulation`) is independent of the Animura module
lifecycle (`Application`). Shaders and the dithering texture are embedded at
build time.

## Building

Requirements: CMake 3.30+, Visual Studio 2022, Windows 10/11, OpenGL 3.3 GPU.

```bash
# Debug
cmake --preset debug
cmake --build --preset debug

# Release
cmake --preset release
cmake --build --preset release
```

Output packages:

- `build/Debug/` — `module.dll`, `glfw3.dll`, `module.json`, `schema.json`, `settings.json`, `preview.jpg`
- `build/Release/` — same layout

Copy the contents of `build/Release/` to `Animura/modules/fluid-flow/` (or zip
it with `module.json` at the root and install it from Animura).

## Settings

See `resource/settings.json` for defaults and `resource/schema.json` for the
Animura settings panel schema. The original simulation defaults are preserved;
`interaction.auto-splats` is a wallpaper-specific addition so the fluid keeps
producing motion without user input.

## Attribution

Based on WebGL Fluid Simulation, Copyright (c) 2017 Pavel Dobryakov — MIT
License (see `LICENSE`).
