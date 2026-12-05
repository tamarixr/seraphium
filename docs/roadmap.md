# Roadmap

0. Establish a Windows Geode package, Rust FFI, version checks, safety controls and local frame measurements.
1. Capture the current frame pipeline, build reproducible vanilla and Geode baselines, inspect Bismuth without reusing its code, and inventory current mods. Confirm hook ordering on the actual game.
2. Build the independent Rust UI and diagnostics, feature registry, compatibility rules and configuration system.
3. Implement measured low-risk rendering-only CPU optimizations; preserve simulation and all observable game state.
4. Implement order-preserving batching, buffer management and resource generation tracking.
5. Build the Rust render engine using the existing GL context, then evaluate other backends.
6. Extend UI, text, textures and optional passes; keep default fidelity.
7. Parallelize private preparation, preserving context ownership and latency.
8. Investigate memory, loading, audio, saves and network without changing formats or timing.
9. Add display controls and accessibility features under fairness review.
10. Add level analysis, hitch attribution, exports and comparisons.
11. Implement recovery, quarantine, backup tools and fault tests.
12. Validate mod combinations, document contracts and build a conflict doctor.
13. Validate NVIDIA, AMD and Intel systems with regression gates.
14. Stabilize a public API, dynamic linkage and plugins.
15. Maintain supported GD versions and release packages. Later investigate a custom installer, macOS and Android.

First public release: a small validated performance mod. No FPS bypass, frame generation, gameplay changes, automatic telemetry or Bismuth code. DLSS/FSR and alternative graphics backends are conditional on measured benefits. No benchmark website at launch.

Current progress and open gates are tracked in [implementation status](implementation-status.md). The full approved research, requirements and prioritized backlog are on [docs/research-roadmap](https://github.com/tamarixr/seraphium/tree/docs/research-roadmap/docs/research), pending the separate documentation PR. The command/menu foundations do not complete the game renderer phases or the baseline gate.
