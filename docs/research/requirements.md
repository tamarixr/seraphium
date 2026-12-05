# Requirements and approved decisions

Seraphium is a Rust-based Geometry Dash performance, rendering, diagnostics and quality-of-life mod. Its objective is to reduce real rendering and loading cost while preserving gameplay and other mods' observable behavior. It is not a general-purpose cheat menu. Bismuth is a reference in purpose, not a code source.

## Owner decisions (2026-12-05)

| Question | Approved direction |
| --- | --- |
| Loader | Require Geode initially. |
| Rust linkage | Start static, eventually dynamically link. |
| Graphics API | Begin with the existing OpenGL context; eventually replace OpenGL once justified and safe. |
| Engine | Build a dedicated Rust rendering engine. |
| Vulkan | Only if measured performance improves. |
| Source | Open source. |
| License | MIT OR Apache-2.0. |
| Bismuth | Study public architecture and behavior; never reuse its code. |
| GD versions | Current stable only; no older-version support plan. |
| Platforms | Windows first, Android and macOS eventually. |
| Mega Hack | Best-effort compatibility with verified builds. |
| Menu | Custom Seraphium mod menu, independent of Geode UI. Geode still owns game integration. |
| FPS bypass | No; other mods already provide it. Preserve game timing. |
| Invisible objects | Cull presentation work only; do not skip gameplay updates. |
| Experimental renderer | Off by default until validated. |
| Frame generation | No. |
| DLSS / FSR | Evaluate only if they help; no commitment to integration. |
| Custom shaders | Optional. |
| Installer | Use Geode for now; eventually provide a custom installer. |
| Crash reports | Local only. |
| Benchmark website at launch | No. |
| Logo | Keep the supplied clean monochrome S icon, no 144 in the primary icon. |
| Release | Ship a small validated performance mod before the full engine. |

## Non-negotiables

- Never change simulation, physics, collision, input processing, level determinism or gameplay results. No bundled FPS bypass, speedhacks, noclip, hitbox visualization, autoplay or hazard highlighting. Do not introduce gameplay-affecting features under the guise of optimization.
- Default visual fidelity is vanilla. Lossy or stylistic presentation is opt-in and labeled. Anything affecting hazard readability needs fairness review and is disabled by default.
- Audio optimization must preserve song/gameplay synchronization exactly. Do not add a separate clock.
- Respect the existing game's server rules, request count and rate limits. Cache freshness is visible; stale data must not masquerade as current.
- Changes to save and level handling must be lossless, vanilla-readable and backed up before first write. Restore requires validation and explicit user approval.
- Master kill switch, startup safe mode, version gates and fallback to vanilla. Unsupported versions must not enable optimizations. Mid-frame recovery is not guaranteed after irreversible submission or corruption.
- No telemetry, automatic reports or unauthorized network access. Local exports must redact usernames, absolute paths and account identifiers. Full process dumps cannot be guaranteed redacted. Update checks are explicit and opt-in or delegated to Geode.
- Measure before and after each optimization, reject gains within normal variance, publish raw data and negative results.
- Release compatibility regressions are blockers. Keep original game nodes and resource contracts observable; preserve hook chain and callback ordering, graphics state, presentation path, game thread ownership, texture lookup and save format.
- Safe, optional, experimental and excluded feature classifications are explicit. Do not ship nonfunctional toggles.
- The initial target is Windows 10/11 x64, GD 2.2091 / Geode 6.1.0 at the research date. Verify the supported current stable version at implementation time.
- Reference machine: RTX 3060 Ti, i7-10700K, 32 GB RAM, 1080p. Also test Intel integrated graphics, four-core CPU, 8 GB RAM and low VRAM, then AMD, NVIDIA and Intel drivers.

## Provisional goals, not results

| Metric | Research hypothesis |
| --- | --- |
| CPU-bound average FPS | +20–50% |
| GPU-bound average FPS | +5–20% |
| 1% lows | +20–40% |
| 0.1% lows | +15–35% |
| p99 frametime | -20–35% |
| Draw calls in eligible scenes | -30–60% |
| Redundant state changes | -50% |
| Peak VRAM / RAM | -10–25% / -10–20% |
| Large level load | -15–40% |
| Save duration | -10–30% |
| Disabled-mode overhead | Under 1%, subject to measurement uncertainty |
| Determinism, data loss, critical compatibility regressions | Zero observed/known unresolved |

These planning ranges must be replaced with baseline-derived targets in Phase 1. They are not promises, measurements or advertising figures. A change that improves mean FPS but worsens frame pacing, fidelity or compatibility is not accepted by default.

## Engineering style

Plain prose, concrete evidence, no invented offsets or benchmarks, no marketing claims. Say what is unknown. Documentation belongs in the same PR as behavior. Comments explain invariants and surprising constraints, not obvious code. One coherent commit per completed PR update; run inexpensive checks before expensive builds. Handwritten changelogs in plain language. Example: "fixed cached textures not updating after switching texture packs". Never list a planned feature as shipped.

## Differentiators to validate

Rust engine, safe mode/fallback, built-in profiler and creator analyzer, custom UI and texture pipeline, public compatibility matrix, versioned API, public raw benchmarks, quality-of-life breadth, documentation and visual identity. These are intended strengths, not claims that Bismuth or another mod lacks them.
