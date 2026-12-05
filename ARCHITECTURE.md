# Architecture

Geode owns version-specific integration and the hook chain. Rust owns runtime state, commands, the OpenGL backend, text preparation and menu behavior. The Rust static library now links the render, GL and UI crates into the game DLL. No game object pointer crosses the C boundary; the text adapter borrows bounded byte buffers only.

## Recorder

The outer CCDirector::drawScene hook applies pending settings before the original call and records after it returns. Every invocation calls the original exactly once. A thread-local RAII guard excludes duplicate nested timing and resets during C++ exception unwinding. Exceptions from the original are not swallowed or replayed.

Settings events mark pending configuration. The next outer frame boundary applies it. Shift and the environment flag latch startup safe mode. Sessions reject stale reports and intervals crossing configuration changes. Configuration remains an owner-thread operation.

A fixed 600-sample ring, u128 running sums and selection produce exact nearest-rank percentiles. try_lock avoids waiting, counts contended samples and quarantines poisoned state. Panics are contained at FFI boundaries; process corruption is not recoverable. The p99.9 maximum shortcut is protected by a compile-time window bound. Whole-recorder and disabled-mode overhead still need game measurement.

## Private command system

seraphium-render forbids unsafe code. It preallocates bounded quad/batch storage, reuses it each frame and validates finite geometry and context generations. Resource IDs still need actual backend validation; a matching generation alone does not establish a live resource.

Only adjacent identical pipeline, texture, sampler, blend, target, scissor, stencil and uniform state merges. No transparent sorting. Multi-quad enqueueing validates before modifying the queue. Barrier prevents merging but does not execute external callbacks; a future game adapter must submit pending commands before such callbacks.

All batches are preflighted before submission. A rejected preflight submits nothing; a failed submission can already have side effects and must never trigger whole-scene replay. Vertex/quad layouts are repr(C) with tested byte offsets. Rounded-surface parameters and glyph UVs share the same ordered vertex format.

## OpenGL backend

seraphium-gl owns shader compilation/linking, the font texture, VAO, streamed/orphaned VBO and reusable index buffer. GL function pointers are loaded for the current desktop context. The first menu opening initializes resources; closing it performs no rendering. A context or render-owner-thread change closes/quarantines the menu until restart.

The backend draws private geometry into the existing window backbuffer before the original CCEGLView::swapBuffers. This UI workload does not replace swap, game geometry or game textures; the separate game-sprite adapter is described below. GL state capture/restoration covers the bindings, enables and pixel-unpack state it mutates. Indexed draw-buffer state is kept separate when supported. Core profiles use the legal combined polygon-mode operation. See the [complete contract](docs/renderer-menu.md).

Resources are deleted only with their original context current on their owner thread. If a foreign context is current, names are not deleted/reused there; abandoned old-context resources are left to that context's destruction. Context recreation/hot backend recovery is not implemented.

## Independent menu and native adapter

seraphium-ui depends only on seraphium-render. It owns layout, focus, hit tests, semantic controls, rounded surfaces and text commands. It creates no Geode UI nodes. The Windows font rasterizer uses an installed Segoe UI face through GDI, copies glyph coverage into a private atlas and releases GDI objects. No font files are bundled or redistributed.

The Rust host synchronizes actual preferences, caches measured labels and returns changed-setting bits through fixed-layout C values. The C++ adapter commits those changes with Geode's settings API. Startup safe mode, unsupported versions and safe mode override menu availability.

Keyboard, touch, scroll and IME adapters preserve original calls when not owned by the modal menu. Per-key and per-touch ownership preserves paired releases even after close. Keys already forwarded before opening continue to the game. IME text/deletion is blocked while the menu owns focus, without detaching the game's text delegate. Active gameplay blocks opening and closes the menu on transition; focus loss also closes it.

Input adapters use Geode hooks, not an independent hook framework. Actual cross-mod ordering remains unverified. Full level rendering, Vulkan, dynamic core linkage and public API stabilization remain later milestones behind measurements and compatibility tests.

## ASCII text conversion

The native adapter hooks the exported Cocos cc_utf8_to_utf16 function once, leaving bitmap-label virtual methods and glyph construction unchanged. An atomic feature switch is independent of frame recording. Settings/first-frame checks gate GD 2.2091, master, safe mode, startup restrictions and the feature preference, and latch fallback if another Geode mod owns a hook at the same address.

The shim bounds the C-string scan at 4,097 bytes, validates ASCII before allocating, then gives Rust a disjoint borrowed input and caller-owned UTF-16 output. SSE2 widens 16 bytes at a time; a scalar tail and NUL terminator preserve Cocos's output/size contract. Native malloc/free stay in the shared release UCRT; no Rust allocation is returned to Cocos. Non-ASCII, oversize, null or failed output preparation delegates exactly once to the original hook chain. No game state, string ownership or callbacks are cached or skipped.

This optimizes a pure text helper, including bitmap-label updates, without adding a second label hook. Runtime hook dispatch and whole-label costs remain outside the native conversion benchmark. Late unregistered or dynamically installed third-party hooks remain a compatibility limitation.

## Game atlas streaming

The Rust GL crate owns transient large-range upload/copy/unmap. The core exposes a thin C boundary. A Geode atlas draw scope and owned GLEW-slot patch validate current source, buffer identity/storage/mapping, context and thread; only eligible original upload calls route through Rust. With the separate sprite replacement off or unavailable, the draw method calls the original exactly once. Original dirty flags, shaders, textures, attributes, indices and ordering are not rewritten. Unsupported/small/non-atlas calls forward. This is a game geometry-upload backend, distinct from the private UI renderer; it does not replace full game submission. See [scope and failure contract](docs/geometry-streaming.md).

The native range-validation/forwarding/loss-rebuild contract lives in atlas_upload.h and is shared verbatim by the Geode shim, CPU fault tests and optional installed-Cocos test host. The game wrapper retains Geode ownership, settings, thread/context and callback scope. The standalone host deliberately does not claim to validate those game-only layers.

Complete medium atlas buffers now use a separate Rust whole-storage entry point. The shared native adapter proves offset zero and exact payload/CPU-capacity/GPU-storage equality before permitting INVALIDATE_BUFFER. Partial medium cases forward before GL queries; large ranges retain INVALIDATE_RANGE. Both methods keep the driver responsible for hazards and preserve buffer identity, size and usage. See [policy and evidence](docs/complete-atlas-uploads.md).

## Game draw replacement

The Rust GL crate now also owns eligible Cocos atlas and base-sprite submission, through a separate opt-in adapter. It caches up to 64 private VAOs by lifetime ID/buffer names/capacity and uses the original game VBO/EBO. A bounded native identity registry forgets cached resources before observed GLEW buffer deletion; public init/resize hooks invalidate reused atlases. Dirty content and draw counts stay compatible with original fallback. Single sprites use immediate packed client-array submission after a private VBO prototype regressed. Existing Cocos shader/uniform/texture/blend setup and scene/transform preparation remain native. Conflicting hooks/slots retain the original implementation. See [ADR 0007](docs/adr/0007-sprite-submission-and-remaps.md) and [contract](docs/rust-sprite-submission.md).

Trigger-remap pruning forwards through the original applyRemap operation with an ordered compact key vector only for inspected trigger types and an empty first table. No scheduling or gameplay update is skipped. See [invariants](docs/trigger-remaps.md).
