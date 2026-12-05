# Frame pipeline and benchmark research

Status: investigation plan. No runtime captures, actual offsets, hook frequencies or benchmark data were collected for the initial roadmap. The following graph is a working model, not an observed call graph for 2.2091.

```text
Windows events / input
  -> Scheduler and game update (physics, actions, triggers, audio)
  -> Scene tree traversal and transforms
  -> Level draws (objects, particles, glow, effects)
  -> UI draws (menus, HUD, fonts, overlays)
  -> GL submission and composition
  -> Swap / presentation
```

Actual order can differ, especially around post-processing, external callbacks and nested scenes. Verify through current Geode bindings, CPU traces and graphics captures. A public binding proves an exposed name/layout, not runtime ordering.

## Investigation inventory

| Component | Questions |
| --- | --- |
| CCNode | Traversal order, dirty flags, transform cost, child ordering |
| CCSprite | Quad creation, textures, color/opacity propagation |
| CCSpriteBatchNode | Batch boundaries, ownership, vertex updates |
| CCTextureAtlas | Buffers, indices, uploads |
| CCParticleSystem | Separate simulation from render preparation |
| CCLabelBMFont | Glyph layout, sprites, batching |
| PlayLayer | Draw entry points, transitions |
| GJBaseGameLayer | Object layers, visibility, z-order |
| Glow / blend | Additive, alpha, ordering and texture usage |
| Camera | Rotation, zoom, flip, mirror and coordinate spaces |
| Shader triggers | Passes, targets, stencil, clipping, uniform state |
| Editor | Viewport traversal, grid, selection and previews |
| Resources | Search paths, resolution variants, sprite sheets, cache invalidation, texture-pack resolution |
| Present | Context ownership, swap interval, overlay order |

Non-rendering: level string decompression/tokenization/parsing/object construction, save serialization/read/write, audio seeks/device lifecycle, network responses, level browser and thumbnails, and confirmed memory leaks. For each, record owner thread, inputs, outputs, side effects, known hook participants and eligibility for private worker processing. A method named draw/update/render is not automatically presentation-only.

Hook inventory records stable versus fragile locations, supported version, expected module, evidence source, hook chain, restrictions, failure policy, and whether a replacement is possible. Investigate current Bismuth behavior from public material and controlled comparisons without copying any code. Do not infer closed-source internals. Use [compatibility inventory](compatibility.md) for cross-mod research.

## Workloads

| ID | Fixed workload |
| --- | --- |
| B01 | Stereo Madness or fixed vanilla level |
| B02 | Medium community level |
| B03 | Extreme object count |
| B04 | Glow and transparency |
| B05 | Particles |
| B06 | Shader effects |
| B07 | Camera rotation, zoom, mirror, 3D effects |
| B08 | Dense platformer |
| B09 | Large editor viewport |
| B10 | Icon kit / customization |
| B11 | Level browser / search |
| B12 | Cold startup |
| B13 | Cold and warm level load |
| B14 | Large local save |
| B15 | Two-hour session, repeated scene changes |
| B16 | Texture-pack loading and replacement |

Use locally authored or redistributable fixtures. Record level IDs, versions, hashes, game settings, hardware, driver, OS, GD, Geode, mod versions and exact Seraphium revision. Offline scripted inputs for deterministic integration tests only; do not ship gameplay automation. Preserve simulation and input semantics. Where capped, use CPU/GPU timing and draw counts instead of bypassing FPS.

## Baseline methodology

Compare vanilla, Geode alone, then Geode + Seraphium. For each optimization also compare same build enabled/disabled. Use identical resolution, graphics settings, drivers, power state, warm-up, fixed run length and alternating test order. Initial plan: ten paired 60-second captures per performance case, extend if noisy. Distinguish OS file-cache cold/warm runs. Measure multiple hardware tiers. Separate driver, CPU-bound, GPU-bound and presentation-bound workloads.

Collect frame intervals and presentation intervals, average FPS, 1%/0.1% lows, p99/p99.9, histogram/variance; CPU stage time and sampled stacks; delayed GPU timestamp queries (never block the game thread); draw calls, batches, vertices, texture binds and state transitions; process RAM/private bytes, private GPU allocations and allocation peaks; startup, parsing, object creation, save, menu/network, audio latency and synchronization. Label unavailable values; private resource estimates are not total VRAM. Define low-FPS formula consistently (percentile reciprocal versus average of slow frames). Record profiler overhead.

Use Tracy CPU/GPU zones, RenderDoc graphics capture and NVIDIA Nsight as applicable. PIX is relevant to future Direct3D paths; do not assume it can capture current GL. Captures can change performance; use them to inspect structure rather than as the only benchmark.

Report median and distributions, paired differences, confidence intervals, run-to-run variance and non-inferiority margins. Set numeric targets only after this baseline. Reject changes within noise or with fidelity, determinism, latency, compatibility or data regressions. Publish negative results. A 20% frametime reduction implies 25% theoretical uncapped throughput increase, not necessarily real FPS; formula: (before/after - 1) × 100.

## Diagnostics and attribution

Record metrics in a bounded ring buffer, avoid per-frame allocation or synchronous I/O where feasible. Collect GPU timing asynchronously and mark unavailable. Basic overlay: FPS, p50/p95/p99/p99.9, CPU stage/GPU durations, draw calls, batches, vertices, textures, private memory, cache queues, active/disabled features, fallback and stalls. Measure the instrumentation cost separately.

For creators, attribute object counts and draw calls directly; associate batches using command metadata; use direct CPU zones and delayed GPU timers; use sampled or controlled editor-only experiments for per-group and per-trigger estimates. GPU work overlaps, and a batch's cost cannot be divided equally among its objects. Clearly label measured vs estimated attribution and avoid displaying hidden gameplay details. Suggest simplifications only with evidence.

Hitch candidates: shader compile, upload, synchronous disk read, allocation, worker waits, audio device/initialization, network completion, another mod's measured hook. Time correlation alone does not establish cause. Say "cause unknown" rather than blame an installed mod.

Frametime recorder: local ring buffer, raw intervals, stage durations, configuration; compare histograms, percentiles and confidence intervals. Hardware report: OS, CPU/GPU, driver, capabilities, GD, Geode, revision, settings, mod versions and bounded errors. Redact usernames, paths and identifiers; no automatic upload. Suggested files: report.txt, environment.json, frametimes.csv, feature-status.json, recent-events.json.

## Report template

```json
{
  "schema_version": 1,
  "seraphium_version": null,
  "git_revision": null,
  "gd_version": "2.2091",
  "geode_version": "6.1.0",
  "hardware": {
    "cpu": "Intel Core i7-10700K",
    "gpu": "NVIDIA GeForce RTX 3060 Ti",
    "ram_gib": 32,
    "driver_version": null
  },
  "workload": {
    "id": null,
    "content_hash": null,
    "resolution": [1920, 1080],
    "duration_seconds": null
  },
  "results": null
}
```

Unmeasured results remain null. Include raw captures and reproduction steps, not invented figures. Deliver ranked bottleneck report, actual frame write-up with confidence/evidence per claim, hook inventory, non-rendering research, mod inventory and baseline report before choosing first optimization.
