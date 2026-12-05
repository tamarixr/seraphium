# Compatibility

Target: Windows x64, Geometry Dash 2.2091 and Geode 6.1.0.

All mod combinations remain untested until a real game run is recorded. The current game adapter observes drawScene and enumerates installed mods. It does not replace graphics state, classify other mods as compatible or ship speculative conflict rules.

The recorder now rejects unsupported versions and stale sessions, preserves original call-through, skips duplicate nested timing and applies settings only at outer frame boundaries. Startup safe mode overrides preferences. Native tests cover the pure clock/RAII behavior and actual C/Rust linking; they do not prove Geode hook ordering.

Render-command tests cover adjacent order, all current batch-key fields, barriers, non-finite geometry, capacity limits, context generations, preflight rejection and partial-submission errors. The menu library captures no game input. Neither library is connected to game rendering.

Initial runtime cases remain vanilla/Geode baseline, Node IDs, Texture Loader, Eclipse Menu or OBS, and BetterEdit. Record exact versions and whether startup, menus, level/editor transitions, texture reload, recording and shutdown pass. Include live settings changes, disable/re-enable and nested draw calls where reproducible. Mega Hack and unknown injected tools remain best-effort.

Disable recording or enable safe mode if the profiler causes problems. Hold Shift while the mod loads, or set SERAPHIUM_SAFE_MODE=1 before launch, to force safe mode until restart. A contained panic or poisoned recorder requires restart to leave quarantine.

The [research compatibility contract](https://github.com/tamarixr/seraphium/blob/docs/research-roadmap/docs/research/compatibility.md) remains authoritative. No new compatibility claim follows from a successful build.
