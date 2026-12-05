# Implementation status

Foundation update, 2026-12-05. Reviewed PRs #1 and #2 and all ten documents under docs/research on docs/research-roadmap before implementation. PR #1's original Windows job succeeded (run 47522671829). Neither PR has been merged by this update.

## Implemented

- Rust frame recorder: bounded storage, exact percentiles, running sums, nonblocking sampling, dropped-sample count, session rejection and panic/poison quarantine.
- Geode adapter: pending settings at outer frame boundaries, startup Shift/environment safe mode, reentrancy guard and reset intervals across configuration changes.
- Command library: preallocated quad/batch storage, adjacent order, full current batch key, atomic multi-quad preflight, context-generation checks and a backend submission contract.
- Independent menu foundation: retained open/focus state, abstract input, DPI layout, three existing preferences, metadata labels and monochrome surface commands.
- Rust, C/Rust ABI and native clock/RAII tests; warning checks before Windows packaging.

Only the recorder and Geode adapter run in the current game package. Render and UI are compiled/tested workspace libraries without a game connection. No GL driver, text renderer, game input capture or finished in-game custom menu exists yet.

## Roadmap gates still open

| Area | Remaining evidence or implementation |
| --- | --- |
| Phase 0 | Exact pinned-toolchain package verification on the updated CI and runtime init/shutdown smoke test |
| Phase 1 / P0 baseline | Actual frame call graph, GL owner, CPU/GPU captures, vanilla/Geode/Seraphium paired measurements and ranked bottlenecks |
| Phase 2 | Versioned TOML/migration, feature registry, validated mod inventory/rules, crash markers and local reports |
| Phase 3 / performance | First measured game rendering optimization with fidelity, simulation and compatibility evidence |
| Phases 4?5 | Game snapshots, actual GPU resources, GL backend, state restoration, pixel checks and validated fallback boundaries |
| Independent menu | Glyph/text rendering, safe host input and draw adapters, settings synchronization and accessibility checks |
| Compatibility | C001?C005 runtime scenarios and exact mod versions; no tested combinations yet |

The isolated recorder benchmark is in [benchmarks](benchmarks/recorder-statistics.md). It does not satisfy the game performance release gate. The approved [prioritized backlog](https://github.com/tamarixr/seraphium/blob/docs/research-roadmap/docs/research/backlog.md) still governs the next work. No phase is declared complete from unit tests alone.

## Next implementation boundary

Capture a licensed local GD installation with the recorder disabled and enabled, establish context/thread and callback order, and record the first five compatibility scenarios. Use those results to select a presentation-only optimization and a safe custom-menu composition/input boundary. Until then, keep game draw replacement disabled and continue deterministic library work without pretending it has shipped in-game.
