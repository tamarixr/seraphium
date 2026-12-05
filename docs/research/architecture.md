# Architecture research and decisions

## Integration decision matrix

Scores 1–5, 5 favorable. Engineering assessment, not benchmark data.

| Criterion | Weight | A: Geode + Rust C ABI | B: independent Rust loader | C: Geode + separate hot-path hooks |
| --- | --- | --- | --- | --- |
| Geode compatibility | 25% | 5 | 1 | 3 |
| GD update resilience | 15% | 5 | 2 | 3 |
| Build complexity | 10% | 3 | 3 | 2 |
| CI | 5% | 4 | 3 | 3 |
| Index distribution | 15% | 5 | 1 | 4 |
| FFI crash safety | 10% | 4 | 3 | 3 |
| Debugging | 10% | 4 | 3 | 3 |
| Maintenance | 10% | 4 | 1 | 2 |
| Weighted result | 100% | 4.45 | 1.85 | 2.95 |

Choose A. Use Geode-generated C++ bindings, loader, event integration and hook chain. Initially Rust staticlib linked into the Geode DLL; eventually a dynamically linked Rust core with explicit ABI versioning, ownership, unload and error semantics. No independent hook framework unless justified by verified constraints. Standalone loading would lose established Geode dependency and hook coordination.

## Integration and tooling

| Area | Candidate or decision |
| --- | --- |
| Target | x86_64-pc-windows-msvc; Windows 10/11 |
| Rust | Edition 2024; initial MSRV 1.85, pinned toolchain (raise if required) |
| C++ | Minimal Geode-compatible toolchain |
| Build | Cargo, CMake, Ninja, GitHub Actions |
| ABI | Versioned C ABI, cbindgen candidate for headers |
| GL | Generated bindings or glow pending prototype |
| Config | serde, TOML; versioned schema |
| Logging | tracing candidate; local logs |
| Error handling | thiserror candidate |
| Jobs | Bounded Rayon pool initially |
| Benchmarks | Criterion for isolated algorithms; real-game harness separately |
| Testing | unit/property tests, Loom, Miri where applicable, cargo-fuzz, sanitizers |
| Profilers | Tracy, RenderDoc, Nsight; PIX only for applicable Direct3D paths |

Pin dependency versions, check licenses and MSRV before adopting. No empty crates or dependencies simply to match the plan.

C++ owns Geode entry, generated game bindings, registration, game object access, event integration, original call-through, resource lifetime adapters and exceptions. Rust owns algorithms, render commands, backend, scheduler, UI, assets, configuration, diagnostics and compatibility decisions.

## FFI and unsafe code

Only fixed-width integers, explicitly sized repr(C) structs, opaque handles and pointer/length pairs cross the C boundary. No native Rust references, String, Vec, trait objects, Rust enum layout or C++ STL containers. Use generation-checked handles and explicit ownership. Allocation and deallocation use the same allocator. Pin calling convention, validate size/alignment on both sides. Game pointers stay on their owning thread; do not infer object layout in Rust.

Catch applicable Rust panics at FFI boundaries with an unwind-capable build, catch C++ exceptions before Rust, disable affected feature on failure. This does not catch access violations or arbitrary memory corruption. Unsafe blocks are isolated and document pointer validity, lifetime, alignment, aliasing and thread invariants. Test pure components with Miri, synchronization with Loom, parsers with fuzzing.

Use Geode version-specific bindings initially. A development-time signature resolver may assist future updates but must reject ambiguous signatures; no speculative production offsets. Every hook declares game version, expected module, associated feature and failure policy.

## Workspace design

```text
seraphium/
  Cargo.toml, Cargo.lock, rust-toolchain.toml
  CMakeLists.txt, mod.json, logo.png, about.md
  README.md, ARCHITECTURE.md, COMPATIBILITY.md
  CONTRIBUTING.md, SECURITY.md, CHANGELOG.md, RELEASING.md
  LICENSE-MIT, LICENSE-APACHE
  crates/
    seraphium-core      runtime, lifecycle, feature coordination
    seraphium-render    graphics-independent commands and batching
    seraphium-gl        OpenGL execution, private GPU resources
    seraphium-hooks     hook contracts and adapters
    seraphium-ffi       C ABI, validation
    seraphium-config    settings, profiles, migration
    seraphium-compat    capabilities and conflict rules
    seraphium-api       versioned external contracts
    seraphium-diag      profiler, logs, local reports
    seraphium-ui        layout, controls, text and animation
    seraphium-assets    decode, caches, resource lifetime
    seraphium-jobs      worker scheduling
    seraphium-io        files, cache persistence, backups
    seraphium-bench     benchmark and comparison
  geode/
    include/seraphium.h
    src/{entry,lifecycle,bindings,render_bridge,settings_bridge,compat_bridge}.cpp
  assets/{branding,fonts,shaders,ui}/
  compatibility/{schema.json,rules/}
  tests/{ffi,rendering,compatibility,determinism,fault_injection,fixtures}/
  fuzz/
  benchmarks/{workloads,baseline,reports}/
  docs/{adr,research,api,guides,benchmarks}/
  tools/xtask/
  .github/{workflows,ISSUE_TEMPLATE}/
```

Start with implemented core, FFI, config, compatibility and diagnostics modules; split when boundaries are real. PR #1 starts smaller. Dependency graph:

```mermaid
flowchart TD
    G[Geometry Dash] --> GE[Geode SDK]
    GE --> SH[Minimal C++ shim]
    SH --> FFI[seraphium-ffi]
    FFI --> CORE[seraphium-core]
    CORE --> CONF[seraphium-config]
    CORE --> COMP[seraphium-compat]
    CORE --> DIAG[seraphium-diag]
    CORE --> R[seraphium-render]
    CORE --> UI[seraphium-ui]
    CORE --> IO[seraphium-io]
    CORE --> JOB[seraphium-jobs]
    UI --> R
    R --> GL[seraphium-gl]
    R --> A[seraphium-assets]
    A --> JOB
    A --> IO
    GL --> CTX[Game-owned GL context]
```

Avoid cycles and dependencies on the complete application runtime from lower-level crates.

## Hook and resource contracts

Check feature eligibility, call the original hook chain when disabled; otherwise perform permitted preparation, call through, perform permitted postprocessing and restore owned graphics state. Replacing low-level draw submission is only acceptable if a verified boundary preserves other hooks and callbacks. Do not simply suppress an original function or replay a partially drawn scene.

| Resource | Owner / permission |
| --- | --- |
| Game nodes, textures, shaders | Game or other mod; scoped borrow/observe, never delete or reparent |
| Seraphium buffers/shaders | Seraphium; explicit create/update/destroy |
| Framebuffer | Game or designated owner; bounded access |
| Game saves | User/game; validated reads/writes only |
| Private caches and worker snapshots | Seraphium; bounded budgets and exclusive/immutable ownership |
| Third-party pass resources | Provider; access through API contract |

Feature states: unavailable, disabled, eligible, initializing, active, quarantined, vanilla fallback. Transitions at safe boundaries; no repeated failed initialization every frame.

Configuration precedence: mandatory restrictions; kill switch/safe mode; hardware capability; explicit user settings; explicitly accepted per-level profile; hardware recommendation; defaults. Invalid files preserved and safe defaults loaded. Atomic configuration writes. Initial schema example:

```toml
schema_version = 1
[general]
enabled = true
safe_mode = false
[render]
visibility_cache = false
transform_cache = false
state_cache = false
batching = false
experimental_backend = false
[diagnostics]
overlay = false
record_frametimes = false
local_crash_reports = true
[compatibility]
automatic_mitigation = true
conservative_mode = true
[privacy]
automatic_uploads = false
update_checks = false
```

This is proposed, not the current alpha configuration. Only display working features in release settings.

## Renderer migration

1. Profile and optimize existing GL rendering.
2. Rust-controlled batching and GPU resource management.
3. Graphics-independent command system with explicit ordering.
4. Custom Rust OpenGL backend.
5. Prototype and measure alternative graphics APIs.
6. Establish interop with remaining game draw paths.
7. Migrate supported operations gradually.
8. Replace OpenGL only when performance, fidelity and compatibility are proven.

| Backend | Benefits | Costs / decision |
| --- | --- | --- |
| Existing GL | Direct resource and presentation interop | Shared state, legacy behavior; initial choice |
| Separate modern GL context | More controlled feature set | Context sharing and resource ownership; research |
| wgpu | Rust abstractions, multiple backends | Existing-context interop; standalone prototype |
| D3D11 | Mature Windows API | GL/D3D resource sharing, overlay and presentation; later |
| D3D12 | Explicit queues and memory | Synchronization and integration costs; deferred |
| Vulkan | Explicit submission and memory control | Complex interoperability; only if faster |

A new API does not inherently solve scene traversal or driver overhead. Benchmark render command prep and actual GPU work first.

Scene adapter reads immutable snapshots; resource registry tracks textures/programs/buffers; command builder produces ordered queues with barriers. Backend executes owned scopes into the game framebuffer and leaves presentation intact. Unsupported commands use original rendering at verified boundaries. Track state for programs, framebuffers, viewport, scissor, active texture, buffers/VAO, blend, depth/stencil, color masks and pixel-store. Invalidate caches across external draw callbacks; don't query every GL state for each sprite.

Batch only adjacent compatible commands initially. BatchKey includes pipeline, texture, sampler, blend, render target, scissor, stencil, uniform set and any further observed dependency. For A A B A A C C, produce A×2 B A×2 C×2, not A×4 B C×2. Flush on external callbacks, targets, readbacks, clipping or state changes. Persistent mappings require capability checks and fences; retain streamed/orphaned fallbacks. Never overwrite GPU memory in flight.

## Threading

Game update -> owning-thread snapshot -> bounded Rust worker jobs -> prepare private data -> context-owner upload/draw -> present. GL owner may be the game thread. No worker access to live game nodes or GL context. Same-frame parallel preparation first; cross-frame pipelining can add stale visuals or latency and must be restricted to immutable work until proven equivalent. Leave CPU headroom, especially on four-core machines. Retain single-threaded fallback.

## Custom menu

Approved direction: independent Rust UI engine, no dependency on Geode's UI framework. Geode is only an integration adapter. Temporary native settings in the first alpha are not the final UI. Evaluate immediate mode for internal debug tools versus retained mode for the product; retained is the recommended long-term architecture. Support GPU-rendered animations/transitions, layout measurement, clipping, scroll, rounded surfaces, shadows and optional blur, focus, keyboard/controller/mouse, tooltips, DPI/ultrawide, virtualized lists, custom fonts, themes, reusable components and detachable diagnostics. Do not replace the game UI tree.

Proposed navigation: Overview, Performance, Graphics, Display, Textures, Memory, Quality of life, Profiler, Compatibility, Settings. Overview displays measured FPS and frametime graph, CPU/GPU timings where available, draw count, private texture memory, backend and mitigation status. Use monochrome, restrained motion. No sample numbers presented as live readings. Text: preserve bitmap fonts by default; evaluate SDF/MSDF, glyph atlas, Unicode shaping and fallback with cosmic-text, rustybuzz, fontdue or swash through measured prototypes. New fonts start in Seraphium's own interface.

## ADR register

0001 Rust/Geode; 0002 ABI and ownership; 0003 workspace; 0004 errors and unsafe; 0005 config/logging; 0006 version-gated hooks; 0007 license/distribution; 0008 name/brand (Phase 0). 0009 compatibility contract (2); 0010 transform caching (3); 0011 batching/order (4); 0012 backend (5); 0013 UI/text and 0014 assets (6); 0015 threading (7); 0016 memory, 0017 audio, 0018 save, 0019 network (8); 0020 API (12–14). Record context, options, decision, consequences and reconsideration conditions before implementation.
