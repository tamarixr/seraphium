# Draft public API

Design sketch, not compiled or released. Stabilize after real mod consumers and verified event boundaries. Use a C ABI with ergonomic Rust and C++ wrappers, not the native Rust ABI across DLLs.

```rust
pub struct ApiVersion { pub major: u16, pub minor: u16 }
pub struct NodeHandle { pub id: u64, pub generation: u64 }
pub struct FrameId(pub u64);
pub struct PassId(pub u64);
pub struct SubscriptionId(pub u64);
pub enum FeatureStatus { Unavailable, Disabled, Active, Quarantined }
pub enum OptimizationPolicy { Default, VanillaOnly, Eligible }
pub enum RenderStage { BeforeLevel, AfterLevel, BeforeUi, AfterUi, BeforePresent }

pub trait SeraphiumApi {
    fn version(&self) -> ApiVersion;
    fn feature_status(&self, feature: &str) -> Result<FeatureStatus, ApiError>;
    fn set_node_policy(&self, node: NodeHandle, policy: OptimizationPolicy) -> Result<(), ApiError>;
    fn request_vanilla_rendering(&self, node: NodeHandle) -> Result<(), ApiError>;
    fn register_render_pass(&self, descriptor: RenderPassDescriptor) -> Result<PassId, ApiError>;
    fn unregister_render_pass(&self, pass: PassId) -> Result<(), ApiError>;
}
```

Additional planned methods: capability query, per-layer opt-outs, event subscribe/unsubscribe, profiler zones, settings-panel registration. These Rust types do not cross FFI directly.

## Events

| Event | Information |
| --- | --- |
| FrameBegin | Frame ID and available timing |
| BeforeLayerRender / AfterLayerRender | Layer handle and stage |
| FrameEnd | Frame ID and collected metrics |
| LevelLoaded / LevelUnloaded | Level context, scene generation / invalidation |
| SettingsChanged | Changed settings IDs |
| TextureInvalidated | Resource ID and revision |
| FeatureDisabled | Feature and reason |
| GraphicsContextChanged | New context generation |
| CompatibilityChanged | Effective restrictions |

Only expose verified boundaries; BeforePresent waits until external-overlay ordering is known. Document owner thread, reentrancy, lifetime and callback cleanup.

## C function-table proposal

```c
#ifndef SERAPHIUM_API_H
#define SERAPHIUM_API_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t SfStatus;
typedef uint64_t SfPassId;
typedef uint64_t SfSubscriptionId;
typedef struct { uint64_t id; uint64_t generation; } SfNodeHandle;

typedef struct {
    uint32_t struct_size;
    uint32_t stage;
    uint32_t flags;
    uint32_t reserved;
    uint64_t frame_id;
} SfRenderContext;

typedef void (*SfRenderCallback)(const SfRenderContext* context, void* userdata);

typedef struct {
    uint32_t struct_size;
    uint32_t stage;
    uint32_t priority;
    uint32_t flags;
    SfRenderCallback callback;
    void* userdata;
} SfPassDescriptor;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    SfStatus (*get_feature_status)(const char* feature, size_t feature_length, uint32_t* out_status);
    SfStatus (*set_node_policy)(SfNodeHandle node, uint32_t policy);
    SfStatus (*register_pass)(const SfPassDescriptor* descriptor, SfPassId* out_id);
    SfStatus (*unregister_pass)(SfPassId id);
} SfApiV1;

SfStatus sf_get_api(uint16_t requested_major, const SfApiV1** out_api);

#ifdef __cplusplus
}
#endif
#endif
```

Before implementation add calling convention/export macro, numeric status codes, cross-language layout tests, function-table lifetime and discovery through Geode-supported integration. Do not assume DLL names or module addresses.

## Pass contract

Complete descriptor: stable ID, provider mod, stage, ordering dependencies, capabilities, readable inputs, writable outputs, fairness/quality classification, callback, cleanup and userdata. Deterministic topological order, cycle rejection, conflict detection, bounded ownership and state restoration. Reject unavailable resources and stages. A trusted native callback can execute arbitrary code; contractual restrictions are not a sandbox.

ABI major for incompatible layout or semantic change; minor for size-checked additions. Deprecation period before removal; tolerate unsupported capabilities. Remove provider registrations before unload. Node handles expire with generation/lifetime. Opt-in is eligibility, never permission to bypass safety. Document every public item with examples and Rust doctests; compile C/C++ examples in CI. Test every supported API version.

Begin modular features as statically linked crates. Dynamic linkage and plugin loading are later steps. Publish template and plugin author guide once the contract stabilizes, with at least one independently developed consumer. Per-level creator profiles remain data only, explicit player acceptance and restricted to Seraphium settings.
