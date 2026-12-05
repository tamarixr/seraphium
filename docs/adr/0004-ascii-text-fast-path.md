# ASCII text fast path

Status: implemented in the development alpha; full game qualification pending.

Start the performance roadmap with a measurable pure CPU operation already used by the game. Keep Cocos's allocation ownership and exact UTF-16 output, rather than suppressing repeated label setters or caching game objects. A single Geode hook on the exported converter avoids a second label hook; label callbacks, original strings, glyph generation and painter order remain intact.

Use Rust SSE2 for ASCII only, bounded to 4096 bytes. Native code uses the shared Windows release UCRT heap, which matches the installed Cocos allocator. Validate before allocating so Unicode fallback does not add a temporary output allocation. All unsupported inputs and allocation/preparation failures delegate to the original chain.

Expose an independent saved menu preference and respect master/safe/startup/version restrictions at frame boundaries. Detect registered converter ownership at configuration and first frame, and latch fallback until restart. This cannot reliably detect hooks installed later or outside Geode; do not claim those combinations validated.

The native comparison demonstrates lower conversion cost against the installed library. It does not measure full label or frame costs. Keep full game regression tests and dispatch-overhead comparisons as release gates. Do not claim game FPS gains or add speculative array preallocation without measuring whether existing game allocation already handles it.
