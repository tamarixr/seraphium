# Validation

## Rust

Use the pinned toolchain from rust-toolchain.toml:

```sh
cargo fmt --all -- --check
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo test --locked --workspace
cargo build --locked --release --workspace
```

The source has no third-party Rust dependencies. The render and UI crates forbid unsafe code. Tests cover percentile equivalence for all 600 window sizes and wraps, large integer sums, invalid flags, sticky quarantine, contention, stale sessions, command ordering, all current key fields, generations, bounds, storage reuse, atomic enqueueing, backend error stages and menu input/layout.

## Native C/Rust boundary

From a Windows developer terminal after the release Rust build, in PowerShell:

```powershell
cmake -S tests/native -B build-native -A x64 "-DSERAPHIUM_RUST_LIBRARY=$((Get-Location).Path)/target/release/seraphium_core.lib"
cmake --build build-native --config Release
ctest --test-dir build-native -C Release --output-on-failure
```

Stop on the first failed command. The C test compiles the real header, links the Rust static library and checks returned layouts, report cadence, status, safety, legacy calls and stale-session rejection. The C++ test exercises the actual FrameClock/DrawScope helpers, including nested scopes and exception unwinding. Checks remain enabled in release mode.

These tests do not compile Geode or simulate its hook chain. The package workflow separately builds against the SDK version in mod.json. End-to-end game behavior requires a local licensed installation; hosted CI cannot prove graphics fidelity or mod compatibility.

## Local results for this update

Rust formatting, warning checks, workspace tests and release libraries were tested with installed rustc 1.100.1, x86_64-pc-windows-msvc. The repository pin remains 1.85.1; that exact toolchain and the Geode SDK were unavailable locally. Windows CI must verify the pinned build. Native tests were compiled with MSVC 19.52 and Windows SDK 10.0.26100.0.

See [implementation status](implementation-status.md) for missing runtime validation and [recorder benchmark](benchmarks/recorder-statistics.md) for the narrow measured optimization. No game FPS, GPU timing or mod matrix result is implied by these checks.
