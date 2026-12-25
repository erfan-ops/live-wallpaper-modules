# ASCII Eye - Live Wallpaper Module

An Animura wallpaper module that ports the Python/ModernGL eye renderer to
C++23 and OpenGL 3.3 Core. The eye is ray-traced inside a fullscreen-quad
fragment shader, then post-processed through a GPU template-matching ASCII
pipeline.

## Features

- 3D eyeball with a red glowing iris, animated wavy pupil, sclera veins, and
  eyelids/cracked wall background.
- Mouse-tracking gaze using the desktop cursor position.
- GPU-only ASCII post-processing with squared-error, weighted-error,
  correlation, and legacy brightness matching modes.
- Configurable GPU bloom post-process with soft bright-pass extraction,
  downsampled separable Gaussian blur, and alpha-preserving composition.
- Cached glyph thumbnails, lazily allocated FBOs, and framebuffer resize
  handling.
- JSON-driven settings and schema for the Animura settings panel.

## Requirements

- Windows 10/11
- Visual Studio 2022 with the Desktop C++ workload
- CMake 3.30+
- OpenGL 3.3 capable GPU

The required GLFW, GLAD, GLM, nlohmann/json, and `glfw3.dll` files are bundled
in this repository.

## Building

```powershell
cmake --preset vs-release
cmake --build --preset release

cmake --preset vs-debug
cmake --build --preset debug
```

Build artifacts are written to `build/Release/` and `build/Debug/`. To use
the module with Animura, copy `module.dll`, `glfw3.dll`, `module.json`,
`schema.json`, `settings.json`, and `preview.png` into
`Animura/modules/ascii-eye/`.

## Rendering Pipeline

```text
eye.frag -> RGB8 eye FBO
                 |
                 v
ascii_target.frag -> R8 per-cell luminance target
                 |
                 +<-- ascii_template.frag -> cached R8 glyph thumbnails
                 |
                 v
ascii_select.frag -> RGBA32F cell selection (average color + glyph index)
                 |
                 v
ascii.frag -> final image
                 |
                 +-- bloom disabled --> final framebuffer (bypassed)
                 |
                 +-- bloom enabled --> RGBA8 base target
                                           |
                                           v
                                   bloom_bright.frag -> RGBA16F bright target
                                           |
                                           v
                                   bloom_downsample.frag -> reduced RGBA16F target
                                           |
                                           v
                                   bloom_blur.frag (H / V ping-pong)
                                           |
                                           v
                                   bloom_composite.frag -> final framebuffer
```

The eye shader remains responsible for the 3D eye scene. The ASCII renderer
only consumes the rendered eye texture and writes the final output. The bloom
stage consumes that final image only when enabled; when disabled, its shaders,
render targets, and passes are not created or executed. With ASCII disabled,
the raw eye output takes the same optional bloom stage. No CPU readbacks or
per-frame CPU image processing are used.

## Settings

All keyboard controls from the Python version are now in `settings.json` and
described by `schema.json` under the `ascii` group.

| Setting | Default | Description |
| --- | --- | --- |
| `fps` | `120` | Target frame rate when vsync is off. |
| `vsync` | `false` | Enable vertical synchronization. |
| `ascii.enabled` | `true` | Enable or disable the ASCII post-process. |
| `ascii.matching-mode` | `"squared-error"` | `squared-error`, `correlation`, `weighted-error`, or `brightness`. |
| `ascii.matching-resolution` | `10` | Internal template grid resolution per cell (2-16). |
| `ascii.cell-width` | `12` | Character cell width in pixels. |
| `ascii.cell-height` | `20` | Character cell height in pixels. |
| `ascii.contrast` | `1.15` | Luminance contrast before matching. |
| `ascii.brightness` | `0.04` | Luminance offset before matching. |
| `ascii.color-intensity` | `1.0` | Original color preservation strength. |
| `ascii.glyph-threshold` | `0.10` | Black cutoff used by the brightness target. |
| `ascii.glyph-gain` | `1.85` | Output brightness multiplier for glyph color. |
| `ascii.sample-count` | `9` | Center-color sample count in brightness mode (1-16). |
| `ascii.background-color` | `[0, 0, 0, 1]` | RGBA background composited behind glyphs; set alpha below `1` for transparency. |
| `ascii.character-ramp` | `"standard"` | Brightness-mode ramp preset: `standard`, `classic`, `sparse`, or `reverse-standard`. |
| `bloom.enabled` | `true` | Enable or disable the final-image bloom pass. |
| `bloom.threshold` | `0.8` | Luminance threshold for bright-pass extraction. |
| `bloom.soft-threshold` | `0.5` | Luminance width of the soft bright-pass transition below the threshold. |
| `bloom.intensity` | `0.7` | Strength of the composited glow. |
| `bloom.radius` | `5` | Gaussian blur radius in downsampled bloom pixels (1-16). |
| `bloom.downsample` | `4` | Bloom processing downsampling factor (2-8). |

## Module ABI

The DLL exports:

```cpp
extern "C" __declspec(dllexport)
IWallpaperModule* createModule(const char* settingsJson);
```

`Application` implements `IWallpaperModule` and follows Animura's worker-thread
lifecycle: creation, rendering, and destruction all happen on the same thread.
