# Rust game sprite submission

The `Rust sprite renderer` setting replaces eligible `CCTextureAtlas::drawNumberOfQuads(count,start)` and base `CCSprite::draw` submission with `seraphium-gl::sprites`. This is actual game geometry, separate from Seraphium's menu. Both new settings are saved and available in F10 and Geode. They remain off by default.

## Boundary and coverage

Rust owns atlas upload selection, cached vertex-array layouts and indexed submission. It directly submits individual packed sprite quads as triangle strips. C++ reads Geode's version-specific fields and performs the game's existing texture, shader/uniform, blend and attribute-enable setup. Native nodes, traversal, transforms, visibility, color propagation and texture/shader ownership stay with the game. Particle simulation, trigger scheduling, physics, input, audio and presentation are unchanged. Custom draw overrides which do not call these base methods are outside this adapter.

Each supported call submits immediately at its existing position. There is no sorting, deferred callback queue, cross-frame snapshot, added frame of latency or scene replay. Transparent ordering, existing shader programs/uniforms, texture bindings, scissors, stencil/depth and render targets remain in control of the caller. Shader-trigger scenes, texture packs and real mod combinations still require game testing; preserving their inputs is not proof of compatibility.

## Atlas resources

The adapter borrows the original CPU quads and VBO/EBO; it never replaces or deletes the game's buffers. A bounded 64-entry native identity registry assigns monotonic resource IDs; it never dereferences a retained atlas token. Rust keeps at most 64 private VAOs, with bounded direct-mapped eviction. Keys include the lifetime ID, buffer names and capacity. Cache misses validate actual vertex/index storage and mapping state before drawing. Cached entries require the native lifetime contract: invalidate before public init/resize and before observed GLEW buffer deletion. A Geode-owned DeleteBuffers slot observer releases matching VAOs before the original deletion runs, so deleted buffers are not retained through cached VAO references. Foreign slot ownership rejects initialization. Disabling releases private VAOs on the owning context. A context/thread change quarantines the backend; old resources are not deleted on a foreign context.

Dirty uploads use the existing complete-medium/range policy, or original sub-data for smaller ranges. Clean draws issue no upload. Partial uploads preserve untouched bytes. Successful calls preserve game buffer identity/content, clear the original dirty flag and increment the original draw counter once. Original fallback runs before any draw if the descriptor/context/storage is rejected. Mapping failures use sub-data recovery and quarantine; lost contents rebuild from the authoritative CPU atlas before drawing. A submitted draw is never followed by original draw replay.

VAO attributes are configured once per cached resource instead of on every draw. The caller's VAO is restored; its attribute pointers are not rewritten. ARRAY_BUFFER and ELEMENT_ARRAY_BUFFER exit bindings are zero, as at the original Cocos boundary. Programs, textures, uniforms, blending, framebuffer, depth/stencil, scissor and existing GL errors are not rewritten by the Rust executor. Native Cocos setup still has its original intended effects.

Atlas capacity is limited to 16,384 quads, matching a non-wrapping 16-bit index range. Oversize, malformed or unsupported operations retain Cocos. The backend requires a desktop GL 3.3+ compatibility context. The separate menu renderer still supports its existing core-profile cases.

## Individual sprites

The initial private 96-byte VBO experiment regressed badly: one exploratory run measured about 3.14 us versus 0.47 us for client-array submission. It was rejected. Rust instead performs the original three packed attribute descriptions and immediate triangle-strip draw, without per-sprite allocation, uploads or state queries. ARRAY_BUFFER must be zero, as required at the original Cocos client-array boundary. The native sprite's readable quad survives the call; Rust stores no CPU quad pointer. This migration alone is not claimed as a performance gain.

## Hook ownership and safety

Geode owns all hooks. Master/safe/startup/version restrictions apply. Detected competing atlas/sprite draw hooks, relevant Cocos state hooks, raw GL hooks or GLEW slot replacements disable the replacement. Seraphium's own existing upload slot is recognized. With a conflict, the original hook chain remains active. Checks occur at initialization/configuration boundaries; unregistered or late-installed native hooks remain a limitation. An optimized original draw implementation is replaced, not additionally called; the original path runs when unavailable or disabled. This revises the upload-only ADR's call-through rule only for the two verified submission boundaries.

## Evidence and limits

`seraphium_game_sprites` compares textured color/alpha output with a Cocos-style reference and checks offsets, clean/dirty data, additive blending, scissor/depth, bounds rejection, GL errors and 130 resource IDs across cache evictions. The optional installed-library host compares the actual Cocos atlas factory/update/draw implementation with Rust for 512/2048/4096 quads, full/offset draws and resize, with exact pixels and full VBO bytes, dirty-state and counter checks. It does not run Geode's hook dispatch.

Two warmed three-way installed-library runs compare original Cocos, the previous upload-only backend and the Rust draw backend. Nine rotating trials per mode, 128 warmup draws, 1000 measured draws, changing the first quad in dirty cases, and glFinish around each timed block. The host uses a constant-color shader, the repository logo and synthetic quads. Separate textured synthetic GPU and single-quad trials are retained too. See [raw trials](benchmarks/rust-sprite-trials.csv) and [summary](benchmarks/rust-sprite-summary.csv). Do not combine old upload percentages with this migration or treat isolated throughput as game FPS. Small differences from the previous backend remain unqualified when noisy.

This completes the adapter for eligible base atlas and single-sprite draw submission. It does not complete a replacement for all Cocos scene traversal, transform generation, game shaders, custom node draws or the entire level renderer. Full Geometry Dash frame/FPS measurements, gameplay visual sequences, mod callbacks/overlays, texture reload and multi-vendor qualification remain open gates.

### Interpretation of the recorded runs

For installed Cocos's 4096-quad workload, the paired new/previous median ratios are 1.015 and 1.038 for clean draws, and 0.975 and 1.021 for dirty draws. These do not establish an additional performance gain over the existing upload-only backend. The migration remains an experimental ownership/layout foundation. The synthetic dirty-path improvement versus plain sub-data largely reflects the earlier upload optimization; it is not an independent extra gain. Synthetic clean/single cases vary across runs and are not accepted as a general speedup. Negative controls are retained rather than averaged away.

Local reference: RTX 3060 Ti / NVIDIA 621.24, i7-10700K, Rust 1.100.1, MSVC 19.52, desktop GL compatibility 4.6 returned for a requested 3.3 context. Installed binaries were read-only: GeometryDash.exe SHA-256 `4eee06d5c2e2213b4ba2b1f6233dd426bbdd0e9b29d7c375e499516b6f8f69d5`; libcocos2d.dll SHA-256 `79c2f6567e5851225520803f460c6c5f6f49a2eac9afb8f3bd88d4c5697bef4e`. No proprietary binary is committed.
