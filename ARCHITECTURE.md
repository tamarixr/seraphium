# Architecture

Geode owns game integration and the hook chain. The Rust static library owns recorder state and statistics. The C boundary uses fixed-width integers and a 48-byte C-layout return struct. No game pointer enters Rust. Panic containment quarantines recording; it cannot recover process corruption.

## Game adapter

The outer CCDirector::drawScene hook applies pending settings before the original call, reads a session token and records after the original returns. Every invocation calls the original exactly once, including nested calls and disabled recording. A thread-local RAII guard excludes nested calls from duplicate timing and resets during C++ exception unwinding. Exceptions from the original are not swallowed or replayed.

Configuration is read at startup and after committed settings events, not every frame. Shift or the environment variable latches startup safe mode. Game-version eligibility and mandatory safety restrictions precede preferences. Invalid boolean byte values cannot enable recording.

The session token changes when configuration is applied. Its low bit indicates recording eligibility. The clock skips intervals crossing disable/re-enable or configuration changes; Rust rejects reports from stale sessions. Initialization/configuration is an owner-thread operation at outer frame boundaries. These entry points are not a general concurrent configuration API.

The recorder uses a fixed 600-sample ring, u128 running sums, nonblocking try_lock and exact nearest-rank percentiles. Contended samples are counted and skipped. A poisoned mutex or contained panic quarantines the recorder until process restart. Statistics use selection instead of full sorting, and are computed only on report frames or explicit snapshot requests. With fewer than 1,000 samples, nearest-rank p99.9 is the maximum; a compile-time bound protects that assumption. Statistics requests also use try_lock and return unavailable/empty on contention.

The disabled path does not read settings, take a mutex or sample the clock. It still pays hook, thread-local guard and atomic costs. Enabled logging and instrumentation overhead require real-game measurement.

## Private rendering commands

seraphium-render is an unsafe-free, graphics-independent workspace library. It preallocates bounded quad and worst-case batch storage, reuses both each frame, validates finite geometry and checks context generations before enqueueing. Resource IDs denote caller-owned identities; the backend must also validate actual existence and per-resource revisions. No raw game pointers or graphics handles are inferred.

Adjacent commands merge only when pipeline, texture, sampler, blend, target, scissor, stencil and uniform identity match. No transparent draw sorting. Multi-quad enqueueing validates the entire input before changing the queue. Barrier prevents adjacent merging; it is not an external callback command. A future adapter must execute pending commands before an external callback, invalidate state and resume in a new scope.

Backend preflight validates every batch before the first submission. A preflight failure submits nothing. A submission error reports the count of fully completed batches; the failed batch may already have side effects. Never replay the original scene after submission failure. The caller must quarantine the backend at a safe boundary.

No OpenGL backend or game draw replacement is connected. A real GL backend needs context/thread ownership checks, resource validation and restoration of every touched state, verified before any game replacement.

## Independent menu

seraphium-ui depends only on seraphium-render. It retains open/focus state, lays out three existing preferences, handles abstract keyboard/mouse actions and emits monochrome surface commands. Preference changes are requests; mandatory restrictions still belong to the runtime. Labels are semantic control metadata, not rendered glyphs.

The library does not hook game input, create Geode UI nodes, draw text or persist settings. A host must provide text rendering, safe input capture, settings synchronization and a validated draw boundary. It is not linked into the mod DLL. This separation keeps the eventual custom menu independent of Geode UI while retaining Geode for integration.

Static linking remains the initial integration. Dynamic core linkage and alternative graphics APIs remain later milestones behind explicit ABI, fidelity, compatibility and performance gates.
