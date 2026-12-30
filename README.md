# Direct3D Effects Test Lab

A Windows-native diagnostic scene for comparing Direct3D 9, 10, and 11 rendering paths. The scene now uses triangle-list mesh geometry (a rotating 3D cube above a ground plane), perspective camera transforms, a depth buffer, per-vertex normals, and world-space lighting. It is continuously rendered rather than being a one-shot shader preview.

## Controls

- **Up / Down:** previous / next Direct3D API (9, 10, 11).
- **Left / Right:** previous / next effect.
- **F** or **Alt+Enter:** toggle fullscreen.
- The on-screen overlay displays the active API and effect. The fullscreen button is the only visible control.

## Effects

- Baseline scene
- Lambert diffuse lighting
- Phong-style specular lighting
- Projected-shadow approximation
- Approximate ambient occlusion
- Environment/reflection approximation
- Toon shading
- Distance fog
- Bloom-style bright-pass contribution
- Deferred-style ambient/direct-light composition
- Normal visualization
- Ambient plus direct lighting
- Depth visualization
- Rim lighting
- Procedural bump/detail

Some entries remain visual approximations: AO, bloom, reflection, and deferred-style composition are not yet full multi-pass implementations. The projected-shadow mode is an analytic approximation rather than a shadow-map pass. The purpose of this version is to provide real 3D geometry, perspective/depth testing, and consistent API selection for stereo and shader-path diagnostics.

## Build

Requirements: Windows 10/11, Visual Studio 2022 C++ workload, Windows SDK, CMake 3.24+.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\Release\EffectLab.exe
```

Run the executable from the repository root so `shaders/effects.hlsl` is found. GitHub Actions builds Debug and Release x64 and uploads the Release executable.

## Comparison notes

Use the same effect, window size, and driver settings for each API. D3D9 uses Shader Model 3.0; D3D10/11 use Shader Model 4.0-compatible bytecode. All three paths render the same mesh and camera scene with a real depth attachment. The application submits conventional mono geometry; stereo eye separation is expected to be introduced by the translation/stereo layer under test, not hard-coded by this harness.
