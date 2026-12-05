# Release plan, validation and maintenance

## First public release

0.1.0 is a small, validated performance mod. Required: Rust/Geode integration, version gates, safe launch and master switch, configuration/migration, mod detection and confirmed mitigation, basic independent menu/overlay as feasible, frame recorder and local report, basic hardware recommendations, public baseline, compatibility matrix, package and documentation. At least one real measured optimization (render-only visibility, transform/vertex cache, allocation or scoped GL-state reduction) must pass tests. If none pass, publish diagnostics-only experimental alpha instead of claiming performance improvement.

Deferred: advanced batching, full custom renderer, mature custom UI and asset pipeline, cross-frame/parallel render preparation, audio and save optimizations, full analyzer, public plugin ABI, website. Start independent UI early; no permanent dependence on Geode's UI. No frame generation, bypass or gameplay changes. Custom installer and platforms after foundation.

The first development sequence is provisional: alpha.1 foundation and profiling; alpha.2 CPU overhead; alpha.3 render/visibility caching; alpha.4 draw and state optimization; alpha.5 buffer and memory; alpha.6 parallel preparation if justified; beta.1 compatibility; beta.2 tuning/validation; 0.1 stable. Do not implement arbitrary optimizations before profiling.

## Milestones

The later owner-approved architecture proposed 0.1 validated performance/basic diagnostics; 0.2 batching and buffers; 0.3 custom Rust render engine; 0.4 independent menu/UI; 0.5 jobs/assets; 0.6 diagnostics/creator tools; 0.7 memory/loading/recovery; 0.8 alternative backend experiments; 0.9 dynamic linkage/API and compatibility; 1.0 validated stable contract; 1.x custom installer and Android/macOS. Earlier labels differ slightly; phases are authoritative, release numbers are planning labels rather than promises.

| Milestone | Solo (10 h/week) | Three contributors |
| --- | --- | --- |
| Architecture/baseline | 2–3 months | 4–6 weeks |
| First public release | 5–10 months | 2–4 months |
| Batching | 8–13 months | 4–6 months |
| Experimental renderer | 12–22 months | 6–10 months |
| UI/assets | 18–30 months | 8–14 months |
| Diagnostics/I/O | 2–3.5 years | 12–20 months |
| Stable API / 1.0 | 3–5 years | 15–27 months |

Phase estimates total 1,330–2,105 engineering hours before contingency, about 2.6–4 years at 10 h/week uninterrupted, 3–5 years allowing maintenance/update churn. First release estimated 210–350 hours, 5–8 months active work plus contingency. Team scenario: three contributors at 10 h/week each, ~21–24 effective combined hours after coordination. A rendering; B core/FFI/jobs/config/I/O; C integration/QA/compat/UI/releases. Sequential discovery and test dependencies limit speedup. Estimates do not imply background work or delivery dates.

## First two weeks (20 hours)

| Day | Hours | Task |
| --- | ---: | --- |
| 1 | 1.5 | Workspace, license, README and ADR register |
| 2 | 1.5 | Pin Rust, Geode, Windows SDK, CMake/Ninja; build SDK example |
| 3 | 2 | Rust staticlib, C header, link into Geode DLL |
| 4 | 1.5 | Init/shutdown ABI, status and panic containment tests |
| 5 | 1.5 | Game/loader version and unsupported hook gates |
| 6 | 1 | C001/C002 vanilla, Geode, Node IDs |
| 7 | 1 | ADRs, build instructions, dev package |
| 8 | 1.5 | Lightweight frame timer and profiler attachment |
| 9 | 1.5 | RenderDoc capture, preliminary draw/target boundaries |
| 10 | 2 | CPU traces from light/heavy local levels |
| 11 | 1.5 | Workload IDs, resolutions, warm-up, export schema |
| 12 | 1.5 | Safe mode, master switch, config fallback and hook chain |
| 13 | 1 | C003–C005 pack loader, overlay and editor transitions |
| 14 | 1 | Preliminary research note, unknowns, next investigation |

Initial issues: SF-001 workspace; SF-002 Geode shim (001); SF-003 C ABI (002); SF-004 version/capabilities (003); SF-005 local logging (003); SF-006 safe launch (004); SF-007 frame capture (002); SF-008 benchmark fixtures (007); SF-009 mod inventory; SF-010 baseline (008); SF-011 first measured optimization (010); SF-012 regression tests (011). Dependencies in parentheses. C001–C005 defined in [compatibility](compatibility.md). Do not mark planned tasks done without evidence.

## Acceptance and CI

Every optimization PR answers: measured workload; preserved behavior; observable impact to other mods; evidence of gain beyond noise; disable/fallback path. Reject significant maintenance burden for negligible gains. Test disabled and enabled modes, direct game behavior, compatibility and latency. Define acceptance margins after baseline. Require unit/property tests, FFI layout and lifecycle, applicable Miri/Loom/sanitizers, fuzz with no unresolved reproducible crashes, visual regression with documented tolerance, determinism, performance non-inferiority, save fault recovery, long-session resource stability and verified mod combinations. See [frame research](frame-research.md) for methodology and report template.

Run fmt/static checks and Rust unit tests per code PR. Windows package workflow only for relevant paths; docs-only changes should not repeat expensive builds. Integration tests use dedicated licensed installation; scheduled or explicitly requested benchmarks use physical GPU hardware. Release packaging on approved tag. Keep related implementation/test/docs/changelog in one coherent commit per PR update. Do not trigger builds on each minor doc edit. Keep debug symbols and checksums; signing, reproducible dependencies and rollback. No merge or public release until approval and applicable gates pass.

## Risk register

| Risk | Probability / impact (estimated) | Mitigation |
| --- | --- | --- |
| GD binding breakage | High / critical | Exact version gates, update tests |
| Geode update skew | Medium / high | Unsupported fallback |
| Hook-order conflicts | High / high | Geode chain and ordering tests |
| Incorrect FFI layout | Medium / critical | Generated headers, ABI tests |
| Stale game pointers | High / critical | Scoped lifetime/generation checks |
| Rust panic / C++ exception crosses FFI | Low / critical | Boundary containment |
| Alpha blending errors | High / high | Ordered batching and pixel tests |
| Stale transform caches | High / high | Verified invalidation |
| Missing render effects | Medium / high | Coverage matrix and fallback |
| Driver bugs | High / high | Multi-vendor capability rules |
| Graphics-state leaks | Medium / high | Scoped restoration |
| Capture incompatibility | Medium / high | Original presentation |
| Texture-pack conflicts | High / high | Original lookup and revisions |
| Undocumented injected mods | High / high | Conservative profile |
| Worker accesses live nodes | Medium / critical | Snapshots/thread assertions |
| Added visual latency | Medium / high | Same-frame work and measurement |
| GPU buffer lifetime | Medium / critical | Fences, generation tracking |
| Invalid cache reuse | Medium / high | Versioned content hashes |
| Malformed assets | High / high | Bounded parsers, fuzz |
| Heavy/untrusted shaders | Medium / high | Explicit opt-in, limits, fallback |
| Save corruption | Low–medium / critical | Backup and fault injection |
| Audio desync | Medium / high | No clock changes, measured sync |
| Server rate-limit / rules | Low / high | No additional automated requests |
| Privacy leakage | Medium / high | Redaction tests/local exports |
| Unfair visuals | Medium / high | Default fidelity, optional review |
| Index rejection | Medium / high | Early maintainers' review |
| License conflicts | Low–medium / high | Audit dependencies/assets, no Bismuth reuse |
| Misleading benchmarks | Medium / high | Raw results, repeatability |
| Incorrectly blaming mods | Medium / high | Evidence-based attribution |
| Scope creep | High / high | Independent first release |
| Burnout | High / high | Small milestones and limited commitments |
| Bus factor | High / medium | Build docs and succession |

## Documentation schedule

Roles are responsibilities, not assigned staff. Documentation ships with behavior, reviewed like code.

| Document | Due | Owner | Update point |
| --- | --- | --- | --- |
| README | 0–2 | Release | Every release; install, scope, limits, versions, conflicts, bug reports |
| ARCHITECTURE | 2 | Core | Integration and architectural changes; data flow and context ownership |
| Frame research / non-rendering paths | 1 | Render/core | New runtime evidence, sources/confidence |
| ADR register | 0 onward | Decision owner | Before implementation |
| COMPATIBILITY and generated matrix | 2 onward | Compat/QA | Exact tested-version changes |
| Build guide | 2 | Integration | Toolchain changes |
| CONTRIBUTING | 2 | Core | Process changes |
| SECURITY | 2 | Core | Privacy and policy changes |
| Benchmark methodology | 1 | QA | Method changes |
| Raw benchmark reports | 1 onward | Optimization author | Every optimization, negative results too |
| Texture and UI customization | 6 | Assets/UI | Pipeline changes |
| Save recovery | 8 | Core | Restore behavior |
| Creator analyzer guide | 10 | Tooling | Attribution/limitations |
| Troubleshooting | 2–11 | Integration | Confirmed issues |
| Rust / C ABI reference | 12–14 | API | API/ABI changes, compiled examples |
| Plugin author guide/template | 14 | API | Plugin changes |
| BRAND | 2 | Release | Brand changes |
| CHANGELOG | 2 onward | Author | Every release |
| RELEASING/support/deprecation | 2; finalized 15 | Release | Process/version policy |

Comments explain why, not what. For example, document an atlas revision invariant only after verifying that a loader can replace an atlas without recreating sprites. Commit subjects: "Fix stale texture handles after scene reload", "Record GPU timings without blocking submission". Changelog examples (not shipped changes): "added a frametime graph to the performance overlay", "fixed cached textures not updating after switching texture packs". Use Keep a Changelog headings and terse human wording; no fictional entries for future work.

## Open research and blockers

Actual GD frame graph, safe replacement points, resource lifetime, hook ordering, bottlenecks and cross-mod behavior are unknown until runtime research. No executable instrumented, no verified benchmarks or mod combinations from the initial research. Exact icon dimension, complete name availability and live top-thirty ranking remain unverified. Consult PR #1 for implementation and CI status. Alternative backend, dynamic linkage, Android/macOS and DLSS/FSR are contingent on feasibility and measured benefit. The approved decisions are in [requirements](requirements.md).
