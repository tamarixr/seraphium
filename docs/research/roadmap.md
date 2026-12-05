# Development roadmap

Phases describe dependencies, not strict release boundaries. Compatibility, hardware validation, diagnostics and release engineering start early. Estimates are engineering hours, not delivery commitments. S <=15 h; M 16–40; L 41–100; XL >100. Workload measurements and approved requirements supersede provisional estimates.

## Phase 0 — Architecture and integration (M, 15–25 h)

Objective: a clean Windows Geode package calling a Rust core through a C ABI. Compare the three integration approaches in [architecture](architecture.md); choose Geode + Rust, static initially and dynamic eventually. Pin toolchains and SDK; justify every C++ adapter; define FFI, ownership, MSRV, logging, config, unsafe policy and failure semantics. Check license and name availability. Study Bismuth without code reuse. Record ADRs 0001–0008, README and initial build guide.
Owner: core/integration maintainer. Gate: clean build, Rust initialization and shutdown in GD, package reproducible from clean checkout. Risk: ABI mismatch and unknown hook lifecycle. Test boundary and do not claim runtime validation from compilation.

## Phase 1 — Research and baseline (L, 50–80 h)

Objective: confirm the actual game frame, non-rendering paths, bottlenecks and mod behavior. Use [frame research](frame-research.md) and [compatibility inventory](compatibility.md). Inspect CCNode, CCSprite, batch nodes, atlas, particles, bitmap fonts, PlayLayer/GJBaseGameLayer, blend/glow/shader/camera/trigger effects, UI and resource resolution. Map level decompression/parsing/object construction, save, audio, browser/network and verified leaks. Identify stable versus fragile hooks. Trace CPU/GPU work using Tracy, RenderDoc and Nsight; record captures, exact versions and confidence levels. Run fixed light/medium/extreme and effect-heavy levels, editor and browser, cold/warm loads, saves and long sessions. Compare vanilla, Geode and Seraphium; set targets only after measuring. Inspect roughly thirty current mods and record hooks, scene/state/resource effects, timing, audio/save/network and source confidence. Record unknowns for closed-source tools.
Deliver: ranked bottleneck report, frame-pipeline and non-rendering research, hook and mod inventory, benchmark methodology, raw baseline data. Owner: rendering engineer with compatibility review. Gate: reproducible baseline, verified GL owner and candidate bottlenecks ranked by measured cost. Risk: optimizing an assumed bottleneck. Require trace evidence.

## Phase 2 — Foundations (L, 45–70 h)

Objective: implement safe runtime and diagnostics. Cargo workspace with real boundaries; Cargo + CMake packaging, Windows CI, fmt, Clippy, tests, pinned builds and dependency licensing. Add version-gated hooks, panic containment, feature registry, capability detection, safe-launch startup modifier and config flag, master switch, per-feature vanilla fallback, crash marker and local redacted logs. Query Geode mods and best-effort loaded modules; create declarative compatibility decisions. Versioned TOML, hot reload only at safe boundaries, per-level profiles and migration. Develop independent Rust UI foundation early; temporary native settings are a bridge, not the final product. Basic overlay: frame graph, CPU/GPU stages where measured, draw calls, batches, memory, feature status. Export icon assets.
Deliver: README, ARCHITECTURE, build guide, SECURITY, compatibility contract/ADR, schema reference, package. Owner: core/integration maintainer. Gate: clean build, original call-through, safe launch including corrupt config, correct disable/re-enable, migration and local diagnostics. Risk: disabling leaves stale state; test scene transitions.

## Phase 3 — Low-risk CPU improvements (L, 50–90 h)

Objective: measurable gains without renderer rewrite.

| Candidate | Method and safeguards |
| --- | --- |
| Visibility | Cache conservative render-space bounds; account for transform/glow/shader bounds |
| Culling | Reject provably invisible draw submissions only; no gameplay or particle simulation skipping |
| Transforms | Version local/parent transform cache; invalidate when parent/property changes |
| Quad generation | Cache unchanged vertex data including UVs, colors, opacity, texture revisions |
| Allocations | Reuse frame arenas and scratch buffers; no surviving pointers into reset arenas |
| Texture binds | Deduplicate inside owned draw scope only; invalidate at external boundaries |
| State | Remove provably redundant GL requests; respect external state changes |
| Data layout | Contiguous private snapshots; preserve game objects and their visible state |
| String/virtual-call overhead | Reduce measured hot-loop work, cache internal labels with invalidation |
| Particle/animation prep | Avoid invisible or unchanged presentation preparation; preserve RNG/timing/simulation |
| Profiling | Fixed ring buffer, sampling, no per-frame allocation or blocking I/O |

An offscreen object can still affect triggers and collisions; it must update normally. Other mods may write fields directly, bypassing setter hooks. Validate values or disable caching if invalidation cannot be guaranteed. Keys include object identity, scene generation and resource/property revisions.
Deliver: caching ADR, tests, per-feature compatibility notes, before/after benchmarks and changelog. Owner: rendering engineer. Gate: at least one statistically supported real improvement; no default visual or simulation divergence or critical mod regression. Risk: stale state; prefer correctness over cache-hit rate. First public release can ship here with essential later-phase testing.

## Phase 4 — Batching and draw reduction (L, 70–100 h)

Objective: reduce submission overhead while preserving composition. Adjacent compatible commands only initially, with complete BatchKey and barriers. Cross-layer batches must preserve z-order, blend, stencil, callback, shader, uniform, target, clip and readback semantics. Do not globally sort transparent draws. Use streamed vertex buffers, reusable indices, buffer pools and thresholds. Evaluate persistent mapping with fences, orphaning fallback, instancing equivalent geometry, atlas/bind minimization without altering public texture identity. Benchmark already-batched scenes to avoid regressions.
Deliver: batching ADR, ordered command spec, state and ordering tests, GPU resource lifetime tests, benchmark reports. Owner: rendering engineer. Gate: measured draw/state reduction on eligible workloads, no unacceptable regression elsewhere, passing visual comparison. Risk: invalid compositing; barriers around unsupported paths.

## Phase 5 — Custom Rust renderer (XL, 180–300 h)

Objective: replace verified render workloads through a graphics-independent command queue and private vertex formats while retaining vanilla fallback. Evaluate current GL, modern GL, wgpu, D3D11/12 and Vulkan with performance and interop evidence. Initial custom backend uses existing GL context. Eventually replace OpenGL only when alternative delivers measured performance and full compatibility/fidelity; Vulkan conditional. GPU-driven approaches only where justified.

Coverage order: standard and batched quads; alpha/additive glow; inherited opacity/color; camera zoom, mirror, flip, rotation; scissor/stencil; particles and bitmap fonts; shaders, post effects, render textures/readbacks; editor overlays; third-party callbacks. Unknown paths use vanilla. Keep game nodes and resources observable. Snapshot private state on owning thread. Explicit state restoration and barriers. Validate replacement eligibility and resources before suppressing any submission; never draw half a scene then blindly replay it. After irreversible failure, disable at next safe boundary; process corruption may require restart.

Deliver: backend evaluation, ADR, render command and state contracts, visual fixtures, experimental build. Owner: rendering with integration review. Gate: pixel-diff and latency/determinism checks, original callback order, safe fallbacks and gains on supported paths. Risk: coverage lag; grow incrementally, default off until validated.

## Phase 6 — UI, text, textures and effects (XL, 140–220 h)

Objective: own Seraphium's independent UI rendering and safe optional visual/asset pipeline. Do not replace the game UI tree.

UI: retained custom Rust interface recommended; evaluate immediate mode for diagnostics. Menu navigation, layouts, scaling, scroll, clipping, focus, keyboard/controller, DPI, 1080p/1440p/4K/ultrawide, virtualization, animations, themes, overlays and reusable components. Native game menus, browser, editor chrome and popups are optional later adapters; avoid conflicting positioning or input capture. Preserve other overlays.

Text: baseline game bitmap font look; evaluate SDF/MSDF, glyph atlases, cached layouts, Unicode shaping and fallback. Candidate libraries cosmic-text/rustybuzz/fontdue/swash; select through measured prototype. Begin in custom UI, opt-in game font changes respecting packs.

Textures: existing game/loader resolution priority -> private byte snapshot + revision -> bounded asynchronous decode -> context-owner upload queue -> resource registry -> safe publication. Track generations and memory budgets, duplicate content, decoded cache, eviction, optional atlas grouping hints. Support resolution variants, runtime reload, pack priority, naming, reload and malformed asset errors. Optional mipmaps, filtering, GPU compression, downscaling, repacking; default fidelity unchanged. Never overwrite pack assets or retain the only copy another mod expects to reload.

Effects: declared pass inputs/outputs, stage/order, capabilities and conflict checks. Built-in UI composition available; overlay off by default; UI comfort tint/color-vision options off; render scaling/sharpening/custom shaders experimental off. Shader compile cache and fail-safe; malformed or resource-heavy shaders can still break drivers, so bounded work and explicit activation. Validate all assets/profile/shader inputs, size limits, no arbitrary file access or execution, fuzz parsers. Per-layer quality controls reviewed for fairness. No frame generation; DLSS/FSR research only if GPU bottlenecks justify.
Deliver: UI/text and asset ADRs, customization guides, pass reference, parser tests. Owner: rendering/UI. Gate: visual checks at target resolutions, pack fidelity/reload, measured cost/memory no unacceptable regression, every pass fallback, fuzz coverage. Risk: conflicting resource ownership; use revisions and original resolution path.

## Phase 7 — Multithreading and pipelining (L/XL, 70–110 h)

Objective: move expensive independent preparation off game thread. Bounded Rayon pool first; tune worker count and leave CPU/audio/driver headroom. Eligible: private bounds, transforms/vertex generation, batch keys, sorting, texture decoding, pure parsing, cache/report processing. Live game nodes and callbacks stay on owner thread, GL only on context owner. Do not parallelize gameplay or particle simulation. Use SoA/arenas where measured beneficial. Same-frame parallel preparation first, cross-frame only immutable cache/resource work unless equivalent latency and visuals proven. Cancellation and single-thread fallback.
Deliver: thread ADR, queue contracts, Loom models, stress tests, performance comparisons. Owner: core/rendering. Gate: measured stage gain, no worker game pointer access, stale frame, simulation divergence or added default input-to-display latency beyond uncertainty. Risk: races and worker saturation; bounded queues and fallback.

## Phase 8 — Memory, loading, audio, saves, network (XL, 160–240 h)

Memory/startup: bounded arenas/pools, private texture budget, LRU or cost-aware eviction, lazy allocation, safe shader warm-up, persistent versioned content-addressed caches. Investigate long-session leaks with reproduction before patching. Do not evict game resources from Seraphium observations alone. Measure RAM/VRAM, load times and allocation peaks.

Level loading: decompress -> tokenize -> parse properties -> validate -> private representation -> original object creation -> resources -> publish. Benchmark faster equivalent decompression/parsing, reduce temporary allocations, parsed-level cache keyed by content hash + GD version + parser schema + relevant settings, with bypass. Level ID insufficient after revisions. Preserve object creation order/callbacks. Report load progress.

Audio: investigate decoding, song load/seek hitch, device changes, latency. Never adjust simulation or create separate clock. Measure song vs gameplay position and output for restart, practice, pause/resume, seek and device replacement; preserve sync exactly.

Saves: backup verified original before first write, serialize temporary file, validate/flush, supported Windows file replacement, preserve original on failure, explicit validated restore. Atomic replacement alone does not guarantee power-loss durability. Test disk full, permissions, locks, kill-during-write, malformed saves and power-loss simulations. Vanilla and save mods must read results. Defer to existing backup mods when coordination unsafe.

Network/menu: move eligible processing of existing requests to workers, async thumbnail decode, deduplicate equivalent in-progress resource work, bounded cache with explicit freshness and cancellation. No additional automated requests or competing network client. Do not claim stale cache current. No independent network unless explicit permitted update check; prefer Geode updates.

Deliver: memory/cache reference and ADRs, loading reports, audio-sync ADR, save/network ADRs, restore guide and fault tests. Owner: core/I/O. Gate: measured loading/memory/menu improvements; unchanged sync; lossless vanilla-readable saves; zero observed data-loss cases in fault suite. Risk: corruption for minor gains; defer/opt-in until extensive testing.

## Phase 9 — Quality of life (L/XL, 90–140 h)

Objective: useful display, accessibility and creator tools; no general mod menu.

| Safe | Optional | Experimental |
| --- | --- | --- |
| Frame pacing diagnostics | Existing supported frame-limit and VSync controls | Frame pacing correction |
| Alt-tab fixes for proven bugs | VRR profile, borderless, monitor selection | Resolution scaling |
| Hardware recommendations | Menu/idle background throttle, low-power, monitor/battery profiles | Restart shortcuts |
| Loading progress, settings search/favorites | Navigation and custom Seraphium keybinds | Level shake/flash/particles/background changes |
| Profile export/import, reset, history | Per-level profiles | Any change affecting visual readability |
| Screenshot organization, performance warnings | High-res/frame-accurate screenshot, OBS-friendly controls | |
| UI contrast, text scale, reduced UI motion, keyboard navigation | | |

No FPS bypass. Frame limit and pacing only if original simulation semantics preserved. Defer to other mods owning same settings. Photosensitivity and motion-sensitivity options need fairness review, stay off by default where they affect levels. Creator tools: editor viewport and large-level handling, render/resource statistics, complexity warnings, measured hints and comparison of level revisions. Reuse shared renderer.
Deliver: feature classifications, display report, accessibility/settings guides. Owner: UI with compatibility/fairness review. Gate: every visible feature works, documented reset and conflict behavior; no unimplemented controls. Risk: duplicated features; disable/defer.

## Phase 10 — Diagnostics and tooling (XL, 110–170 h)

Objective: explain actual performance problems. See [frame research](frame-research.md). Expand lightweight overlay, separate detailed profiler; record bounded runs and compare p50/p95/p99/p99.9, variance, histograms and meaningful differences. Level analyzer attributes measured CPU/GPU stages, draw batches, object/group counts, triggers, glow, particles, shader passes and estimated costs separately. Do not claim per-object GPU timing from mixed batches; controlled editor-only experiments for estimates. Report limitations. Hitch timeline attributes shader compile, upload, file, allocation, audio, network, waits or verified hook only with evidence, otherwise unknown. Local redacted hardware/env report, machine-readable exports, reproducible benchmark mode.
Deliver: diagnostics guide, creator guide, export schema and attribution methodology. Owner: tooling engineer. Gate: known synthetic stalls detected, unknown causes labeled, reproducible parsable exports and measured overhead. Risk: instrumentation changes measurements or incorrectly blames another mod.

## Phase 11 — Stability and recovery (L, 60–90 h)

Objective: reduce impact of interrupted sessions and bad settings. Startup marker distinguishes clean shutdown, interrupted initialization and active-session failure. Quarantine candidates, not assumed culprit. Safe launch from corrupt config and restart loops; backup/restore browser and integrity checks. Editor autosave and session restore at safe intervals, defer to overlapping mods. Conflict doctor from Phase 12. Window/monitor changes, private resource recreation on GL context loss where supported, fallback at safe boundaries. Cannot promise recovery when game context itself is unrecoverable. Rollback prior release.
Deliver: troubleshooting/recovery guides, fault tests and limitations. Owner: integration. Gate: scripted crash/kill/context invalidation cases, no corrupted-resource reuse or test data loss; safe-launch from clean/broken config. Risk: restore overwrites valid data; explicit approval and validation.

## Phase 12 — Compatibility program (XL, 100–160 h)

Objective: complete first-class compatibility layer, public contract and test infrastructure. Begin in Phase 1; full details in [compatibility](compatibility.md). Maintain per-feature rule engine with version checks and visible reasons. Data-driven profiles validated and safely distributed. Mod categories: menus, overlays, replay/input, editors, texture/font/shader/UI, audio, saves, multiplayer, optimization and undocumented injected tools. Test chain order, stable node identity/values, graphics-state hygiene, owner thread, timing and original resource semantics. Conflict doctor reproducibly isolates candidate combinations, safe restart on failure and redacted report. Harness launches licensed local test installation with individual and pairwise combinations, fixed levels and visual/timing/leak checks. Generate versioned matrix. Mod-author beta, advance notice, issue template and adapter contribution process.
Deliver: COMPATIBILITY, matrix, rules, harness, candidate API and compatibility issues. Owner: compatibility maintainer. Gate for mature release: thirty current eligible mods, 45 top-ten pairwise cases, no unresolved critical regression and tested mitigations; API v1 frozen with at least one third-party consumer. Risk: stale results after updates; invalidate by version.

## Phase 13 — Hardware and quality validation (L, 60–100 h)

Objective: validate across NVIDIA, AMD, Intel, older drivers, low VRAM, hybrid laptops, high-refresh, HDR and high DPI. Reference RTX 3060 Ti/i7-10700K/32 GB; weak Intel iGPU/4-core/8 GB; candidate older GTX 1050 Ti/1650, RX 5000/6000, Intel Arc, hybrid laptop, 1440p/4K and 144–360 Hz. Candidate hardware is not confirmed available. Long sessions, stress levels and fuzz levels/saves/assets/shaders/profiles. Automated pixel comparison with matched deterministic conditions; document tolerances and nondeterminism, don't hide real bugs. Unit/property, ABI, applicable Miri/Loom, fuzz, latency, determinism, fault-injection, leaks and supported mod integration gates. Dedicated physical test machine for GPU measurements; hosted CI for deterministic tests.
Deliver: hardware/driver matrix, benchmark reports, quality checklist. Owner: QA/compat. Gate: validated multi-vendor results; no unresolved release blockers; disclose untested systems. Risk: claiming support without testing.

## Phase 14 — Ecosystem and platform (L/XL, 90–140 h)

Objective: versioned APIs and extensibility without internal dependencies. See [API](api.md). C ABI and Rust/C++ wrappers, events, opt-outs, pass registration, profiler and settings API. Modular statically linked crates initially, eventually dynamic core and API versioning. Native plugins are trusted code, not sandboxed. Document lifecycle, permissions, deprecation and compiled examples. Creator profiles: validated bounded declarative files, explicit accept/edit/ignore, only own presentation settings, no gameplay/other mod changes, executable code or auto downloads. Publish raw benchmark reports in repository first; no launch website. Later consider manually submitted report site with methodology, hardware filters, outlier labels, sample sizes, official/community distinction and no auto uploads. RFCs, beta channel, SemVer, Discussions/Discord, issue/PR templates, code of conduct and succession.
Deliver: API reference, C headers, Rust doctests, author guide/template, profile schema, RFC and optional site spec. Owner: API maintainer. Gate: independent consumer, compiled examples and API version tests. Risk: premature freeze; private experimental interface first.

## Phase 15 — Release and maintenance (L, 40–70 h initial)

Objective: maintainable Geode package, signed manifest/checksums, archived symbols, pinned toolchains and dependencies, exact GD/Geode support, release workflow, rollback, licensing and docs. Early Geode maintainer discussion and index approval; no speculative hooks on updates. On GD change: mark unsupported, update bindings, review integration, layout/smoke tests, visual/timing/mod regressions, experimental build, promote only on evidence. Target triage within one working session, not guaranteed re-resolution in hours. Current stable only; custom installer eventually, Android/macOS later with portable Rust boundaries. No telemetry.
Deliver: release guide, support/deprecation policy, brand package, rollback and supported versions. Owner: release maintainer. Gate: clean install/update/rollback, verified artifact, index submission or documented external alpha. Risk: update churn and packaging review; version gates, small releases and maintained docs.

See [release plan](release-plan.md) for milestones, first two weeks, risks and documentation schedule; [backlog](backlog.md) for priorities. No phase is marked complete just because a document exists.
