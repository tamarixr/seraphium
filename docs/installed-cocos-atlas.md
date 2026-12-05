# Installed Cocos atlas validation

The geometry backend now shares its production C++ range validation, native forwarding and lost-buffer recovery adapter with the tests. This closes the gap between testing a Rust copy routine and testing the actual adapter used by the mod.

The optional installed-library test loads the user's licensed libcocos2d.dll and its GLEW dependency into a standalone GL host. It creates a real CCTextureAtlas using the repository's logo, fills 3,000 quads through Cocos updateQuad, and executes the original exported drawNumberOfQuads. It obtains native object data through exported accessors and captures VBO creation through GLEW; it does not guess game-object offsets or redistribute proprietary code.

The original path and the same production upload adapter produce identical framebuffer pixels and every byte of the atlas VBO. Cases cover start zero, a nonzero draw offset, capacity growth from 4096 to 8192, a missing source descriptor, a mismatched buffer identity, map failure and a simulated lost-content return after real unmapping. The latter exercises the actual full-buffer rebuild and original-upload delegation. Cocos's draw counter must advance exactly once per nonempty draw. Clean draws perform no new uploads; zero-count draws perform neither an upload nor a draw.

A separate CPU-only native contract test validates the same adapter without a game binary or GPU. It checks untouched prefix/tail bytes, early forwarding, buffer/mapped/storage rejection, map failure and full loss recovery. Fallback must call the original exactly once. These checks run in hosted CI even when its GPU cases skip.

## Timing

The harness also alternates original and adapted Cocos draws across nine paired trials of 100 calls, including updateQuad's dirty marking, the original indexed draw code, the shared production adapter and GPU completion. It asserts every measured adapted upload uses Rust successfully, with no silent fallback. The buffer capacity is 8192 quads. The recorded test uses procedurally positioned quads, the repository logo as the native atlas texture, and the host's constant-color test shader. It does not use a game level, full scene traversal or the game's material shader.

Three local runs on i7-10700K / RTX 3060 Ti / NVIDIA 621.24 gave the following median draw/update costs; raw rows are in [CSV](benchmarks/installed-cocos-atlas.csv):

| Draw | Original, us | Rust adapter, us | Time reduction across runs |
| --- | --- | --- | --- |
| 3000 quads, start 0 | 132.64–141.85 | 72.53–79.55 | 40.0–48.9% |
| 2900 quads, start 100 | 129.22–130.43 | 70.41–75.47 | 42.1–45.8% |

These are installed-Cocos atlas measurements in a test host, not Geometry Dash FPS or frame-time results. Geode's patch ownership and draw-hook dispatch, full game scenes, real shaders, texture packs, mod combinations, other drivers and hardware remain qualification gates. Geometry streaming stays opt-in.

## Reproduce

After the native release build, use absolute paths to your own Cocos installation and this repository's logo:

```powershell
.\build-native\Release\seraphium_atlas_stream.exe cocos 'C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\libcocos2d.dll' "$PWD\logo.png"
```

The host preloads System32 XInput to avoid the game-directory Geode proxy. It temporarily wraps GLEW pointers only in its own process and restores them after the checks; it does not launch GeometryDash.exe or modify the installation. Without cocos arguments the normal native test never loads game libraries. CI reports only the tests it can actually run.

The newer [complete-medium-buffer comparison](complete-atlas-uploads.md) uses warmed 1000-iteration trials, a moving first quad, previous-policy comparisons and no-change controls. Its results are a separate measurement series; the earlier table above records the original large-range series.
