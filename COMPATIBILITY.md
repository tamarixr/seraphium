# Compatibility

Target: Windows x64, Geometry Dash 2.2091 and Geode 6.1.0. The custom menu needs desktop OpenGL 3.3+. Unsupported GL entry points or shader/resource initialization failures close the menu and log a reason; the original renderer and Geode settings remain available.

No game/mod combination is declared validated. The recorder observes drawScene; the menu adapter uses Geode hooks for swapBuffers, keyboard, touches, scroll and IME. It composes private UI only, preserves the original swap and does not replace game nodes, textures or simulation. A separate experimental renderer can replace eligible base-sprite/atlas draw submission, as described below.

The backend restores every state item it mutates, including draw-buffer-zero blend/color state, current shader, VAO/buffers, active texture and unit-zero texture/sampler, draw framebuffer, viewport, raster enables, clip distances, polygon mode and unpack settings. Native tests exercise both core and compatibility contexts. Their success does not prove that every overlay or shader mod agrees with this composition boundary.

The menu does not open during active gameplay. A game transition or focus loss closes it. Keyboard/touch ownership retains matching releases after close; keys already held by the game continue through. Scroll and IME events are captured only for the modal menu. All tested abstract ownership paths pass; real Geode input combinations still require validation.

Local native GPU validation: RTX 3060 Ti, NVIDIA 621.24, desktop GL 3.3 core, GL 4.6 compatibility and GL 4.0 core. Pixel readback, settings changes, single-batch submission, tested state restoration and no-context quarantine passed. This is not a game compatibility or FPS result. Other GPUs/drivers remain untested.

Initial runtime scenarios remain vanilla/Geode baseline, Node IDs, Texture Loader, Eclipse Menu or OBS, and BetterEdit. Record exact versions, menus, pause/resume, editor/scene transitions, texture reload, modal keyboard/mouse/text input, safe mode, recording and shutdown. Prioritize overlays, framebuffer/postprocessing mods, remapped F10 and input/capture tools. Mega Hack and unknown injected tools remain best-effort.

Use Geode settings to disable recording or enable safe mode if problems occur. Shift at load or SERAPHIUM_SAFE_MODE=1 forces safe mode until restart. A failed renderer remains closed until restart.

The approved [research compatibility contract](https://github.com/tamarixr/seraphium/blob/docs/research-roadmap/docs/research/compatibility.md) still governs release qualification. The ASCII text fast path falls back if a registered Geode hook is found at the exact converter address during initial, first-frame or settings checks. The conflict stays latched until restart. This is an ownership check, not an assumed conflict based on a mod name. Hooks installed after those checks or outside Geode cannot be detected reliably. Unicode/invalid text uses the original chain without an extra output allocation. Native parity testing against the installed Cocos DLL passed; this does not establish complete game/mod compatibility.

Geometry streaming is opt-in. It intercepts only atlas-scoped, validated large buffer updates, rejects pre-existing upload-slot wrappers and registered upload hooks, and fixes a single context/thread owner. It does not change atlas draw callback order. Late hooks, arbitrary memory patches, GPU capture tools and cross-driver behavior remain unqualified. Map/unmap/context failures quarantine until restart; safe/master controls restore forwarding. Native byte/pixel parity does not qualify whole-game compatibility. See [details](docs/geometry-streaming.md).

The installed Cocos atlas factory/update/indexed-draw path passes exact buffer/pixel/draw-count tests through the shared production adapter, including resize and forced loss recovery. This is standalone library integration evidence; the Geometry Dash executable, Geode hook ordering, arbitrary mods and full scenes remain unqualified. See [test scope](docs/installed-cocos-atlas.md).

Complete-medium storage invalidation is limited to exact whole-allocation overwrites. Source, size, offset, storage, mapping and ownership checks precede it; storage mismatches and partial medium updates forward. CPU tests verify the distinct map flags and recovery paths, and GPU tests verify static/dynamic usage hints, size, bindings, pixels and complete buffer bytes. Normal mapped-upload metadata may reflect the write operation; arbitrary raw GL observers remain unqualified.

## Experimental sprite draw replacement / remaps

The saved F10 renderer switch is off by default and deactivates for overlapping registered sprite/atlas/Cocos-state/GL hooks or foreign GLEW slot ownership. The original body remains active on unsupported/rejected paths. Optimized atlas/base-sprite calls are submitted once by Rust; original draw replay is prohibited. Resource-lifetime invalidation covers public init/resize and observed GLEW buffer deletion. A default GL compatibility context is required. Native scene/transform/shader/texture behavior remains game-owned; this is not validation of shader-trigger scenes or all custom mod draws. See [coverage and limitations](docs/rust-sprite-submission.md).

The independent trigger-remap switch preserves the original schedule and remap operation. Only four inspected object types qualify, and registered applyRemap conflicts disable it. See [specific contract](docs/trigger-remaps.md). Full-level deterministic comparisons and C001-C005 combinations remain untested; no new compatibility combination is marked passed.
