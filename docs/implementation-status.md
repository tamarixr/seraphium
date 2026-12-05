# Implementation status

Geometry streaming update, 2026-12-05. Continues the existing PR #1 and approved research. PR #2 stays separate and unmerged.

## Working implementation

- Opt-in large game-atlas uploads through the Rust GL mapped-range backend, with Geode-owned slot integration and original indexed draw/hook chain. GPU byte/pixel/state parity and paired synthetic timings pass; whole-game qualification remains open.
- First game text fast path: bounded ASCII checks, SSE2 UTF-16 preparation, shared-runtime allocation, original Unicode fallback, exact-address hook conflict checks and a saved independent-menu toggle.
- Version-gated Geode/Rust integration, bounded frame recorder, nonblocking sampling, exact statistics, dropped counts, live settings and startup safety.
- Bounded private command queue, adjacent batching, context generations, backend preflight, explicit vertex layouts, rounded surfaces and text quads.
- Custom Rust desktop OpenGL backend: shader compilation, private VAO/VBO/index buffers, font texture, streamed uploads, submission and scoped state restoration.
- Independent custom menu: antialiased text, rounded panels, live measured labels, real enable/safe-mode/recording/ASCII-text controls, mouse/keyboard navigation and close button.
- Geode adapter connects pre-swap composition, settings persistence, paired keyboard/touch ownership, wheel/IME capture, focus-loss and active-gameplay restrictions.
- Safe fallback: failed UI initialization/context ownership closes the menu, records a reason and prevents repeated retry until restart. Game rendering remains original.

All four crates are linked into the mod DLL. The renderer currently executes Seraphium's private UI workload. It does not replace the game's level renderer or claim game FPS gains.

## Validation

Rust tests cover recorder lifecycle/statistics, ABI layouts, glyph preparation, queue semantics, menu input/layout and bounded input ownership. Native C/C++ tests link the real static library.

Native GPU tests passed locally on RTX 3060 Ti / NVIDIA 621.24 for GL 3.3 core, GL 4.6 compatibility and GL 4.0 core. Tests render pixels, check visible glyph/panel output, require a single batched draw, change actual preferences, verify touched GL state and exercise no-context quarantine. The generated frame was visually inspected. These are native renderer tests, not licensed-GD integration tests.

The [previous foundation CI](https://github.com/tamarixr/seraphium/actions/runs/47525663489) passed with Rust 1.85.1. The renderer/menu package also passed [Windows CI](https://github.com/tamarixr/seraphium/actions/runs/47530275639). The text update must separately pass the pinned toolchain and Geode package workflow. Hosted machines without GL 3.3 explicitly skip GPU tests; they must not be reported as GPU passes.

## Next roadmap gates

Actual GD frame graph and context/overlay ordering, baseline captures, C001-C005 mod scenarios, whole-game performance validation, game geometry snapshots and resource-lifetime adapters, texture-pack fidelity, hardware coverage, versioned TOML/migration and compatibility rules remain open.

Before replacing any game submission, establish its owner thread, callbacks, resources and observable state; demonstrate fidelity and performance, with original fallback available before irreversible submission. The private UI renderer is the first operational engine scope, not completion of the full renderer roadmap.

See [renderer/menu contract](renderer-menu.md), [validation](testing.md), [roadmap](roadmap.md) and the approved [prioritized backlog](https://github.com/tamarixr/seraphium/blob/docs/research-roadmap/docs/research/backlog.md).

Native comparison against the locally installed licensed Cocos library passes for ASCII lengths 0..4096, Unicode, invalid input, null and oversize. The [text benchmark](benchmarks/ascii-text.md) measures conversion time only. Local validation now comprises 32 Rust tests and 9 native tests, including all four GPU cases. In-game hook dispatch, label timing and frame gains remain unmeasured.

The [geometry streaming backend](geometry-streaming.md) is integrated at the actual atlas upload boundary. The native GPU benchmark measures synthetic buffer reuse under draw load, not a licensed-game frame. The control is off by default while full runtime compatibility and FPS qualification remain outstanding.

Installed-library atlas validation now passes via the shared production adapter, including resize, partial draws, exact pixel/VBO/draw-count preservation and forced fallback/recovery cases. [Native Cocos measurements](installed-cocos-atlas.md) are separate from synthetic results and remain isolated from full-game frame performance.

The geometry setting now selects a measured complete-medium-buffer method as well as the earlier large-range method. The former requires proof of a whole allocation overwrite; smaller or partial medium uploads retain the original function. The three-way benchmark includes the previous backend and no-change controls rather than treating every new method as a gain. [Details](complete-atlas-uploads.md).
