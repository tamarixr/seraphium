# ADR 0001: Geode integration

Accepted for the initial build.

Use Geode's version-specific bindings and hook chain rather than a second loader. Link a Rust static library to a minimal Windows C++ DLL through a C ABI. A later dynamic library must preserve that boundary and define resource ownership and unloading. Do not copy Bismuth code. No extra hook framework until a verified requirement exists.

Consequences: Windows SDK, MSVC-compatible Rust and Geode SDK are required. No independent loader or alternative graphics backend is implemented yet.
