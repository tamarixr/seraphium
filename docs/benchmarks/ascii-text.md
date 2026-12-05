# ASCII text conversion

Recorded 2026-12-05 on the local Windows x64 machine, Intel Core i7-10700K, MSVC 19.52, release UCRT and Rust 1.100.1. CI separately qualifies the pinned Rust 1.85.1 toolchain. This is the first game-library optimization measurement, not an FPS result.

The baseline calls the exported cc_utf8_to_utf16 in the user's licensed installed libcocos2d.dll. The candidate calls the exact native adapter linked into Seraphium: bounded string scan, Rust ASCII validation, native allocation and Rust SSE2 widening. Both return independent, NUL-terminated UTF-16 buffers that are freed after every call. No cached output or changing label semantics.

The candidate removes the temporary string copy/general UTF-8 conversion for ASCII. Non-ASCII is rejected before output allocation and uses Cocos unchanged. All ASCII lengths 0..4096, all nonzero ASCII byte values, empty strings, selected Unicode/supplementary/invalid UTF-8 cases, null and 4097-byte fallback passed direct parity checks, including reported lengths. This checks code units and ownership, not actual glyph appearance.

| ASCII bytes | Cocos ns/call | Rust adapter ns/call | Conversion speedup |
| --- | --- | --- | --- |
| 6 | 63.4 | 47.7 | 1.33x |
| 24 | 147.1 | 56.7 | 2.59x |
| 128 | 373.8 | 64.3 | 5.81x |
| 1024 | 2392.3 | 136.3 | 17.55x |

Nine paired trials per length, 20,000 calls per implementation per trial, alternating execution order. Each column is its median. Text consists of repeated ASCII digit 7; short counters benefit less than long strings. The benchmark consumes returned data to prevent dead-code elimination. No timing threshold is enforced on shared CI runners. See [CSV](ascii-text.csv).

These numbers exclude Geode/Tulip dispatch, complete label updates, glyph layout, draw submission, simulation and presentation. End-to-end gains, Unicode overhead and compatibility with the user's full mod set are not measured. They must be checked in-game before a stable release; the adapter benchmark alone cannot establish that very short label updates benefit after hook overhead. The independent menu adds no work when closed. Frame recording remains off by default.

Reproduce after building the release Rust library and native tests:

```powershell
.\build-native\Release\seraphium_ascii_text.exe 'C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\libcocos2d.dll'
```

Use the path to your own installation. The executable preloads System32 XInput instead of the game-directory Geode proxy. It loads the library with explicit dependency search flags; it does not launch or modify the game. With no DLL argument, the CI test exercises the adapter and FFI bounds only. No proprietary game code or binaries are redistributed.

Measured Cocos DLL SHA-256: 79c2f6567e5851225520803f460c6c5f6f49a2eac9afb8f3bd88d4c5697bef4e.
