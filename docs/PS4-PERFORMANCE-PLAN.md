# PS4 Performance Investigation Plan

This document records the next performance work for the PS4 renderer. It is deliberately measurement-first: do not change scheduling, cache budgets, or upload allocation policy until a repeatable PS4 trace identifies the dominant cost.

## Baseline and scope

- Baseline: `main` at `1d9cab0b244339c525f5fb6f03bc9c7f9bfe24b6` (Alpha 2 / 00.34).
- Target: PS4 Pro, campaign gameplay, with a stable 30 FPS target as the first milestone.
- Known limitations: the FPS overlay measures successful renderer submissions, not GPU completion; per-second averages can hide a single very long frame; cache and texture timing categories can overlap.
- No claim of a stable 60 FPS target is made.

## Priority 0 — Attribute slow frames before changing algorithms

### Existing instrumentation

- `runtime/report.cpp`: `MW2_REPORT_SECONDS` emits per-second renderer/GPU/texture/compilation timing and draw/copy work.
- `runtime/stutters.cpp`: `MW2_STUTTERS` reports costs accumulated between world frames when a stutter is detected.
- `runtime/gpu/vulkan/renderer_frame.cpp`: frame-slot fence waits and submission/presentation lifecycle.
- `runtime/gpu/vulkan/texture_cache.cpp`: texture reads, uploads, staging and cache eviction.
- `runtime/gpu/vulkan/pipeline.cpp`: pipeline creation lock and cache snapshot.

### Missing attribution to add

Add a bounded per-frame diagnostic sample (ring buffer; no per-frame disk writes) and emit it only for slow frames. Record:

1. Frame serial, frame duration, world/menu classification.
2. Texture count and source bytes read; texture decode/read/signature duration.
3. Texture upload bytes, staging overflow count/bytes, upload submission duration.
4. Texture eviction scan count, candidate count, bytes evicted and elapsed time.
5. Scratch-buffer allocation count, allocated/released bytes and allocation duration.
6. Pipeline creation lock wait and cache snapshot lock duration.
7. Recorder wait, frame-slot fence wait, GPU busy time and present lateness.

Keep counters thread-local or atomic as appropriate. Snapshot/reset them at a well-defined frame boundary. Do not add contended global locks to hot paths. Use a compile-time or environment-controlled diagnostics gate and keep it disabled in normal release play.

A slow-frame record should include deltas for the preceding frame, not only a one-second average. Thresholds should be configurable; start with 33.3 ms and 50 ms. Cap the number of emitted records per run.

## Priority 1 — Texture scratch-buffer reuse experiment

Relevant implementation: `runtime/gpu/vulkan/texture_cache.cpp` (reader preparation around `RereadEach` / `PrepareAll`, plus synchronous refresh) and `runtime/ps4/memory_policy.h`.

The current policy releases vector capacity above 4 MiB via `ps4memory::TrimScratch`. This limits retained memory but may repeatedly allocate large buffers when a workload revisits large textures.

Before changing it, measure:
- allocations and frees by size bucket;
- allocation time;
- peak retained scratch capacity;
- bytes trimmed per minute;
- whether allocations coincide with slow frames.

If churn is material, prototype a bounded scratch pool with:
- a strict aggregate byte budget;
- a small number of reusable size classes;
- least-recently-used release when over budget;
- an explicit trim-on-memory-pressure path;
- no unbounded per-worker retention.

Compare peak heap and 99th-percentile frame time, not just average FPS. Keep the existing 4 MiB trim policy if the pool does not improve both frame-time behaviour and memory safety.

## Priority 1 — Texture worker-count matrix

The reader worker count is controlled by `MW2_TEXTURE_THREADS` (default 3; 0 selects synchronous consumer-side preparation).

Test 0, 1, 2 and 3 on the same PS4 Pro, checkpoint, route, graphics settings and duration. Run cold-cache and warm-cache trials separately. Repeat each configuration at least three times.

Capture:
- median, p95, p99 and maximum frame time;
- texture preparation time;
- renderer CPU time and GPU busy time;
- heap at start/end and peak if available;
- stutter count and lost display blanks.

Do not assume more workers are faster: memory bandwidth and contention with the game/renderer threads may outweigh parallel decode throughput.

## Priority 1 — Validate pipeline-cache snapshot contention

Relevant implementation: `runtime/gpu/vulkan/pipeline.cpp`.

The 00.33 change moved snapshot allocation and file writing outside the pipeline-creation lock, but `vkGetPipelineCacheData` still requires a cache-consistent snapshot while the cache lock is held.

Measure:
- maximum and percentile pipeline creation lock wait;
- snapshot lock hold time;
- snapshot duration and bytes;
- slow frames within the snapshot window.

If snapshot lock holds correlate with gameplay stalls, defer non-final snapshots to loading screens or shutdown. Preserve persistence; disabling it would trade snapshot contention for repeated cold pipeline compilation.

## Priority 2 — Eviction and staging only when measured

### Eviction

Relevant implementation: `runtime/gpu/vulkan/texture_cache.cpp` (`Evict`, `SweepImages`).

The candidate collection and sort can become expensive with a large image set. Measure scan size, candidate count, bytes evicted and duration first. If it is a meaningful slow-frame contributor, compare full sort with partial selection (for example `std::nth_element`) or a bounded oldest-first structure. Validate correctness around pinned, borrowed and recently-bound images.

### Upload staging

Relevant implementation: `runtime/gpu/vulkan/texture_cache.cpp` (`StagingFor`, `BeginUploads`).

Record primary staging capacity, bytes requested per slot, overflow allocation count/bytes and consecutive overflow frames. Only prototype persistent multi-page staging if repeated overflow is observed. Preserve the existing slot/fence lifetime guarantees; never recycle staging memory before its GPU submission completes.

## Benchmark protocol

1. Use one fixed checkpoint and a reproducible gameplay route; exclude menus and loading from gameplay statistics.
2. Keep graphics settings, display mode, cache state and test duration identical.
3. Separate cold-cache first visits from warm-cache replays.
4. Run at least three trials per configuration and compare medians plus p95/p99/max.
5. Keep verbose shader dumps, texture dumps and unrelated tracing disabled.
6. Record build commit, environment variables, cache state, route and test duration with every log.
7. Reject a change that improves average FPS but materially worsens p99/max frame time or peak memory.

## Acceptance criteria

For the first 30 FPS milestone:
- p95 gameplay frame time at or below 33.3 ms;
- p99 and maximum frame time reported, with no hidden multi-hundred-millisecond stalls;
- no increase in heap growth or memory-pressure failures;
- same checkpoint/route and cache conditions used for before/after comparison.

This is a measurement and implementation plan, not a claim that the proposed instrumentation or optimisations have already been implemented or validated on hardware.
