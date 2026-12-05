# Complete medium atlas uploads

The geometry-streaming setting now selects a second measured upload method. It extends optimization to a class of medium batches that the previous implementation forwarded to Cocos. It shares the existing opt-in control, version/master/safe-mode gates, ownership checks and failure quarantine.

| Payload and ownership | Method |
| --- | --- |
| Below 192000 bytes | Original Cocos upload |
| 192000 through 262143 bytes, offset zero, entire CPU atlas and actual GPU allocation | Rust WRITE + INVALIDATE_BUFFER |
| Partial medium buffer, nonzero offset or unequal allocation sizes | Original upload, without GL queries when CPU metadata already rejects the case |
| 256 KiB through 64 MiB | Existing Rust WRITE + INVALIDATE_RANGE path |
| Unsupported source, target, binding, mapping or owner | Original upload |

Cocos stores 96 bytes per sprite quad, so the new complete-medium window covers 2000 through 2730 quads. Whole-buffer invalidation is permitted only after the actual storage-size query proves there is no untouched prefix or tail. The driver manages queued GPU readers. No unsynchronized access, explicit per-frame buffer allocation or draw replay is introduced.

Both paths borrow the native bytes, copy them through Rust and unmap before the original indexed draw continues. Buffer identity, size and usage hints are preserved. No new per-feature menu switch is needed. A map/unmap failure retains the existing fallback/rebuild and restart quarantine behavior.

## Evidence

Local validation uses i7-10700K, RTX 3060 Ti, NVIDIA 621.24, compatibility GL 4.6 (requested 3.3), Rust 1.100.1 and MSVC 19.52. Hosted CI separately qualifies Rust 1.85.1.

The installed-Cocos test uses its actual atlas factory, quad updates and indexed draws. For each size, it compares original and adapted pixels and every VBO byte, requires nonempty output, and checks unchanged allocation size and dynamic usage. It also checks partial prefix/offset forwarding after the complete-buffer cases. The native GPU test additionally checks complete-buffer copies with static usage and a pre-existing GL error. CPU contract tests verify both map flags, early rejection, actual-storage mismatch, failure and full loss recovery. These extend the existing 41 local tests rather than inflating the test count for each input row.

The timing rotates three methods across nine trials: original Cocos, the previous geometry policy, and the new policy. Each method warms with 128 draws before timing 1000 draw/update iterations, with GPU completion included. The first quad changes slightly each iteration. Every measured adapted upload must use the expected path, with no silent fallback. The host uses procedural quad positions and a constant-color shader, not a game level or its material shader. Geode patch/hook dispatch and full scene traversal are outside these timings.

Two recorded runs gave these median per-update/draw costs for the newly optimized classes:

| Complete quads | Previous policy, us | New policy, us | Median paired time reduction | Faster pairs |
| --- | --- | --- | --- | --- |
| 2000 | 64.24-65.39 | 36.33-37.52 | 42.9-43.2% | 18/18 |
| 2048 | 67.14-68.34 | 37.71-38.33 | 42.4-43.6% | 18/18 |
| 2560 | 83.86-90.00 | 45.88-48.59 | 44.5-45.7% | 18/18 |

Percentage reductions use the median of paired new/previous ratios, not the ratio of independently calculated medians. [Every recorded trial](benchmarks/complete-atlas-trials.csv) and [the summary](benchmarks/complete-atlas-summary.csv) include the control cases as well. Forwarded 512/1024-quad cases and the retained 4096/8192-quad range path are no-change controls; their timing differences are not claimed as improvements. Short exploratory tests were noisy, which motivated longer warmed trials and the conservative cutoff. Whole-buffer mapping for larger buffers did not establish a reliable benefit over the previous range method, so it was not selected there.

These are isolated atlas workload results on one GPU/driver. They cannot establish a full-game FPS gain, the frequency of eligible complete batches in a level, or performance on another GPU. The improvement is not added to the earlier large-range percentage: the methods cover different upload cases. Geometry streaming remains off by default pending full game/mod qualification.

Reproduce the correctness checks and three-way timing with the existing licensed-library mode:

```powershell
.\build-native\Release\seraphium_atlas_stream.exe cocos 'C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\libcocos2d.dll' "$PWD\logo.png"
```

The test host does not launch or modify the game. CI runs CPU contracts and the GPU correctness cases available on its host; it never claims installed-Cocos results without the licensed library.
