# ADR 0003: Rust OpenGL renderer and modal menu integration

Accepted for the operational menu scope. Extends ADR 0002 and the approved phased architecture.

Build the first real GPU path around exclusively private UI geometry/resources. Require desktop OpenGL 3.3, use the existing WGL context, statically link the render/GL/UI crates through the core and compose immediately before the original swap call. Do not suppress or replay game rendering. A separate graphics API would add unproven interop/presentation risk.

Use GLSL rounded surfaces and a private system-font atlas. OS rasterization is an adapter; layout, text geometry, focus, controls and draw submission remain Rust. No Geode UI nodes or third-party framework dependency.

Use versioned Geode native input hooks rather than a second hook framework. Restrict opening to non-active gameplay, preserve paired event ownership, capture modal text/wheel input and commit only existing Seraphium preferences. Preserve a Geode-settings recovery path when safe mode or GPU failure closes the custom menu.

This establishes an independently rendered, working menu and GPU backend without guessing game snapshot/resource contracts. It does not finish level-renderer replacement. Advance that work only after real frame/context/mod evidence and performance/fidelity comparisons. Reconsider GL minimum, text shaping, hot context recovery and composition stage based on measured hardware and mod requirements.
