# ADR 0002: runtime sessions and private command preparation

Accepted for the foundation update. Follows the approved research requirements; does not complete the rendering phases.

## Context

The initial recorder blocked on a mutex, initialized settings only once and held clock history independently of runtime state. An independent Rust rendering engine and menu are approved, but game frame boundaries, GL state ownership and actual bottlenecks still lack runtime evidence.

## Decision

Keep the original Geode hook and C ABI. Add nonblocking recording, immutable report results, an owner-thread configuration contract, session-token rejection and restart-only quarantine. Keep legacy entry points for the initial shim and add a combined record/report entry point. All settings events only mark configuration pending; the next outer frame boundary applies it. Shift and the environment safe-mode flag are latched at load.

Start real render and UI library boundaries without connecting speculative game hooks. Preallocate bounded command storage; merge adjacent identical state only. Multi-quad enqueueing is atomic with respect to validation/capacity errors. Preflight every backend batch before submission; distinguish rejected preparation from irreversible submission errors. Unsupported paths stay with the original renderer.

Keep the menu's retained state and layout in Rust. Geode settings remain temporary. No new UI framework dependency or placeholder in-game settings. A future adapter handles text, input capture and effective restrictions separately from requested preferences.

## Consequences

The game alpha gains live safety controls and lower-cost report calculation. Render and menu tests can run without GD or a GPU. No game resource is replaced and no FPS, mod compatibility or visual fidelity result is claimed. The command libraries are not linked into the mod package yet.

Statistics selection is an isolated optimization, not evidence that game rendering got faster. Game benchmarks must measure the whole instrumentation path, including running-sum updates, FFI, locks, logging and disabled-mode overhead. Context/backend work waits for a verified owner-thread boundary, state restoration and baseline captures.

Reconsider the runtime synchronization contract before exposing configuration to arbitrary third-party threads or dynamic plugins. Reconsider batching keys when new backend dependencies are discovered. A generation match is necessary, not sufficient, for a live resource.
