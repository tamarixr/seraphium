# Game geometry streaming

Seraphium's Rust GL backend now has a game-atlas vertex-upload path. Enable **geometry streaming** in F10 or Geode settings. It is experimental and off by default until in-game compatibility and frame results are qualified. Master-off, safe mode, startup restrictions and unsupported versions disable it at frame boundaries.

The installed GD 2.2091 Cocos atlas renderer uses glBufferSubData to update the same vertex buffer before indexed sprite draws. With the separate Rust sprite renderer off, Seraphium keeps that draw implementation and its hook chain: textures, shaders, attributes, indices, ordering, blend state, dirty-flag handling and draw counters remain Cocos's responsibility. The range path handles uploads from 256 KiB through 64 MiB. A separate complete-buffer path handles payloads from 192000 bytes through 262143 bytes, only when they cover the entire CPU atlas and actual GPU allocation at offset zero. Smaller or partial medium uploads retain the original function.

The native adapter wraps the shared Cocos GLEW upload slot using a Geode-owned patch. A thread-local RAII atlas scope narrows interception to CCTextureAtlas::drawNumberOfQuads. The wrapper validates source identity, atlas bounds, actual bound buffer, storage size and unmapped state. Non-atlas calls, unsupported ranges, foreign upload hooks/slot wrappers and other contexts/threads retain the original path. No game object address crosses into Rust; borrowed vertex bytes are not retained.

Rust maps large ranges with WRITE and INVALIDATE_RANGE. Complete medium buffers use WRITE and INVALIDATE_BUFFER after proving there is no untouched prefix or tail. Both copy all requested bytes and unmap before the original draw continues. Neither uses UNSYNCHRONIZED; previous GPU reads remain the driver's responsibility. There is no vertex/index reordering, frame dropping or physics work.

Initialization fixes an owner thread/context and validates entry points. A context/thread change, registered upload-hook conflict or mapping failure disables the backend until restart. A failed unmap means the driver has invalidated buffer contents: the adapter attempts to rebuild the CPU-authoritative atlas buffer and delegates the pending upload, without replaying a scene. This is best-effort recovery from a driver failure, not a guarantee of recovering a lost GL context. Existing GL errors are not consumed.

Other mods' registered upload hooks are checked when installation/configuration occurs; an already replaced GLEW slot is rejected. Dynamically installed hooks, unregistered code modifications and raw GL interoperability remain open compatibility gates. The patch forwards calls while disabled and is owned by Geode for cleanup.

## Validation and limits

The actual Rust backend passed native GPU tests on RTX 3060 Ti / NVIDIA 621.24 with GL 4.6 compatibility (requested 3.3). Tests compare rendered pixels with the original-style upload, read back a complete buffer after an unaligned partial update to prove prefix/tail preservation, check bindings and unmapped state, and verify a pre-existing GL error survives. Rust preflight tests reject invalid ranges before calling GL. The F10 GPU test exercises the saved geometry preference.

The [paired synthetic benchmark](benchmarks/geometry-streaming.csv) alternates baseline/backend execution over nine trials of 100 upload-plus-point-draw iterations. Its baseline reproduces the game's sub-data upload mechanism; it does not call the installed Cocos atlas object. glFinish brackets each trial, including GPU completion. The Rust timing includes the native buffer-binding/size/mapping checks. It excludes Geode patch/scope dispatch, full game vertex formats, indexed sprite submission and simulation. The workload is intended to expose buffer reuse hazards, not reproduce a level.

| Upload bytes | Allocated buffer | Sub-data + draw, us | Rust + draw, us | Time reduction |
| --- | --- | --- | --- | --- |
| 262144 | 262144 | 141.42 | 71.67 | 49.3% |
| 262144 | 524288 | 125.05 | 70.39 | 43.7% |
| 524288 | 524288 | 210.29 | 137.86 | 34.4% |
| 524288 | 1048576 | 212.97 | 134.81 | 36.7% |
| 2097152 | 2097152 | 1074.43 | 629.66 | 41.4% |
| 2097152 | 4194304 | 1150.50 | 866.51 | 24.7% |

Recorded 2026-12-05 on the local i7-10700K / RTX 3060 Ti machine, Rust 1.100.1, MSVC 19.52. Reproduce with build-native/Release/seraphium_atlas_stream.exe benchmark. With no arguments it runs correctness checks only. Hosts without GL 3.3 return an explicit test skip.

These are synthetic buffer-update/draw results, not Geometry Dash FPS gains. Full licensed-game hook-path testing, levels, transitions, other GPUs/drivers and mod combinations remain required. This is a real game-buffer backend integration, but not a replacement for the complete level renderer. Rust-owned game shaders, material/resource registration and order-preserving draw submission remain later roadmap work.

## Installed-library integration

The same production C++ adapter now passes [installed-Cocos atlas tests](installed-cocos-atlas.md): original indexed quad draws, nonzero offsets, capacity growth, precise pixel/VBO comparison, exact draw counts, guarded forwarding and map/loss recovery. Three paired timing runs reduce isolated native atlas draw/update cost by 40-49% on the local RTX 3060 Ti. This is stronger evidence than the synthetic point test, but still does not qualify Geode hook dispatch, a full game scene or game FPS. No proprietary library is committed; this mode requires the user's own installation.

## Complete medium buffers

The [complete-buffer optimization](complete-atlas-uploads.md) uses the same geometry setting. It covers about 2000-2730 fully allocated sprite quads. Larger updates keep the previous range strategy, which was already faster than the original upload in the earlier tests. The new benchmark compares all three methods with warm-up and no-change controls; it does not add their percentage gains together.
