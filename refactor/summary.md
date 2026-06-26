# Refactor Summary — Prioritized Rollup

Consolidated findings from [allocators.md](./allocators.md), [core-systems.md](./core-systems.md), [platform.md](./platform.md), and [build-and-integration.md](./build-and-integration.md). Overlapping issues are merged into a single entry; drill into area reports for file:line evidence and fix rationale.

**Analysis date:** June 2026. **Scope:** macOS smoke path builds and runs (`MintApp` exits 0), but multiple correctness bugs are latent or masked by minimal test coverage.

---

## Must fix before production use

These issues cause undefined behavior, data corruption, hangs, or silent failure of core infrastructure.

| Issue | Location | Severity | Report |
|-------|----------|----------|--------|
| **`arena_alloc` bump math omits `size`** — `new_pos = arena->pos + pos_aligned` instead of `pos_aligned + size`; overlapping allocations and wrong bounds checks | `src/allocators/arena.c:62-64,94` | **Critical** | [allocators](./allocators.md#1-incorrect-bump-end-calculation-in-arena_alloc--critical) |
| **`float_str` infinite loop** — `u8` index underflow on `i--` when `i == 0`; any `%f` log hangs the process | `src/core/logger.c:84-88` | **Critical** | [core-systems](./core-systems.md#critical--float_str-infinite-loop-u8-underflow) |
| **`MIN` macro returns the maximum** — `arena_pop` can rewind `arena->pos` below `ARENA_BASE_POS`, corrupting inline arena metadata; also misused in commit capping | `src/allocators/arena.c:20,111` | **High** | [allocators](./allocators.md#2-min-macro-computes-maximum--high) |
| **`commit_pos` never updated after `vm_commit`** — stale commit tracking, broken incremental commit math (compounded by wrong `MIN`) | `src/allocators/arena.c:73-92` | **High** | [allocators](./allocators.md#3-commit_pos-never-updated-after-incremental-commit--high) |
| **`arallocate_n` passes `Arena*` to `generic_allocate`** — treats arena fields as `Generic_Allocator` members → UB if invoked | `headers/external/allocators/arena.h:6` | **High** | [allocators](./allocators.md#4-arallocate_n-type-mismatch--high) |
| **`mint_log` reads uninitialized `length`** — no `default` in format switch; trailing `%`, `%%`, or unsupported specifiers cause UB; trailing `%` also advances past `'\0'` | `src/core/logger.c:212-237` | **High** | [core-systems](./core-systems.md#high--mint_log-uses-uninitialized-length-on-unknown-or-trailing-) |
| **`va_arg` type mismatch for `%p`** — `mint_log` uses `va_arg(args, u64)` but call sites pass pointers; also `%p` used for byte offsets (`u64`) in arena logs | `src/core/logger.c:226-228`, `src/allocators/arena.c:68,104` | **High** | [core-systems](./core-systems.md#high--va_arg-type-mismatch-for-p-at-call-sites) |
| **`vm_reserve` does not check `MAP_FAILED`** — failed `mmap` returns `(void*)-1` as a normal pointer; `arena_create` may write through invalid memory | `src/platform/mac/mac_virtual_memory.c:6-19`, `src/allocators/arena.c:28` | **Medium** (safety-critical) | [platform](./platform.md#1-vm_reserve-returns-map_failed-as-a-normal-pointer), [allocators](./allocators.md#5-arena_create-missing-vm_reserve-failure-handling--medium) |

---

## Should fix soon

Reliability, portability, and operational gaps that will bite real clients, cross-platform builds, or debug workflows.

| Issue | Location | Severity | Report |
|-------|----------|----------|--------|
| **`arena_popto` can rewind below `ARENA_BASE_POS`** — e.g. `arena_popto(arena, 0)` pops into the inline `Arena` header | `src/allocators/arena.c:116-120` | **Medium** | [allocators](./allocators.md#6-arena_popto-allows-rewinding-above-arena_base_pos--medium) |
| **`mint_log` output buffer has no bounds check** — 16 KiB stack buffer can overflow on long formats | `src/core/logger.c:193-255` | **Medium** | [core-systems](./core-systems.md#medium--mint_log-output-buffer-has-no-overflow-protection) |
| **`date_str` has no output bounds** — negative `Mint_Date_Time` fields produce huge strings | `src/core/logger.c:138-187` | **Medium** | [core-systems](./core-systems.md#medium--date_str-has-no-output-bounds-pathological-mint_date_time-can-overflow-caller-buffer) |
| **Logger init failure is silent** — `file_open` failure (missing `data/logs/`, permissions) leaves `g_mint_log.valid = false`; all logs no-op with no indication | `src/core/logger.c:10-14`, `shell/run.sh` | **Medium** | [core-systems](./core-systems.md#medium--logger-init-failure-is-silent), [build-and-integration](./build-and-integration.md#3-datalogs--silent-logging-failure) |
| **Three `time.h` APIs declared but not implemented** — `time_frequency`, `time_from_seconds`, `time_from_ms` → linker error if called | `headers/external/core/time.h:41-67` | **Medium** | [core-systems](./core-systems.md#api-gaps-declared-but-unimplemented), [platform](./platform.md#2-three-timeh-apis-are-declared-but-never-defined) |
| **`file_open` / `file_seek` switches lack `default`** — invalid enum → uninitialized `flag`/`whence` → UB | `src/platform/mac/mac_file.c:8-23,103-116` | **Medium** | [platform](./platform.md#4-file_open--file_seek-switches-lack-default--undefined-behavior-on-invalid-enum) |
| **`Mint_Time` header docs contradict `time_now()`** — docs say epoch ns; `time_now()` returns monotonic ns | `headers/external/core/time.h:4-8`, `src/platform/mac/mac_time.c:7-13` | **Medium** | [platform](./platform.md#3-mint_time-header-comment-contradicts-time_now-behavior), [core-systems](./core-systems.md#timeh-documentation-contradicts-implementation) |
| **`main.c` no NULL check after `arena_create`** — dereference on commit/reserve failure | `src/client/main.c:15-21` | **Medium** | [allocators](./allocators.md#likely-bugs--risks), [build-and-integration](./build-and-integration.md#4-srcclientmainc--no-null-check-after-arena_create) |
| **`dbuild.sh` path casing** — CMake uses `build/debug`, Ninja uses `build/Debug`; fails on case-sensitive filesystems | `shell/dbuild.sh:3,7` | **Medium** | [build-and-integration](./build-and-integration.md#1-shelldbuildsh--cmake-vs-ninja-path-casing) |
| **CMake references missing Linux/Windows platform sources** — configure fails off macOS; Windows branch omits virtual memory entirely | `CMakeLists.txt:35-57` | **Medium** | [platform](./platform.md#cross-platform-gaps-cmake-vs-missing-linuxwindows), [build-and-integration](./build-and-integration.md#5-cmake--linuxwindows-sources-referenced-but-missing) |
| **Freelist API exists but is unimplemented and not built** — stub `.c`, not in `CMakeLists.txt`; questionable `b8*` signatures | `src/allocators/freelist.c`, `headers/external/allocators/freelist.h` | **Medium** | [allocators](./allocators.md#6-freelist-is-entirely-unimplemented), [build-and-integration](./build-and-integration.md#6-freelist--public-api-with-no-linkable-implementation) |
| **Logger ↔ time compile-time cycle** — `time.c` logs via `mint_log`; `logger.c` calls `time_to_date`; safe only with manual init order | `src/core/time.c`, `src/core/logger.c`, `src/client/main.c:12-13` | **Medium** (risk) | [core-systems](./core-systems.md#init-order-coupling-logger--time) |
| **Incremental `vm_commit` size/alignment fragile** — `mprotect` requires page-aligned addr/size; broken commit rounding may fail or repeat | `src/allocators/arena.c:75-76`, `src/platform/mac/mac_virtual_memory.c:22-28` | **Medium** | [allocators](./allocators.md#likely-bugs--risks), [platform](./platform.md#virtual-memory) |
| **File I/O errors collapse to `0`/`false`** — read/write errors indistinguishable from EOF; `file_truncate`/`file_tell` swallow failures | `src/platform/mac/mac_file.c` | **Medium** | [platform](./platform.md#file-io) |
| **`clock_gettime` / `localtime_r` return unchecked** — failure paths return garbage timestamps | `src/platform/mac/mac_time.c` | **Medium** | [platform](./platform.md#time) |
| **No automated tests or CI** — only manual `MintApp` smoke; arena bugs and logger edge cases untested | repo-wide | **Medium** | [allocators](./allocators.md#missing-implementations--stubs), [build-and-integration](./build-and-integration.md#buildportability-risks) |
| **Static link order fragility** — `MintCore` calls platform symbols but CMake has no `target_link_libraries(MintCore MintPlatform)` | `CMakeLists.txt` | **Medium** | [build-and-integration](./build-and-integration.md#buildportability-risks) |

---

## Nice to have

Hygiene, ergonomics, and future-proofing that do not block a corrected macOS dev build.

| Issue | Location | Severity | Report |
|-------|----------|----------|--------|
| **`MEMORY_LOG` uses `%p` for `u64` byte counts** — misleading debug output when `MEMORY_DEBUG` enabled | `src/allocators/arena.c:68,104` | **Low** | [allocators](./allocators.md#7-misleading--incorrect-memory_log-format-specifiers--low) |
| **Zero-size allocation still advances bump pointer** | `src/allocators/arena.c:94` | **Low** | [allocators](./allocators.md#8-zero-size-allocation-still-advances-bump-pointer--low) |
| **`float_str` mishandles NaN/Inf and `-0.0`** | `src/core/logger.c:62-96` | **Low** | [core-systems](./core-systems.md#low--float_str-mishandles-naninf-and-very-large-magnitudes) |
| **`mint_now()` before `mint_time_init()` returns wrong baseline** | `src/core/time.c:4` | **Low** | [core-systems](./core-systems.md#low--mint_now-before-mint_time_init-returns-wrong-baseline) |
| **Missing null guards** — `arena_destroy(NULL)`, `generic_allocate(NULL, ...)` | `src/allocators/arena.c`, `src/allocators/generic_allocator.c` | **Low** | [allocators](./allocators.md#likely-bugs--risks) |
| **Duplicate `struct Generic_Allocator` in header and `.c`** | `generic_allocator.h`, `generic_allocator.c` | **Low** | [allocators](./allocators.md#likely-bugs--risks) |
| **Reserve size `1048³` vs conventional `1024`/`GB(1)`** in smoke client | `src/client/main.c:15` | **Low** | [allocators](./allocators.md#likely-bugs--risks), [build-and-integration](./build-and-integration.md#mainc-as-integration-harness) |
| **String helpers have external linkage** — should be `static` | `src/core/logger.c` | **Low** | [core-systems](./core-systems.md#api-gaps-declared-but-unimplemented) |
| **`hex_str` outputs uppercase; docs say lowercase** | `src/core/logger.c` | **Low** | [core-systems](./core-systems.md#hex_str-output-case-mismatch-with-knowledge-doc) |
| **`vm_release` ignores `munmap` failure** | `src/platform/mac/mac_virtual_memory.c:40-43` | **Low** | [platform](./platform.md#virtual-memory) |
| **`rm compile_commands.json` without `-f`** — noisy on first clone | `shell/dbuild.sh`, `shell/build.sh` | **Low** | [build-and-integration](./build-and-integration.md#2-shelldbuildsh--shellbuildsh--rm-without--f) |
| **Hard-coded `gcc` in shell scripts** — no compiler auto-detect | `shell/*.sh` | **Low** | [build-and-integration](./build-and-integration.md#buildportability-risks) |
| **Cocoa/OpenGL `find_library` REQUIRED but never linked** | `CMakeLists.txt:42-43` | **Low** | [platform](./platform.md#macos-only-cmake-dependencies), [build-and-integration](./build-and-integration.md#buildportability-risks) |
| **`headers/internal/` referenced in CMake but absent** | `CMakeLists.txt` | **Low** | [build-and-integration](./build-and-integration.md#missing-directories-and-files) |
| **No `install()` targets, no `CMakePresets.json`** | `CMakeLists.txt` | **Low** | [build-and-integration](./build-and-integration.md#cmake-structural-gaps) |
| **API ergonomics** — no `free_fn` on `Generic_Allocator`, no `arena_get_pos`/mark-pop helpers, duplicate `ALIGN` macro, include spacing inconsistencies | allocators, headers | **Low** | [allocators](./allocators.md#improvements-performance-clarity-api-design) |
| **Optional `arena_clear` decommit**, `EINTR` retry on POSIX I/O, `lstat` for `file_info`, platform unit tests | platform, allocators | **Low** | [platform](./platform.md#improvements), [allocators](./allocators.md#improvements-performance-clarity-api-design) |

---

## Quick reference table

| Issue | Location | Severity | Report |
|-------|----------|----------|--------|
| Arena bump math wrong (`new_pos` omits `size`) | `src/allocators/arena.c:62-64,94` | Critical | [allocators](./allocators.md) |
| `float_str` infinite loop on `%f` | `src/core/logger.c:84-88` | Critical | [core-systems](./core-systems.md) |
| `MIN` macro returns max | `src/allocators/arena.c:20,111` | High | [allocators](./allocators.md) |
| `commit_pos` never updated after commit | `src/allocators/arena.c:73-92` | High | [allocators](./allocators.md) |
| `arallocate_n` type mismatch (Arena* → generic_allocate) | `headers/external/allocators/arena.h:6` | High | [allocators](./allocators.md) |
| `mint_log` uninitialized `length` / bad `%` parsing | `src/core/logger.c:212-237` | High | [core-systems](./core-systems.md) |
| `va_arg` / `%p` mismatch at log call sites | `logger.c`, `arena.c` | High | [core-systems](./core-systems.md) |
| `vm_reserve` ignores `MAP_FAILED` | `mac_virtual_memory.c:6-19` | Medium | [platform](./platform.md) |
| `arena_popto` can corrupt arena header | `src/allocators/arena.c:116-120` | Medium | [allocators](./allocators.md) |
| `mint_log` buffer overflow risk | `src/core/logger.c:193-255` | Medium | [core-systems](./core-systems.md) |
| `date_str` unbounded output | `src/core/logger.c:138-187` | Medium | [core-systems](./core-systems.md) |
| Silent logger failure (missing `data/logs/`) | `logger.c`, `run.sh` | Medium | [build-and-integration](./build-and-integration.md) |
| Unimplemented `time_frequency` / `time_from_*` | `headers/external/core/time.h` | Medium | [core-systems](./core-systems.md) |
| `file_open`/`file_seek` missing `default` | `mac_file.c` | Medium | [platform](./platform.md) |
| `Mint_Time` docs vs monotonic `time_now()` | `time.h`, `mac_time.c` | Medium | [platform](./platform.md) |
| `main.c` no `arena_create` null check | `src/client/main.c:15` | Medium | [build-and-integration](./build-and-integration.md) |
| `dbuild.sh` `build/Debug` vs `build/debug` | `shell/dbuild.sh:7` | Medium | [build-and-integration](./build-and-integration.md) |
| CMake missing Linux/Windows sources | `CMakeLists.txt` | Medium | [platform](./platform.md) |
| Freelist stub / not in build | `freelist.c`, `freelist.h`, `CMakeLists.txt` | Medium | [allocators](./allocators.md) |
| Logger ↔ time init-order coupling | `time.c`, `logger.c` | Medium | [core-systems](./core-systems.md) |
| `mprotect` commit alignment fragile | `arena.c`, `mac_virtual_memory.c` | Medium | [allocators](./allocators.md) |
| File I/O error propagation weak | `mac_file.c` | Medium | [platform](./platform.md) |
| Unchecked `clock_gettime` / `localtime_r` | `mac_time.c` | Medium | [platform](./platform.md) |
| No tests / CI | repo-wide | Medium | [build-and-integration](./build-and-integration.md) |
| CMake missing explicit Core→Platform link | `CMakeLists.txt` | Medium | [build-and-integration](./build-and-integration.md) |
| `MEMORY_LOG` `%p` for integers | `arena.c` | Low | [allocators](./allocators.md) |
| Zero-size alloc advances cursor | `arena.c` | Low | [allocators](./allocators.md) |
| `float_str` NaN/Inf handling | `logger.c` | Low | [core-systems](./core-systems.md) |
| `mint_now()` before time init | `time.c` | Low | [core-systems](./core-systems.md) |
| Null guards on destroy/allocate | `arena.c`, `generic_allocator.c` | Low | [allocators](./allocators.md) |
| Duplicate `Generic_Allocator` struct | `generic_allocator.*` | Low | [allocators](./allocators.md) |
| `1048³` reserve size in `main.c` | `main.c:15` | Low | [allocators](./allocators.md) |
| Logger helpers external linkage | `logger.c` | Low | [core-systems](./core-systems.md) |
| `hex_str` case mismatch | `logger.c` | Low | [core-systems](./core-systems.md) |
| `vm_release` ignores errors | `mac_virtual_memory.c` | Low | [platform](./platform.md) |
| `rm` without `-f` in build scripts | `shell/*.sh` | Low | [build-and-integration](./build-and-integration.md) |
| Hard-coded `gcc` | `shell/*.sh` | Low | [build-and-integration](./build-and-integration.md) |
| Unused Cocoa/OpenGL `find_library` | `CMakeLists.txt` | Low | [platform](./platform.md) |
| Missing `headers/internal/` dir | `CMakeLists.txt` | Low | [build-and-integration](./build-and-integration.md) |

---

## Recommended fix order

Numbered sequence balances dependency order, severity, and testability. Each step should land with a focused check (manual or automated) before moving on.

1. **Fix `arena_alloc` bump math** — `new_pos = pos_aligned + size`; foundation for all arena correctness. ([allocators](./allocators.md))
2. **Fix `MIN` macro** — correct to true minimum, or replace with `MIN`/`MAX` from a shared helper; unblocks safe `arena_pop` and commit capping. ([allocators](./allocators.md))
3. **Rewrite incremental commit block** — `need_end = pos_aligned + size`; `new_commit_pos = ALIGN_UP(need_end, commit_size)`; update `commit_pos` after successful `vm_commit`. ([allocators](./allocators.md))
4. **Fix `float_str` loop** — signed index or fixed 6-iteration unroll; unblocks any `%f` logging. ([core-systems](./core-systems.md))
5. **Harden `mint_log` format parsing** — add `default` branch, handle `%%`, never read uninitialized `length`, do not advance past `'\0'`. ([core-systems](./core-systems.md))
6. **Add buffer bounds checking in `mint_log` and `date_str`**. ([core-systems](./core-systems.md))
7. **Fix `%p` / `va_arg` contract** — use `uintptr_t` at boundary; fix arena `MEMORY_LOG` call sites to use `%u`/`%llu` for byte counts. ([core-systems](./core-systems.md), [allocators](./allocators.md))
8. **Handle `MAP_FAILED` in `vm_reserve`** and check result in `arena_create`; return `NULL` on failure. ([platform](./platform.md), [allocators](./allocators.md))
9. **Fix `arallocate_n` macro** — delegate to `arena_alloc`, not `generic_allocate`. ([allocators](./allocators.md))
10. **Guard `arena_popto` at `ARENA_BASE_POS`**. ([allocators](./allocators.md))
11. **Fix `dbuild.sh` path casing** (`build/debug`) and **`rm -f`** in shell scripts. ([build-and-integration](./build-and-integration.md))
12. **Ensure `data/logs/` exists** — `mkdir -p` in `run.sh` or logger init; check `g_mint_log.valid` before writing. ([build-and-integration](./build-and-integration.md))
13. **Add `default` cases to `file_open` / `file_seek` switches**. ([platform](./platform.md))
14. **Implement or remove stub time APIs** (`time_frequency`, `time_from_seconds`, `time_from_ms`). ([core-systems](./core-systems.md))
15. **Correct `time.h` clock semantics documentation** (monotonic vs wall vs elapsed). ([platform](./platform.md))
16. **Add `arena_create` null check in `main.c`**; use `GB(1)` or smaller smoke reserve. ([build-and-integration](./build-and-integration.md))
17. **Break logger ↔ time cycle** — remove `mint_log` from `mint_time_init` or add `mint_core_init()` with enforced order. ([core-systems](./core-systems.md))
18. **Add explicit `target_link_libraries(MintCore PUBLIC MintPlatform)`** in CMake. ([build-and-integration](./build-and-integration.md))
19. **Gate non-Apple CMake** with clear error or stub platform files until Linux/Windows land. ([platform](./platform.md), [build-and-integration](./build-and-integration.md))
20. **Add allocator + logger smoke tests** (CTest or extended `MintApp` scenarios) — multi-alloc overlap, pop/clear, format edge cases, commit growth. ([allocators](./allocators.md), [build-and-integration](./build-and-integration.md))
21. **Add minimal CI** — build, `mkdir -p data/logs`, run `MintApp`, assert log output. ([build-and-integration](./build-and-integration.md))
22. **Implement freelist** (design struct, implement `.c`, add to CMake, fix `b8*` signatures) when roadmap requires it. ([allocators](./allocators.md))
23. **Platform hardening** — check `clock_gettime`/`localtime_r`, improve file I/O error reporting, document `mprotect` alignment. ([platform](./platform.md))
24. **API ergonomics and hygiene** — `arena_get_pos`/mark-pop, `static` logger helpers, consolidate `ALIGN_UP`, optional decommit on clear. ([allocators](./allocators.md), [core-systems](./core-systems.md))

---

*Verify against current source before implementing. Area reports contain file:line evidence, concrete examples, and per-module task breakdowns.*
