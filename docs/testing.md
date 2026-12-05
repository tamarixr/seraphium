# Validation

## Rust checks

```sh
cargo fmt --all -- --check
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo test --locked --workspace
cargo build --locked --release --workspace
```

Use the pin in rust-toolchain.toml for CI/release qualification. Local development used installed rustc 1.100.1, x86_64-pc-windows-msvc; exact Rust 1.85.1 verification belongs to the Windows workflow. No third-party Rust dependency or redistributed font is added.

Tests cover recorder statistics/lifecycle, exact FFI layouts, atomic queue preflight, painter order, bounded reuse, generations, glyph metrics/fallback/line breaks, rounded geometry and DPI/input state. The Windows font test rasterizes the actual installed font and checks transparent, opaque and antialiased coverage. It does not need a GPU.

## Native integration and GPU tests

After the release Rust build, from a Windows developer terminal:

```powershell
cmake -S tests/native -B build-native -A x64 "-DSERAPHIUM_RUST_LIBRARY=$((Get-Location).Path)/target/release/seraphium_core.lib"
cmake --build build-native --config Release
ctest --test-dir build-native -C Release --output-on-failure
```

Stop on a failed command. Tests remain active in Release:

| Test | Coverage |
| --- | --- |
| seraphium_ffi | Real C/Rust linking, layouts, recording/safety/session calls, menu settings and startup restrictions |
| seraphium_atlas_contract | Shared production adapter, forwarding counts, buffer/range guards and map/loss recovery without a GPU |
| seraphium_atlas_stream | Actual Rust geometry upload backend, partial-byte preservation, real rendered pixels, GL bindings/mapping and existing-error preservation |
| seraphium_ascii_text | Real native/Rust text adapter, FFI bounds and fallback; optional installed-Cocos parity and timing |
| seraphium_frame_clock | Actual native interval/RAII helpers and nested/exception paths |
| seraphium_input_ownership | Captured versus forwarded key releases and multiple touch IDs |
| seraphium_gl_smoke | Hidden native GL 3.3 core window, actual UI pixels/settings/batching/state restoration |
| seraphium_gl_compat | Requests GL 3.3 compatibility; local NVIDIA driver supplied GL 4.6 compatibility |
| seraphium_gl_indexed | GL 4.0 core, including independent draw-buffer-one blend preservation |

GPU tests return 77 when the host lacks the required context; CTest marks them skipped. CI without a suitable driver cannot validate GPU behavior. Local GPU tests passed with RTX 3060 Ti and NVIDIA 621.24, using MSVC 19.52 and Windows SDK 10.0.26100.0.

Each GPU case seeds non-default framebuffer, VAO/array/index/unpack buffers, active texture/sampler, viewport, color mask, blend, depth/cull/scissor and pixel-unpack state. It requires restoration and no GL errors, reads real backbuffer pixels and saves seraphium-menu.bmp in the test working directory for inspection. It also checks no-context failure and restart-only quarantine.

Native tests do not compile Geode or simulate its hook ordering. The package workflow separately compiles the complete adapter. Licensed GD smoke tests and real mod combinations remain required before release; see [compatibility](../COMPATIBILITY.md).

## Installed Cocos text comparison

Run the native ASCII executable with the absolute path to a licensed installed libcocos2d.dll. Without an argument it performs portable adapter checks only; CI has no game binary and does not claim Cocos parity. The executable preloads system XInput to avoid loading the game's Geode proxy into the benchmark host. It checks all ASCII lengths 0..4096, Unicode, invalid UTF-8, null and oversized text, then alternates nine baseline/adapter timing pairs per length. See [reproduction and recorded results](benchmarks/ascii-text.md). No game binary is copied or committed.

## Geometry streaming

The atlas native GPU test compares the actual Rust backend against GL sub-data uploads. It reads back the whole buffer after an unaligned update, compares rasterized point-grid pixels, checks binding/mapped state and leaves a pending GL error untouched. No-argument execution runs correctness checks; the benchmark argument adds nine paired alternating upload-plus-draw trials including completion. All four native GPU cases explicitly skip without an adequate driver. [Recorded data and scope](geometry-streaming.md) separate synthetic results from untested game dispatch, levels and mod combinations.

The optional [installed-Cocos atlas mode](installed-cocos-atlas.md) calls the real factory, quad updates and indexed draws against the same production adapter. It validates complete VBO bytes, pixels, resize, offsets, recovery and original draw counts. It requires the user's licensed library and is not reported as a hosted CI pass. A separate CPU contract test covers the shared native adapter on CI.

## Complete medium-buffer path

The CPU adapter test covers range versus whole-storage flags, actual-storage mismatches, offset/prefix rejection and loss recovery. The GPU test replaces a complete buffer and checks all bytes, unchanged size/static usage/binding, unmapped state and preservation of an existing GL error. Installed-Cocos mode also checks the dynamic atlas usage, pixel and byte parity of complete medium buffers and rejection of partial small draws. Its three-way timing rotates vanilla, previous-policy and new-policy order, warms each method and records individual paired trials. See [policy and reproducibility](complete-atlas-uploads.md).

## Game submission and remaps

The new game-sprite native GPU test is registered in CTest, with explicit return-77 skips on hosts without the required desktop compatibility context. It checks textured color/alpha, partial/clean data, blend/scissor/depth, cache eviction/lifetimes, descriptor rejection, single-sprite output and existing GL error preservation. The installed-Cocos command also compares full Rust atlas submission for three capacities and offset/resize cases. It includes a three-way warmed original/previous/new draw benchmark. These tests run outside GeometryDash.exe and Geode.

`seraphium_trigger_remaps` runs the production compaction helper against 10,000 seeded reference chains, bounds/sentinel cases and object eligibility, followed by warmed paired CPU trials with a no-empty control. It does not exercise the game scheduler or establish whole-level determinism. The new F10 rows are exercised by all three native menu GPU profile cases. Local suite size is 33 Rust tests and 12 native cases; the legacy isolated recorder benchmark remains ignored. Actual hosted results must separately report GPU skips.

Contracts, reproduction/methodology and raw results: [sprites](rust-sprite-submission.md), [remaps](trigger-remaps.md). Do not report the experimental renderer as complete level-renderer replacement or convert microbenchmark ratios into game FPS.

The production atlas identity registry also has a native CPU test for deletion before pointer/name reuse, EBO lifetime, resize invalidation, bounded eviction and monotonic IDs across clear/re-enable. No CCNode-only Geode fields are used on texture atlases.
