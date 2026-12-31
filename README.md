# Theme Decorator — all-platform Geode build

This package contains the Theme Decorator source with portability/build-configuration cleanups and a GitHub Actions workflow based on Geode's official multi-platform example. It builds each target separately and combines the resulting platform packages into one multi-platform `.geode` file.

## Included build targets

- Windows x64 (`Win64`)
- macOS (`MacOS`)
- iOS (`iOS`)
- Android 32-bit (`Android32`)
- Android 64-bit (`Android64`)

The source metadata currently declares Geometry Dash 2.2091 for Windows, Android, macOS, and iOS, and Geode SDK v6.2.1. The workflow uses `sdk: given` so it builds against the SDK version specified in `mod.json`.

## Build it

1. Upload/extract this project into a GitHub repository.
2. Open the repository's **Actions** tab.
3. Run **Build Geode mod for all supported platforms** (or push a commit).
4. When all five platform builds succeed, download the `theme-decorator-all-platforms` artifact from the completed workflow run.

The workflow uploads a combined `.geode` package only if the platform builds and combine step succeed. This ZIP is source code, not a compiled `.geode` file. I have not run the GitHub Actions build from this environment, so compilation and in-game compatibility are not yet verified.

## Compatibility note

A successful compile for a target does not by itself guarantee runtime compatibility on every device or every Geode/game release. Test the resulting package on each platform before publishing it. If the C++ source uses platform-specific APIs or a target's SDK/toolchain rejects code, that target may need a code change.

## Changes in this repair

- Uses the current official Geode matrix workflow pattern and current GitHub Actions major versions.
- Builds Windows, macOS, iOS, Android 32-bit, and Android 64-bit separately, then combines the results.
- Uses explicit C++ standard-library includes and C++20 rather than relying on transitive includes or C++23.
- Uses the `developers` metadata field.

## Important

A successful universal package build is not proof that every target runs correctly in-game. Install and test the generated `.geode` on each intended Geometry Dash/Geode platform version. If a platform job fails, its compiler output is needed to identify and fix any remaining API/source issue.
