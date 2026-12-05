# Seraphium

A Rust-based rendering and performance mod for Geometry Dash.

**Status:** alpha development. This build records frame timing; it does not yet optimize rendering or claim FPS improvements.

Windows x64, Geometry Dash 2.2091, Geode 6.1.0.

## Build

Install the Geode CLI and SDK 6.1.0, Visual Studio C++ build tools, CMake, Ninja, and rustup. Set GEODE_SDK to the SDK directory. From a developer terminal:

```sh
cargo test --locked --workspace
geode build
```

GitHub Actions also builds a Windows package. Download the artifact from a successful run, extract the .geode file and place it in the game's geode/mods directory. Restart the game. This is a development build, not a Geode Index release.

## Profiling

The temporary Geode settings expose the master switch, safe mode and frame recorder. Turn on frame recording and restart GD. Seraphium logs rolling interval and drawScene wall-time statistics every 300 samples. These are CPU-side timing observations, not GPU timings or isolated CPU render costs. Frame intervals can include VSync, idle time and other mods.

Disable the recorder or enable safe mode and restart to stop collection. Set SERAPHIUM_SAFE_MODE=1 in the process environment to bypass recording regardless of settings.

No network requests, telemetry, simulation modifications or Bismuth code. No mod combinations have been runtime validated yet.

See [architecture](ARCHITECTURE.md), [roadmap](docs/roadmap.md) and [compatibility](COMPATIBILITY.md).

Licensed under MIT OR Apache-2.0.
