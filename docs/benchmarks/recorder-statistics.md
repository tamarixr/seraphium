# Recorder statistics microbenchmark

Measured 2026-12-05 against the foundation update based on PR #1 commit 1e90f22dee183f561ee5753f0b111e4c149fe8bc. This report belongs to the same commit as the tested implementation. Raw paired measurements: [CSV](recorder-statistics.csv).

## Scope and method

Compare the original full-sort/two-sum statistics kernel with selection and maintained u128 sums. Both use the same fixed 600-sample deterministic pseudorandom input and exact nearest-rank percentiles. Unit tests separately compare every window size and two complete ring wraps against the sorted reference, including large integer values.

Ten alternating old/new pairs, 20,000 calls per method per pair, release mode, black_box inputs/outputs, elapsed monotonic time divided by call count. This is a local CPU microbenchmark with warm data, not a game trace. No formal confidence interval is claimed; only one host and input distribution were measured. The alternatives run in opposite order on successive pairs. The first run is retained in the raw data.

Environment: Windows x64, rustc 1.100.1 (20ddd0171), LLVM 23.1.5, MSVC target. CPU environment identifier: Intel64 Family 6 Model 165 Stepping 5, GenuineIntel. Exact CPU name, power state and background workload were not independently recorded. The pinned release toolchain is 1.85.1 and needs separate CI verification.

Reproduce with the pinned toolchain (local run used +stable because the pin was unavailable):

```sh
cargo test --release --locked -p seraphium-core benchmark_statistics -- --ignored --nocapture
```

## Result

Median per statistics call: sorted reference 3,798 ns; selection 800.5 ns. All ten pairs favor selection. Median elapsed work fell approximately 79% for this kernel. The exact raw values and harness are committed so the result can be repeated or challenged.

This does not measure per-frame running-sum updates, FFI, mutex acquisition, logging, dropped samples or the whole recorder. It establishes no FPS improvement or game performance release qualification. Real-game paired baseline and instrumentation-overhead measurements remain blocked on runtime captures. Negative results from those tests must also be recorded.
