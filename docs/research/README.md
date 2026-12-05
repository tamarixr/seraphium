# Seraphium engineering research

Research and planning snapshot: 2026-12-05. This directory preserves the initial engineering roadmap and subsequent owner-approved decisions. It is not a report of completed reverse engineering or measured performance. The first implementation PR is [#1](https://github.com/tamarixr/seraphium/pull/1).

| Document | Contents |
| --- | --- |
| [Requirements](requirements.md) | Approved scope, decisions, safety and compatibility requirements |
| [Architecture](architecture.md) | Integration decision matrix, crate boundaries, FFI, renderer and custom menu |
| [Roadmap](roadmap.md) | Phases 0–15, tasks, deliverables, owners, effort, acceptance and risks |
| [Frame research and benchmarks](frame-research.md) | Investigation plan, candidate hook paths, baseline method and metrics |
| [Compatibility research](compatibility.md) | Thirty candidate mods, conflict classes, test matrix and rules |
| [Public API proposal](api.md) | Rust and C ABI sketches, events and custom render passes |
| [Release plan](release-plan.md) | Milestones, first release, first two weeks, risks and documentation |
| [Backlog](backlog.md) | Sixty prioritized engineering tasks |
| [Brand specification](branding.md) | Approved icon direction, secondary concept and asset requirements |

## Evidence status

The initial research identified Geode 6.1.0 and Geometry Dash 2.2091 as the development targets as of this snapshot. The Geode SDK exposes version-specific bindings, mod metadata, hook facilities and mod enumeration. Bismuth publicly describes an experimental Geometry Dash renderer rewrite; its internal performance and implementation were not independently measured.

The original roadmap's proposed frame call graph, conflict hypotheses, effort ranges and target performance figures remain proposals. No game executable was instrumented for that roadmap, no compatibility combination was run, and no benchmark figures were measured. The official live top-thirty mod ranking, complete naming clearance and exact icon dimension remain unverified. The current build status should be read from PR #1 and its CI, not inferred from this research.

Reference starting points (not substitutes for runtime evidence):

- [Geode SDK release v6.1.0](https://github.com/geode-sdk/geode/releases/tag/v6.1.0)
- [Geode SDK release v6.0.0](https://github.com/geode-sdk/geode/releases/tag/v6.0.0)
- [Geode documentation](https://docs.geode-sdk.org/)
- [Geode versioned SDK source](https://github.com/geode-sdk/geode/tree/v6.1.0)
- [Geode bindings](https://github.com/geode-sdk/bindings)
- [Geode mod index](https://geode-sdk.org/mods)
- [Bismuth reference repository](https://github.com/iliasHDZ/Bismuth)
- [Tracy](https://github.com/wolfpld/tracy), [RenderDoc](https://renderdoc.org/), [Nsight Graphics](https://developer.nvidia.com/nsight-graphics)

The earlier chat's web citation identifiers are not durable repository links. The links above are reference entry points; record exact files, versions, access dates and capture IDs in new research notes. Do not copy Bismuth code.

The owner-approved requirements take precedence over the original proposed roadmap whenever they differ. Update the relevant ADR and the implementation documentation together when decisions change.
