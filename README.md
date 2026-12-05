# Seraphium

A Rust-based rendering and performance mod for Geometry Dash.

**Status:** experimental alpha. The game adapter records local frame timings. The Rust render-command and independent menu libraries are development foundations, not an enabled game renderer or a finished in-game menu. No game FPS gains have been measured.

Windows x64, Geometry Dash 2.2091, Geode 6.1.0.

## Build

Install Geode CLI and SDK 6.1.0, Visual Studio C++ build tools, CMake, Ninja, and rustup. Set GEODE_SDK to the SDK directory. From a developer terminal:

```sh
cargo fmt --all -- --check
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo test --locked --workspace
geode build
```

GitHub Actions runs these checks, native C/Rust integration tests and a Windows package build. Extract the .geode file from a successful artifact into the game's geode/mods directory and restart. This is a development build, not a Geode Index release.

## Profiling and safe mode

Temporary Geode settings provide the master switch, safe mode and frame recorder. Committed changes apply at the next outer frame boundary. Changing these settings clears the timing window; the first interval of the new session is skipped. Reports appear every 300 accepted samples.

Hold Shift while the mod loads, or set SERAPHIUM_SAFE_MODE=1 before launching, to force safe mode for the entire process. Changing a setting cannot override that startup restriction. A contained Rust panic or poisoned recorder quarantines recording until restart.

Reports contain rolling frame intervals, drawScene wall time and the number of samples dropped due to recorder contention. Recording never waits for the recorder mutex. These are CPU-side observations, not GPU timings or isolated rendering costs; VSync, idle time and other mods can affect them. Logging still adds overhead.

## Development progress

- bounded Rust quad storage, adjacent batching, explicit batch boundaries, generation validation and backend preflight
- independent Rust menu state, DPI layout, hit testing, focus navigation and surface commands; no Geode UI dependency
- native ABI, session, reentrancy, safety and ordering regression tests
- faster exact recorder statistics with a reproducible isolated microbenchmark

Text rendering, a GL driver, graphics-state restoration, game input integration and real-game compatibility/baseline captures are still required. Render and UI crates are workspace libraries and are not linked into the game DLL yet. They expose no unfinished game settings.

See [implementation status](docs/implementation-status.md), [architecture](ARCHITECTURE.md), [validation](docs/testing.md), [roadmap](docs/roadmap.md) and [compatibility](COMPATIBILITY.md). The approved [research and backlog](https://github.com/tamarixr/seraphium/tree/docs/research-roadmap/docs/research) remain on the separate research branch pending review.

No telemetry, simulation modifications or Bismuth code. Licensed under MIT OR Apache-2.0.
