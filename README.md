# Level Transitions (Geode mod)

A Windows x64 Geode mod for Geometry Dash 2.2091 / Geode SDK 6.1.0.

## Features
- Seven entry effects: Fade, Zoom, Slide, Spin, Glitch, Flash and Pixelate.
- Random mode chooses an effect on each level entry.
- Bundled whoosh sound with an on/off toggle and volume setting.
- Saved style, duration and audio settings through Geode's mod settings page.
- Visual-only overlays: the mod does not intentionally pause the level or alter player physics.

## Build with GitHub Actions
Every push to `main`, and every manual workflow dispatch, runs a Windows x64 build. Open the repository's **Actions** tab, select **Build Level Transitions**, then download the `Level-Transitions-Windows-x64` artifact from a successful run. The artifact ZIP contains the installable `.geode` package.

## Install
1. Download and extract the GitHub Actions artifact ZIP.
2. In Geometry Dash, open Geode's mod manager.
3. Choose **Install from File** and select the `chatgpt.level-transitions.geode` file.
4. Open the mod's settings to choose a style, duration and whoosh volume.

## Local build
Install the matching Geode SDK/CLI and Windows C++ build tools, then run `geode build` from the project directory.

The first Actions build is also the compile check for this project. A successful CI build confirms packaging; in-game behavior still needs to be tested in Geometry Dash.
