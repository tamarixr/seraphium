# Changelog

## [Unreleased]

### Fixed

- frame recording no longer waits for a busy recorder lock
- fixed old frame intervals carrying over after turning recording back on
- stopped nested draw calls from getting counted twice
- kept failed recording disabled until restart instead of letting settings turn it back on
- added the windows synchronization library needed by newer rust toolchains

### Added

- added a rust draw path for atlas batches and individual sprites
- reused atlas vertex layouts instead of setting them up every draw
- kept the game's shaders, textures, buffer contents and draw order
- dropped the per-sprite gpu upload after it turned out slower
- skipped empty remap tables for move, alpha, toggle and spawn triggers
- added separate f10 switches for the renderer and trigger remaps, both off by default
- tested textured pixels, atlas resizing, cache cleanup and ordered remaps
- tracked atlas buffers without relying on node-only geode fields

- added a separate upload path for complete medium-sized sprite buffers
- kept smaller batches and partial medium updates on the original path after comparing them
- kept the existing rust range path for larger uploads where the new method didnt help
- added warm-up, previous-version comparisons and no-change controls to the cocos benchmark
- checked buffer size, usage, pixels and untouched data for both upload paths
- checked the geometry backend against the installed game's actual cocos atlas renderer
- matched pixels, vertex buffers and draw counts through offset draws and atlas resizing
- tested the same upload guards and recovery code that the mod uses, including ci without a gpu
- added paired native cocos draw results alongside the synthetic gpu benchmark
- added a rust geometry upload backend for large game sprite batches
- kept small uploads on the original path and preserved partial-buffer contents
- added a working geometry streaming switch to f10, off by default while game testing is still pending
- checked matching pixels, buffer bytes and gl state on the gpu
- added paired gpu upload/draw benchmarks with the raw results
- added the first game text optimization: rust simd for ascii conversion
- removed the temporary text copy from that path and kept unicode on the original converter
- added its own switch to the f10 menu, plus safe-mode and mod-hook fallback
- compared the output and conversion time with the installed game's cocos library
- added the working rust opengl renderer for seraphium's own ui
- added the f10 menu with rounded panels, proper text and real settings
- added live frame readings, mouse controls and keyboard navigation
- kept the menu out of active gameplay and fixed input releases after closing it
- added gpu tests for pixels, state restoration and context failures
- settings now apply at the next frame instead of needing a restart
- hold shift while the mod loads to start in safe mode
- reports now show dropped samples
- made frame reports cheaper without changing the percentile results
- started the rust command queue with adjacent batching and resource checks
- started the separate rust menu library with scaling, focus and mouse controls
- added native c/rust tests and more checks before the windows build

the rust backend can now handle game atlas uploads too. the gpu test is faster on the tested 3060 ti; game fps and full mod compatibility still need testing. the full level draw pipeline is still ahead.

## [0.1.0-alpha.1]

### Added

- added a rust draw path for atlas batches and individual sprites
- reused atlas vertex layouts instead of setting them up every draw
- kept the game's shaders, textures, buffer contents and draw order
- dropped the per-sprite gpu upload after it turned out slower
- skipped empty remap tables for move, alpha, toggle and spawn triggers
- added separate f10 switches for the renderer and trigger remaps, both off by default
- tested textured pixels, atlas resizing, cache cleanup and ordered remaps
- tracked atlas buffers without relying on node-only geode fields

- added the first rust core and geode bridge
- added local frame timing with average fps and frametime percentiles
- added a master switch, safe mode and optional frame recording
- added cpu thread and ram detection and a mod count
- added the windows build workflow and seraphium icon

no performance optimizations yet. this build is for testing the foundation.
