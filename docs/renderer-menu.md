# Renderer and independent menu contract

## First operational workload

The engine now renders Seraphium's own modal interface. It is a real desktop OpenGL backend, statically linked through the Rust core, using the game's existing context and window backbuffer. This UI workload has no game draw suppression or second presentation path. A separate [opt-in game-sprite adapter](rust-sprite-submission.md) now replaces eligible base draw bodies. F10 opens it from menus/editor/paused levels; opening during active gameplay or an existing mouse press is rejected.

The Rust UI engine owns layout, control state, glyph commands and surfaces. Geode supplies versioned native hooks and settings storage only. The Windows rasterizer uses the installed Segoe UI font to produce a private grayscale coverage atlas; no game font/texture lookup changes and no bundled font license are involved. Current text is English/ASCII with '?' fallback; full Unicode shaping is not implemented.

## GPU path

Require desktop GL 3.3. Load exact Khronos function signatures through WGL with opengl32 fallback. GLSL 330 shaders draw antialiased rounded surfaces and atlas glyphs. A stable repr(C) vertex has position, UV, normalized color and shape parameters. A private VAO/VBO and reusable 32-bit index buffer draw adjacent compatible commands in painter order. Vertex uploads orphan/reuse the same buffer name, with bounded 8,192-quad storage. Current menu surfaces/text fit one batch.

The renderer accepts only its own validated pipeline/font/default-target/uniform state. General game texture registration and arbitrary custom passes are not enabled. Shader logs and initialization failures are bounded and reported locally. Production rendering does not drain glGetError, which could consume another mod's error state.

## Owned state scope

Capture and restore exactly the state changed: program; VAO and array buffer; pixel-unpack buffer; draw framebuffer; active texture and unit-zero 2D texture/sampler; viewport; polygon mode; draw-buffer-zero color mask and blending; scissor enable zero; depth/stencil/cull/rasterizer-discard/primitive-restart/coverage/sample-mask/logic-op enables; clip-distance enables; unpack alignment/row length/skip rows/skip pixels. The old VAO's index and attribute bindings are never edited. Read framebuffer, depth/stencil operations, game uniforms, other texture units, other indexed blend/color state and original swap are left alone.

GL 4 uses indexed blend functions on buffer zero. GL 3.3 has shared blend factors and restores them as such. Core profiles restore polygon mode through FRONT_AND_BACK; separate front/back restoration is only used where the compatibility profile permits it. The native tests caught and fixed this difference.

The current scope assumes ordinary window composition. Transform-feedback capture, externally active conditional rendering, exotic viewport-array configurations and arbitrary injected GL hooks still need interoperability tests. No universal graphics-state compatibility is claimed. This is an experimental alpha; unsupported combinations should use Geode settings/safe mode.

## Lifetime and failure

Initialize only on first opening with a current context. Retain the creating thread/context identity. Validate before submission. On an ownership change or initialization error, close/quarantine instead of retrying every frame. Delete private GL names only on their original current owner context. If that context is not current, do not delete foreign names; old-context resources remain until its destruction. No hot context-recovery implementation yet.

Rust FFI catches unwinding panics and exchanges only integers or fixed-layout values. The host uses nonblocking locks, caches measurement labels every 250 ms and keeps a closed/clean frame on an atomic-only fast path. GPU access is absent while closed. Startup safe mode and unsupported versions always deny opening. A disabled performance master switch still permits the settings UI so it can be re-enabled.

## Input and settings

Use the Geode keyboard/touch/scroll/IME hook chain. Preserve original dispatch when the menu does not own the event. Keep paired captured key/touch releases after close, and continue game-owned keys that were pressed before opening. Block text insertion/deletion behind the modal menu without detaching the game's IME delegate. Multiple touch IDs are bounded; overflow closes the modal before forwarding new events. Focus loss and transitions into active gameplay close it.

Changes return a preference bitmask to the native adapter, which commits only Seraphium's existing settings. Configuration applies at the next outer frame boundary. Turning safe mode on closes the custom menu; Geode settings provide the recovery path. No unimplemented optimization toggle is exposed.

## Evidence and open gates

Native pixel/state tests pass on RTX 3060 Ti / NVIDIA 621.24 for core 3.3, compatibility 4.6 and core 4.0. Real-game overlay/input ordering, mod combinations, latency, whole-instrumentation cost and level rendering remain unvalidated. The backend/UI are implemented; the full game-renderer replacement is not complete.

Sources inspected 2026-12-05: Geode SDK [CCEGLView](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/platform/win32/CCEGLView.h), [keyboard dispatcher](https://github.com/geode-sdk/geode/blob/v6.1.0/loader/include/Geode/cocos/robtop/keyboard_dispatcher/CCKeyboardDispatcher.h), versioned [2.2091 bindings](https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/Cocos2d.bro) (observed blob 1abfb236547a54470e84d9e192da6c1b196f9784), and the [Khronos GL registry](https://registry.khronos.org/OpenGL/index_gl.php). Binding availability is not runtime compatibility evidence. No Bismuth code was used.
