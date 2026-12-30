# Direct3D Effects Test Lab

A small Windows-native test harness intended for comparing shader-effect behavior through different Direct3D translation paths. The launcher lets you select Direct3D 9, 10, or 11 and then select an effect independently.

## Included test modes

- Baseline scene
- Lambert diffuse lighting
- Phong-style specular lighting
- A procedural projected-shadow test
- Approximate screen-space ambient occlusion
- Environment/reflection approximation
- Toon shading
- Distance fog
- Bloom-style bright-pass contribution
- Deferred-style ambient/direct-light composition
- Normal visualization
- Ambient plus direct lighting
- Depth visualization
- Rim lighting
- Procedural bump/normal-detail approximation

The scene is deliberately deterministic and asset-free. It is a shader diagnostic scene, not a production renderer. Several entries are visual approximations (notably AO, bloom, reflection, and deferred-style composition); the projected-shadow mode uses a simple analytic occluder rather than a shadow-map render pass. This first harness establishes repeatable shader/API paths. It does not yet implement full shadow-map, SSAO, SSR, multi-target G-buffer, cascaded-shadow, or physically based pipelines.

## Build

Requirements: Windows 10/11, Visual Studio 2022 C++ workload, Windows SDK, CMake 3.24+.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\Release\EffectLab.exe
```

Run the executable from the repository root so `shaders/effects.hlsl` is found. The GitHub Actions workflow builds Debug and Release x64 and uploads the Release executable.

## Test workflow

1. Select the Direct3D API in the top-left combo box.
2. Select an effect in the Effect combo box.
3. Press **Run selected test** (changing the effect also redraws).
4. Repeat the same effect under each API. Keep window size and driver settings constant when comparing captures.

## Current limitations

- The renderer uses a fullscreen shader to synthesize a simple sphere/floor scene. It is designed to isolate shader compilation, constant delivery, rasterization, and presentation across API versions.
- D3D9 uses Shader Model 3.0; D3D10/11 use Shader Model 4.0-compatible bytecode so the same source can be compiled for each API.
- No external textures, models, or runtime dependencies are required beyond the Windows graphics runtimes.
- This initial version is a baseline harness, not a complete implementation of every technique. The advanced effects should be upgraded to real multi-pass implementations as the first-pass API parity is validated.
