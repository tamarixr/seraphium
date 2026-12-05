# Compatibility research

The original public-source shortlist is not a verified live top-thirty ranking. Exact versions, availability on the target game version, hook locations and actual compatibility are unknown until inspected and tested. Prioritize coverage of distinct mod categories rather than historical download counts. Closed-source behavior requires controlled testing, not guesses.

## Contract

Geode integration preserves dependency/load order and calls through hooks. Do not delete, replace or reparent game nodes, change values visible to other mods, or alter input, timing, saves, audio, network or texture lookup. Provide scoped node/layer opt-out. Restore all graphics state touched, preserve original callback and present order and make the render target available to authorized shader/readback paths. Honor texture packs, path priority, runtime reload and resource identities. Game objects and mod-facing calls stay on the owner thread; workers receive private snapshots. Detect duplicate QoL features and defer or disable; never silently compete. A compatibility regression blocks release.

## Initial candidate inventory

| Mod / tool | Area | Main test |
| --- | --- | --- |
| Node IDs | Integration | Node tree integrity |
| Alpha's UI Pack | UI framework | Custom nodes/layout |
| Eclipse Menu | Mod menu | Overlays, state and settings overlap |
| QOLMod | Mod menu | Feature ownership |
| Prism Menu | Mod menu | Overlay interaction |
| Mega Hack | External menu | Closed-source interoperability |
| Click Between Frames | Input modification | Unchanged event/frame semantics |
| Click Sounds Full | Audio | Input-linked audio timing |
| Globed | Multiplayer | Remote-player rendering |
| BetterEdit | Editor | Viewport/lifetime |
| Tinker | Editor UI | Layout/selection |
| Object Workshop | Creator assets | Insert/resource changes |
| Allium Drawing Tool | Editor | Rapid creation |
| DevTools | Developer | Scene inspection |
| Texture Loader | Assets | Resolution/reload |
| Texture Workshop | Assets | Pack installation |
| Happy Textures x3c | Assets | Texture modifications |
| More Icons | Customization | Asset identity |
| Separate Dual Icons | Customization | Multiple player render states |
| Icon Gradients | Visual | Color/shader |
| Death Animations | Visual | Effects/lifetime |
| Menu Shaders | Visual | Custom passes |
| Jukebox | Audio | Replacement/sync |
| Improved Song Browser | Audio/UI | Browser/loading |
| Misc Bugfixes | General | Overlapping hooks |
| BetterInfo | UI/network | Popup/async results |
| Integrated Demonlist | UI/network | External information |
| GDUtils | General | UI/feature overlap |
| Trashcan | Saves | Deletion/recovery |
| Bismuth | Renderer | Competing submission ownership |

Separately test OBS, Steam Overlay, Discord Overlay, RenderDoc, NVIDIA App overlay, compatible replay tools such as xdBot and driver capture tools. This list is historical planning, not an endorsement or confirmation of current support. Refresh current usage, versions and mod IDs during Phase 1. Do not copy Bismuth code.

## Conflict hypotheses

| Category | Risk | Mitigation | Test |
| --- | --- | --- | --- |
| Mod menu | Changed render state | Scoped restoration | Toggle during level |
| Overlay | Present order | Original presentation path | Capture game and menus |
| Input | Latency or event reordering | No input hooks or simulation changes | Compare event/simulation trace |
| Replay | Frame semantics | Preserve original timing | Offline equivalence |
| Editor | Cached node pointer | Preserve object identity | Edit, undo, delete, reload |
| Texture loader | Stale handles | Generation invalidation | Repeat pack swaps |
| Icons | Runtime replacement | Original lookup | Switch icons |
| Shader | Framebuffer ownership | Explicit barriers | Exercise multiple passes |
| UI | Node positioning | Preserve game nodes/layout | Resize and inspect |
| Multiplayer | Unexpected nodes | Vanilla path for unknown nodes | Multiple remote players |
| Audio | Seeking/replacement | Defer audio ownership | Restart, seek, device changes |
| Save | Concurrent file replacement | Coordinate or defer | Save, restore, kill during write |
| Optimization | Overlapping caches/renderers | Detect overlap, disable affected features | Isolated/combined runs |
| Unknown DLL | Undocumented behavior | Conservative profile | Startup, level, overlay smoke |

For each mod record ID, version, GD/Geode/Seraphium versions, source availability, verified hooks and suspected hooks separately, draws custom content, scene mutations, sprite/batch access, texture/font changes, present hooks, frame timing, audio, saves, network, evidence, status, mitigations and test IDs. Use unknown until confirmed.

## Runtime rules

Each optimization declares feature ID, game versions, hardware requirements, hooks, ownership, known conflicting versions, fallback and test IDs. Example only (not real conflict):

```toml
schema_version = 1
[[rules]]
id = "example-renderer-conflict"
mod_id = "example.other-renderer"
version = ">=1.0.0, <2.0.0"
disable = ["render.experimental_backend", "render.batching"]
reason = "Overlapping render submission ownership"
```

Use declarative validated rules, bounded file size and known feature IDs. Rule files cannot disable safety policies. Detect mods via Geode query API and best-effort module enumeration for injected DLLs. Never claim universal external-tool detection. Show per-feature disable reason. External profiles can be updated independently using explicit trusted distribution; do not automatically fetch data. Statuses: compatible, compatible with mitigation, partial, conflicting, untested, unsupported version. Invalidate evidence when relevant versions change.

Conflict doctor records repro, suggests controlled feature changes, repeats repro, isolates candidate mod/feature pairs, exports local report. Intermittent crashes require repeated testing; one successful restart does not prove a culprit. Do not automatically uninstall or edit unrelated mods.

## Integration harness

Use a licensed local GD installation on a dedicated test machine. Do not redistribute game binaries or private saves in CI. Tests: startup/shutdown, menus, load/restart, editor entry/exit, pack reload, overlay, resize/monitor changes, save operations, scene transitions, pixel comparison, GL errors, leaks, timing and performance regressions. Top-ten pairwise set has 45 distinct two-mod combinations in addition to isolated tests. For later stable release target thirty eligible current mods and 45 pairwise cases, with documented mitigation, no default visual regression, and frozen API v1 used by a third-party mod. Untested stays untested.

First five scenarios:
- C001 vanilla, Geode-only, Seraphium startup/level/exit and separate baseline.
- C002 Seraphium + Node IDs, inspect original nodes.
- C003 Seraphium + Texture Loader, pack resolution and reload.
- C004 Seraphium + Eclipse Menu or OBS, overlay and capture.
- C005 Seraphium + BetterEdit, editor/object inspection and transitions.

Substitute current equivalent if a candidate lacks GD support, mark original test blocked. Publish generated matrix with exact versions and notes per release. Mod authors get early access, advance notice for API changes, reproducible issue template, triage labels and adapter/rule contribution path. Never mark a mod incompatible from a single unexplained crash.
