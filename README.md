# live2d-cubism-opengl

Python bindings for the Live2D Cubism Native SDK OpenGL backend.

This subproject provides:

- a native `Runtime` wrapper for Cubism Framework startup and shutdown
- a native `Model` wrapper for model loading, parameter access, motions, expressions, physics, pose, callbacks, and renderer control
- Python-side `model3.json` parsing and stable metadata access through `Model3Definition`, `ResolvedModelAssets`, and `ModelBlueprint`
- windowed demo scripts for feature inspection, texture preview, and realtime rendering

## Scope

Current implementation targets the Cubism OpenGL backend on Windows and Linux.

The wrapper assumes:

- the host application owns the current OpenGL context
- Cubism Core redistribution rules still apply
- the native extension is built locally before realtime rendering is used

## Project Layout

- `src/live2d_cubism/`: Python package source
- `src/native/`: pybind11 native bridge
- `demo/feature_demo.py`: feature matrix / smoke demo
- `demo/model_viewer.py`: realtime interactive viewer
- `demo/texture_preview.py`: texture-only fallback viewer
- `demo/resources/椿/`: bundled demo model resource used by local demos
- `scripts/prepare_windows.ps1`: prepares Windows build prerequisites
- `scripts/build_native_windows.ps1`: builds and installs the native extension in a VS developer environment
- `scripts/manage_patch.ps1`: applies / checks / reverts SDK patch files
- `patches/0001-win-opengl-compat.patch`: compatibility patch required for the current Windows realtime renderer path

## Dependencies

### Build dependencies

The native extension is built with:

- Python 3.10+
- `pybind11>=2.13`
- `scikit-build-core>=0.10`
- CMake 3.16+
- MSVC Build Tools on Windows

### Demo/runtime Python dependencies

For the windowed demos, install the optional demo dependencies:

```powershell
python -m pip install -e .[demo]
```

That installs:

- `glfw`
- `PyOpenGL`
- `Pillow`

## Windows Installation

From `bindings/python`:

```powershell
pwsh -NoProfile -File scripts/prepare_windows.ps1
pwsh -NoProfile -File scripts/build_native_windows.ps1
```

Or perform the build manually:

```powershell
python -m pip install pybind11 scikit-build-core cmake
python -m pip install -e .[demo]
```

## SDK Compatibility Patch

The current Windows realtime renderer path relies on a small compatibility patch for `Framework/src/Rendering/OpenGL/CubismRenderer_OpenGLES2.cpp`.

Apply it from the repository root:

```powershell
pwsh -NoProfile -File bindings/python/scripts/manage_patch.ps1 -Patch 0001-win-opengl-compat.patch -Action apply
```

Check whether it applies cleanly:

```powershell
pwsh -NoProfile -File bindings/python/scripts/manage_patch.ps1 -Patch 0001-win-opengl-compat.patch -Action check
```

Revert it:

```powershell
pwsh -NoProfile -File bindings/python/scripts/manage_patch.ps1 -Patch 0001-win-opengl-compat.patch -Action revert
```

After applying the patch, rebuild the Python package:

```powershell
Set-Location bindings/python
python -m pip install -e .[demo]
```

## Running the Demo

All commands below assume the repository root is `D:/Software/project/CubismSdkForNative-5-r.5`.

### 1. Feature matrix / smoke demo

```powershell
Set-Location bindings/python
python demo/feature_demo.py
```

Run against a specific model:

```powershell
python demo/feature_demo.py demo/resources/椿/椿.model3.json --run-full-demo
```

### 2. Interactive realtime viewer

```powershell
Set-Location bindings/python
python demo/model_viewer.py
```

Explicit model path:

```powershell
python demo/model_viewer.py demo/resources/椿/椿.model3.json --width 800 --height 900
```

Controls:

- mouse move: look-at / drag interaction
- left click: tap motion if available, otherwise fallback interaction
- right click: cycle expressions
- mouse wheel: zoom

### 3. Texture preview fallback

```powershell
Set-Location bindings/python
python demo/texture_preview.py demo/resources/椿/椿.model3.json
```

## Testing

Run unit tests from `bindings/python`:

```powershell
python -m unittest discover tests
```

Tests cover:

- model3 parsing
- asset resolution
- expression / motion metadata
- native runtime subprocess probes
- bundled demo resource manifest parsing

## Current Known Constraints

- The native extension must be rebuilt after SDK source changes or patch application.
- Windows realtime rendering is currently the best-tested path.
- Linux support is scaffolded in CMake, but the demo workflow is primarily validated on Windows.
- Cubism Core licensing still governs redistribution of binaries and model assets.

## Review Summary

During project review, the main user-facing gaps were documentation and packaging, not parser correctness:

- demo dependencies were previously implicit and are now declared in `pyproject.toml`
- the demo model is now bundled under `demo/resources/椿`
- demo scripts now prefer the bundled demo model when present
- README now documents installation, patching, rebuild, testing, and demo execution
