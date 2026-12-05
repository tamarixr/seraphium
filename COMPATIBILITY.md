# Compatibility

Target: Windows x64, Geometry Dash 2.2091 and Geode 6.1.0.

All combinations are untested until a real game run is recorded. The current build observes drawScene and enumerates installed mods; it does not replace graphics state or classify any mod as compatible.

Initial test cases: vanilla/Geode baseline, Node IDs, Texture Loader, Eclipse Menu or OBS, BetterEdit. Record exact versions and whether startup, menu navigation, level transitions, recording and shutdown pass. Mega Hack and unknown injected tools will be best-effort. The experimental renderer and overlapping optimizations must remain disabled until validated.

Disable frame recording or enable safe mode and restart if the profiler causes problems.
