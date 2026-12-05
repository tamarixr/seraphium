# Seraphium

A Rust-based rendering and performance mod for Geometry Dash.

**Status:** experimental alpha. Includes a custom Rust OpenGL renderer, an independent settings menu and a measured Rust fast path for Cocos ASCII text conversion. The Rust backend draws its own interface, optionally streams game sprite-atlas uploads and can replace eligible atlas/base-sprite draw submission. Replacing the complete level draw pipeline remains a later, measured migration. No game FPS gains are claimed.

Windows x64, Geometry Dash 2.2091, Geode 6.1.0. The custom menu requires desktop OpenGL 3.3 or newer.

## Menu

Press **F10** from a game menu, the editor, or a paused level. F10 and Escape close it. Use the mouse, Tab / Shift+Tab or arrows to navigate, and Enter / Space to change a setting. The menu does not open during active gameplay or while a mouse button is held.

The independent Rust UI has rounded panels, antialiased system-font text, working master/safe-mode/recording/ASCII-text/geometry/renderer/trigger controls and measured frame readings. Unavailable readings are labeled. Preferences use Geode's existing persistence adapter; the menu itself uses no Geode UI widgets.

![Custom menu rendered by the native OpenGL test](docs/screenshots/menu.png)

Native renderer capture; frame recording is off in this example. This is not a game compatibility screenshot.

Safe mode closes the custom menu and disables optimizations and recording. Turn safe mode off through Geode's settings to open the menu again. A disabled master switch leaves the settings menu accessible for re-enabling Seraphium. A renderer failure closes the menu until restart and logs its reason; Geode settings remain available.

## Geometry streaming

Enable **geometry streaming** in F10 to route large game atlas vertex uploads through Rust's mapped-range backend. Complete medium buffers also have a dedicated upload path; smaller or partial medium uploads retain Cocos's original path. The current native GPU benchmark reduces synthetic upload-plus-draw time by 25-49% on RTX 3060 Ti, with matching pixels and preserved surrounding buffer data. The installed-Cocos indexed-quad test also shows 40-49% lower isolated draw/update cost, with matching pixels and VBO bytes. These are not game FPS results.

The [complete medium-buffer path](docs/complete-atlas-uploads.md) targets fully allocated batches of roughly 2000-2730 sprites and uses its own validated whole-storage hint. Larger uploads keep the previous range method. These paths share the geometry-streaming setting.

The feature is off by default pending full in-game and mod qualification. The existing game's shaders, textures, indices and draw order stay intact. See [implementation, benchmark and limits](docs/geometry-streaming.md).

## Text performance

The enabled-by-default ASCII text optimization avoids Cocos's temporary string copy and general UTF-8 conversion for text up to 4,096 bytes. Rust widens ASCII with SSE2; native code allocates the result with the same shared Windows runtime heap that Cocos frees. Unicode, malformed UTF-8, longer strings and allocation failures use the original converter.

Toggle **faster ASCII text** in F10 or Geode settings. Master-off and safe mode disable it at the next frame boundary. Other mods hooking the same converter disable this fast path when detected at configuration/first-frame checks. Label methods, glyph layout and rendering remain original. See the [benchmark and limitations](docs/benchmarks/ascii-text.md).

## Build and installation

Install Geode CLI and SDK 6.1.0, Visual Studio C++ build tools, CMake, Ninja, and rustup. Set GEODE_SDK to the SDK directory:

```sh
cargo fmt --all -- --check
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo test --locked --workspace
geode build
```

GitHub Actions also builds a Windows package. Extract the .geode file from a successful Seraphium-Windows artifact into the game's geode/mods directory and restart. This is a development build, not a Geode Index release.

## Recording and safe launch

Committed settings changes apply at the next outer frame boundary and reset the timing session. Reports appear every 300 accepted samples. Hold Shift while the mod loads, or set SERAPHIUM_SAFE_MODE=1 before launch, to force safe mode for the process. Settings cannot override that startup restriction. Contained recorder panics and poisoned recorder state require restart.

Frame readings are CPU-side intervals and drawScene wall time, not GPU timings or isolated rendering costs. VSync, idle time, other mods and the menu itself can affect them. Recording never waits for the recorder mutex; dropped samples are counted. The menu refreshes its metric strings at most four times per second.

## Renderer

Own GLSL shaders, a font atlas, private VAO/VBO/index buffers, adjacent batching and a bounded command queue. It composes into the existing window backbuffer before swap and restores the GL state it touches. No separate graphics API, game texture replacement, presentation replacement or simulation changes.

The native tests render actual pixels on supported GPUs and check state restoration. Game/mod combinations and end-to-end hook ordering still need runtime validation. See [renderer/menu contract](docs/renderer-menu.md), [implementation status](docs/implementation-status.md), [architecture](ARCHITECTURE.md), [testing](docs/testing.md) and [compatibility](COMPATIBILITY.md).

The approved [research and backlog](https://github.com/tamarixr/seraphium/tree/docs/research-roadmap/docs/research) remain on the separate research branch pending review. No telemetry or Bismuth code. Licensed under MIT OR Apache-2.0.

## Rust game sprite submission and trigger remaps

New, separate experimental F10 switches replace eligible atlas/single-sprite submission and prune empty intermediate remap tables. Both are off by default. This moves actual game draws into Rust while keeping native scene/transform preparation and game shader/texture ownership. See [scope, lifecycle, evidence and remaining gates](docs/rust-sprite-submission.md) and [trigger semantics](docs/trigger-remaps.md). The replacement is not a completed full scene-renderer rewrite and does not establish a 50% whole-game FPS increase.
