# Architecture

Geode owns the game integration and hook chain. The Rust static library owns runtime state and frame statistics. The C boundary uses fixed-width integers and a C-layout return struct. No game pointer enters Rust. Panic containment disables recording; it cannot recover process corruption.

```text
Geometry Dash -> Geode -> CCDirector::drawScene hook
                         |                    |
                         |                    +-> original drawScene
                         +-> Rust recorder -> local Geode log
```

The timing hook always calls through exactly once. It does not touch the GL context, input, saves, audio, simulation or game objects. Recording is opt-in. The disabled path only checks an atomic flag before calling through. The fixed-size 600-sample buffer allocates nothing per frame; sorting happens once per report. Logging and the hook itself have overhead that must be measured.

The current menu is temporary Geode configuration only. The custom menu will be a separate Rust UI subsystem and is not tied to Geode's UI. Rust starts statically linked, with a versioned dynamic-library boundary planned later. A custom engine will initially execute against the existing OpenGL context; alternative backends require fidelity, compatibility and performance evidence.

No graphics replacement is active in this version. Runtime hook ordering and overhead have not been verified.
