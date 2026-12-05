# Prioritized engineering backlog

Impact is expected usefulness, not measured performance. Release labels are provisional, consistent with the earlier planning snapshot; the approved architecture and actual measurements govern sequencing. P0 release blockers, P1 primary performance/compat, P2 expansion, P3 optional/research. Effort S <=15 h, M 16–40, L 41–100, XL >100.

| Priority | Feature | Category | Impact | Effort | Target |
| --- | --- | --- | --- | --- | --- |
| P0 | Safe launch and master switch | Stability | High | M | 0.1 |
| P0 | GD version-gated hooks | Compatibility | High | M | 0.1 |
| P0 | Geode and Rust integration | Core | High | M | 0.1 |
| P0 | Baseline benchmark suite | Diagnostics | High | L | 0.1 |
| P0 | Compatibility detection | Compatibility | High | M | 0.1 |
| P0 | Feature-level vanilla fallback | Stability | High | L | 0.1 |
| P0 | Frame recorder | Diagnostics | High | M | 0.1 |
| P0 | Local environment report | Diagnostics | High | S | 0.1 |
| P1 | Render-only culling | Rendering | High | L | 0.1 |
| P1 | Transform caching | Rendering | High | L | 0.1 |
| P1 | Quad and vertex caching | Rendering | High | M | 0.1 |
| P1 | Transient allocation reduction | Performance | High | M | 0.1 |
| P1 | Scoped GL-state deduplication | Rendering | High | M | 0.1 |
| P1 | Adjacent command batching | Rendering | High | L | 0.2 |
| P1 | GPU buffer reuse | Rendering | High | L | 0.2 |
| P1 | Async GPU timing | Diagnostics | High | M | 0.1 |
| P1 | Performance overlay | Diagnostics | High | M | 0.1 |
| P1 | Hitch timeline | Diagnostics | High | L | 0.6 |
| P1 | Editor viewport optimization | Rendering | High | L | 0.2 |
| P1 | Texture generation tracking | Rendering | High | M | 0.4 |
| P1 | Async texture decoding | Performance | High | L | 0.4 |
| P1 | Compatibility rule engine | Compatibility | High | L | 0.1 |
| P2 | Persistent mapped buffers | Rendering | Medium | L | 0.2 |
| P2 | Indexed quad submissions | Rendering | Medium | M | 0.2 |
| P2 | Instanced repeated geometry | Rendering | Medium | L | 0.3 |
| P2 | Rust OpenGL renderer | Rendering | High | XL | 0.3 |
| P2 | Private render command queue | Rendering | High | L | 0.3 |
| P2 | Custom Seraphium UI | Rendering | Medium | XL | 0.4 (foundation early) |
| P2 | SDF text rendering | Rendering | Medium | L | 0.4 |
| P2 | Unicode font fallback | QoL | Medium | M | 0.4 |
| P2 | Decoded texture cache | Performance | Medium | L | 0.4 |
| P2 | Asset hot reload | Rendering | Medium | M | 0.4 |
| P2 | Bounded job scheduler | Performance | High | L | 0.5 |
| P2 | Parallel vertex preparation | Performance | High | L | 0.5 |
| P2 | Parsed level cache | Performance | High | L | 0.5 |
| P2 | Shader warm-up | Performance | Medium | L | 0.5 |
| P2 | Memory budget management | Performance | High | L | 0.5 |
| P2 | Loading progress | QoL | Medium | S | 0.5 |
| P2 | Level performance analyzer | Diagnostics | High | XL | 0.6 |
| P2 | Run comparison | Diagnostics | High | M | 0.6 |
| P2 | Settings search | QoL | Medium | S | 0.6 |
| P2 | Per-level profiles | QoL | Medium | M | 0.6 |
| P2 | Borderless fullscreen | QoL | Medium | M | 0.6 |
| P2 | Multi-monitor profiles | QoL | Medium | M | 0.6 |
| P2 | High-resolution screenshots | QoL | Medium | M | 0.6 |
| P2 | Editor resource statistics | Diagnostics | Medium | M | 0.6 |
| P2 | Verified save backups | Stability | High | L | 0.7 |
| P2 | Editor session recovery | Stability | High | L | 0.7 |
| P2 | Mod conflict doctor | Compatibility | High | L | 0.7 |
| P2 | Graphics context recovery | Stability | High | L | 0.7 |
| P3 | Optional texture compression | Rendering | Medium | L | 0.4+ |
| P3 | Custom render passes | Rendering | Medium | L | 0.9 |
| P3 | Public API v1 | Compatibility | High | XL | 0.9 |
| P3 | Creator-recommended profiles | QoL | Medium | M | 0.9 |
| P3 | Community benchmark site | Ecosystem | Medium | XL | Post-1.0 |
| P3 | Alternative graphics backend | Rendering | Unknown | XL | Research |
| P3 | Audio latency optimization | Performance | Unknown | XL | Research |
| P3 | Optional render scaling | Rendering | Medium | L | Experimental |
| P3 | Frame pacing correction | Performance | High | L | Experimental |
| P3 | Photosensitivity presentation options | QoL | Medium | L | Experimental |

Additional owner-approved long-term milestones: dynamic Rust linkage with stable C ABI; custom installer after Geode distribution; Android/macOS after Windows validation; conditional DLSS/FSR evaluation. These do not replace the sixty original backlog rows.

Excluded: FPS bypass, physics changes, speedhacks, noclip, hitbox visualization, gameplay/input manipulation, autoplay, hazard highlighting, frame generation and any default readability change. Each candidate optimization has a compatibility impact note and measured before/after results. Do not infer completion from inclusion in this table.
