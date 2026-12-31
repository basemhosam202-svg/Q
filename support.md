# Theme Decorator build and support

## Supported build targets
- Windows 64-bit
- macOS
- iOS
- Android 32-bit
- Android 64-bit

The GitHub Actions workflow builds each target separately and combines the resulting Geode packages.

## Build troubleshooting
1. Confirm `mod.json`, `CMakeLists.txt`, `src/main.cpp`, and `.github/workflows/multi-platform.yml` are at the repository root / expected paths.
2. Open the failed GitHub Actions platform job.
3. Expand the `Build Geode mod` step and inspect the first `CMake Error` or compiler `error:` line. The final `exit code 1` is only a summary.
4. Confirm the Geode SDK version in `mod.json` is available to the build action.

This source package has not been compiled or runtime-tested on all targets. A successful workflow is required before claiming platform compatibility.
