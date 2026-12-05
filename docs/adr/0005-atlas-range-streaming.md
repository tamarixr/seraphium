# Atlas range streaming

Status: implemented, opt-in alpha; full game qualification pending.

Move actual Cocos atlas vertex uploads through the Rust GL backend while keeping indexed draws and other mods' atlas callbacks. Do not add a second batching layer to an already batched renderer.

Use transient mapped writes with INVALIDATE_RANGE for large ranges. Reject whole-buffer orphaning as a general partial-update strategy: it can destroy untouched data. Never use unsynchronized mapping, persistent mappings without fences, transparent sorting or dirty-flag suppression. Keep the existing buffer identities and CPU data authoritative.

Scope interception to an atlas draw through thread-local RAII. Geode owns the GLEW-slot patch; unsupported/non-atlas calls forward to the saved original entry point. Validate buffer identity, bounds, storage, mapping and ownership before touching GL. Keep small uploads original because exploratory timings did not establish a benefit. Runtime conflicts/failures quarantine until restart.

Native pixels, complete buffer readback and paired GPU timings support this implementation. Those tests do not qualify the entire game/mod path, so expose a working opt-in control and make no game FPS claim. Keep renderer replacement and cross-driver regression gates open.

ADR [0006](0006-complete-medium-atlas-uploads.md) later adds a measured complete-medium-buffer exception. Partial updates retain this decision's preservation contract.
