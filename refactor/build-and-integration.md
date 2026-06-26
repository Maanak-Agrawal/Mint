# Build & Integration — Refactor Analysis

## Summary

Mint builds and runs on **macOS** today via CMake + Ninja (`MintCore`, `MintPlatform`, `MintApp`). The shell scripts are the primary developer entry point, but they have **confirmed bugs** (path casing, brittle `rm`), **no error handling**, and **no runtime setup** for required directories. Cross-platform CMake branches reference **missing source trees** (Linux/Windows), so configure fails off macOS. Integration is held together by **implicit link-time coupling** (core calls platform symbols with no `target_link_libraries(MintCore MintPlatform)`), a **manual `data/logs/` prerequisite**, and a **smoke-test `main.c`** that does not validate init failures. Several planned modules (`freelist`, `headers/internal/`, glad/OpenGL) are absent from the build graph.

Verified locally (June 2026): fresh `cmake -B build/debug && ninja -C build/debug` succeeds; `MintApp` exits 0 with or without `data/logs/`, but logging is **silently disabled** when the directory is missing.

---

## Confirmed bugs (dbuild.sh casing, etc.)

### 1. `shell/dbuild.sh` — CMake vs Ninja path casing

```7:7:shell/dbuild.sh
ninja -C build/Debug
```

CMake configures into `build/debug` (lowercase) on line 3. Ninja is invoked with `build/Debug` (capital **D**). On macOS default APFS (case-insensitive) this works because both paths resolve to the same directory. On **case-sensitive** filesystems (typical Linux ext4, CI runners, some external drives) Ninja fails with “directory not found” unless the path matches exactly. `shell/build.sh` is consistent (`build/release` for both steps).

### 2. `shell/dbuild.sh` / `shell/build.sh` — `rm` without `-f`

Both scripts start with `rm compile_commands.json`. When the symlink/file does not exist (first clone, clean tree), `rm` prints an error and exits non-zero. Because scripts lack `set -e`, the build continues — but the error is noisy and would abort under stricter wrappers.

### 3. `data/logs/` — silent logging failure

`mint_logger_init()` opens a hard-coded path:

```10:14:src/core/logger.c
void mint_logger_init()
{
    g_mint_log = file_open("data/logs/mint.log", FILE_READ_WRITE);
    file_truncate(g_mint_log);
    mint_log("Initialized Logger");
}
```

`file_open` uses `O_CREAT`, which creates the **file** but not **parent directories** (`mac_file.c`). If `data/logs/` does not exist, `open()` fails, `handle.valid = false`, and all subsequent `mint_log` / `file_write` calls no-op. The app still exits 0 — confirmed by running `MintApp` with no `data/` tree.

Neither `shell/run.sh` nor the build scripts create `data/logs/`. Only the manual workflow in `.ai/knowledge/build-and-dev.md` documents `mkdir -p data/logs`.

### 4. `src/client/main.c` — no NULL check after `arena_create`

```15:27:src/client/main.c
    Arena* arena = arena_create(1048 * 1048 * 1048, vm_page_size()); 
    ...
    arena_destroy(arena);
```

`arena_create` can return `NULL` (commit failure in `arena.c`). `main` dereferences and passes it to `arena_destroy` unconditionally. Combined with `vm_reserve` not checking `mmap` failure (`MAP_FAILED`), a failed 1 GiB reservation can crash or corrupt.

### 5. CMake — Linux/Windows sources referenced but missing

Simulated `cmake -DCMAKE_SYSTEM_NAME=Linux` fails at configure:

```
Cannot find source file: src/platform/linux/linux_file.c
No SOURCES given to target: MintPlatform
```

Only `src/platform/mac/` exists. Windows branch lists `windows_file.c` / `windows_time.c` with the same failure mode. Linux branch also omits `linux_virtual_memory.c` even though arena requires `vm_*` symbols.

### 6. `freelist` — public API with no linkable implementation

`headers/external/allocators/freelist.h` declares a full API. `src/allocators/freelist.c` is a stub (includes only). **`freelist.c` is not listed in `CMakeLists.txt`**, so any future caller would get link errors. Git shows active WIP on freelist headers.

### 7. `headers/external/allocators/arena.h` — broken `arallocate_n` macro

```6:6:headers/external/allocators/arena.h
#define arallocate_n(arena, T, n, flags) ((T*)generic_allocate(arena, sizeof(T) * (n), alignof(T), (flags)))
```

Passes `Arena*` to `generic_allocate`, which expects `Generic_Allocator*`. `main.c` uses the `allocate()` macro (correct path) so the smoke test does not hit this, but any code using `arallocate_n` will miscompile or crash.

---

## Build/portability risks

| Risk | Detail |
|------|--------|
| **macOS-only in practice** | Only Apple platform sources exist; Linux/Windows CMake branches are broken at configure time. |
| **Hard-coded `gcc`** | All shell scripts pass `-DCMAKE_C_COMPILER=gcc`. On macOS, `/usr/bin/gcc` is typically a **Clang shim** (verified: Apple clang 21). On Linux CI images without `gcc` installed, configure fails. No `clang` fallback or compiler detection. |
| **Ninja required, not declared** | Scripts assume Ninja generator; no Makefile fallback or prerequisite check. |
| **Cocoa/OpenGL `REQUIRED` on Apple** | `find_library(COCOA)` and `find_library(OPENGL)` are `REQUIRED` but **never linked**. Configure pays the cost and could fail on stripped SDK environments; linkage provides no benefit yet. |
| **Static link order fragility** | `MintApp` links `MintPlatform` then `MintCore`. `MintCore` object files call platform symbols (`file_open`, `vm_reserve`, `time_now`) but there is no `target_link_libraries(MintCore PRIVATE MintPlatform)`. Today `main.o` references platform symbols directly, which pulls both archives; a client that only calls core APIs without touching platform headers may fail to link on some toolchains without `--start-group` / reordering. |
| **No CI** | No `.github/` workflows or other automation; regressions (dbuild casing, missing dirs) are caught only manually. |
| **`.ai/` gitignored** | Knowledge base (including build docs) is not in the repo for all clones; agents rely on local `.ai/knowledge/` or stale copies. |
| **Vendored deps orphaned** | `external/glad/` and `external/stb_image.h` are not referenced in `CMakeLists.txt`; future renderer work must wire them in. |
| **Undeclared time helpers** | `time_frequency`, `time_from_seconds`, `time_from_ms` are declared in `time.h` with no `.c` implementation. Any new caller will fail at link time. |

---

## Integration issues (init order, missing dirs, CMake gaps)

### Init order in `main.c`

```12:13:src/client/main.c
    mint_logger_init();
    mint_time_init();
```

Order is **correct**: `mint_time_init()` calls `mint_log()` (`time.c`), which requires the logger/file handle. Reversing these would log to an uninitialized handle.

Full runtime dependency chain:

```
mint_logger_init  →  file_open (platform)  →  needs data/logs/
mint_time_init    →  time_now (platform) + mint_log (core)
arena_create      →  vm_reserve/vm_commit (platform)
mint_log (final)  →  time_now_wall, time_to_date (platform)
```

### Missing directories and files

| Path | Status | Impact |
|------|--------|--------|
| `data/logs/` | Not in repo; not created by scripts | Logger silently disabled |
| `headers/internal/` | Referenced in CMake, directory absent | Harmless today (no includes); confusing for new internal headers |
| `src/platform/linux/` | Missing | Linux configure fails |
| `src/platform/windows/` | Missing | Windows configure fails |
| `src/allocators/freelist.c` | Stub, not in CMake | API/implementation gap |
| `compile_commands.json` | Gitignored; created by build scripts | IDE tooling depends on running a build script first |

### CMake structural gaps

- **No umbrella `Mint` library** — commented-out `target_link_libraries` blocks describe the intended `Mint` / `MintGame` split; today consumers must know to link both `MintCore` and `MintPlatform` manually.
- **No `install()` targets** — binaries and static libs stay in `build/` only.
- **No test target** — validation is running `MintApp` by hand; no CTest integration.
- **No `CMAKE_EXPORT_COMPILE_COMMANDS` in CMakeLists** — only enabled via script CLI flag.
- **`MintPlatform` include dirs are all `PRIVATE`** — correct for hiding platform internals, but means only `MintCore`'s `PUBLIC headers/external` propagates to `MintApp`; platform headers are never directly included by design.
- **`plan.txt` out of sync** — still lists arena under “Todo” though `6d8a586` / `bc6539a` delivered working (buggy) arenas; roadmap doc in `.ai/knowledge/roadmap-and-status.md` is more accurate.

### `main.c` as integration harness

Current smoke test behavior:

1. Inits logger and time (logs if `data/logs/` exists).
2. Creates a **~1.15 GiB** arena (`1048³` bytes — likely `1024` intended).
3. Allocates `u64`, writes bit pattern, `arena_clear`, reallocates with `MINT_ALLOCATION_NONE`, logs **uninitialized** value (expected `1073741823` for the stale bits).
4. Tears down arena and logger.

Gaps as a harness: no return-code failure on init errors, no log file verification, no coverage of freelist/strings/containers, no platform abstraction test beyond happy path.

---

## Improvements

### Shell scripts

- Use **`build/debug` consistently** in `dbuild.sh` (one-character fix, high value).
- Replace `rm compile_commands.json` with **`rm -f compile_commands.json`**.
- Add **`set -euo pipefail`** and verify `cmake`/`ninja` exist before running.
- **`mkdir -p data/logs`** in `run.sh` (or a shared `shell/common.sh`) before launching `MintApp`.
- Optionally **`cd` to repo root** via `$(dirname "$0")/..` so scripts work from any cwd.
- `run.sh`: offer **`--build`** flag or auto-invoke `dbuild.sh` when binary missing (today prints “No executable found.”).
- Consider symlinking with **`ln -sf`** to avoid failure if link already exists.

### CMake

- Add **`target_link_libraries(MintCore PUBLIC MintPlatform)`** (or enable the commented `Mint` aggregate target) so dependency direction is explicit and link order is robust.
- Guard non-Apple platforms with **`if(EXISTS ...)`** or `#error` with a clear message until Linux/Windows sources land; alternatively `return()` early on unsupported platforms.
- Add **`freelist.c` to `MintCore`** when implementation lands; until then, remove or gate the public header to avoid false API promises.
- Create **`headers/internal/`** (even empty `.gitkeep`) or remove the include path until needed.
- Demote Cocoa/OpenGL to **`OPTIONAL`** or remove `find_library` until renderer work starts.
- Add **`CMakePresets.json`** for debug/release presets (`.gitignore` already anticipates user preset overrides).
- Add **`enable_testing()`** + a minimal `add_test` invoking `MintApp` with `WORKING_DIRECTORY` set and fixture dir creation.
- Wire **`external/glad/glad.c`** behind a `MINT_RENDERER` option when renderer milestone begins.

### Runtime / logging integration

- **`file_open` or `mint_logger_init`**: create parent directories (`data/logs/`) or document+fatal on failure.
- **`mint_log`**: skip formatting/writes when `!g_mint_log.valid` (or stderr fallback) so failures are visible during development.
- Add **`data/logs/.gitkeep`** or a **`scripts/setup.sh`** that prepares runtime dirs (logs remain gitignored via `*.log`).

### Client / developer experience

- Replace magic **`1048`** with **`1024`** or a named constant; reduce default reservation for smoke test (e.g. 64 MiB) to avoid VM exhaustion on constrained machines.
- Check **`arena_create` return value** in `main.c`; exit non-zero on failure.
- Add **CI** (GitHub Actions): `mkdir -p data/logs`, `shell/build.sh`, run `MintApp`, assert `mint.log` contains expected strings.

---

## Suggested refactor tasks

Priority-ordered, scoped to build and integration (implementation bugs in arena/logger are cross-referenced but owned by other area reports).

| P | Task | Rationale |
|---|------|-----------|
| P0 | Fix `dbuild.sh`: `ninja -C build/debug` | Unblocks Linux/case-sensitive builds |
| P0 | `rm -f` + `set -e` in all `shell/*.sh` | Clean first-run; fail fast on errors |
| P0 | `mkdir -p data/logs` in `run.sh` or logger init | Eliminates silent logging failure |
| P1 | Explicit **`MintCore` → `MintPlatform` CMake link** | Correct dependency graph; stable static linking |
| P1 | Gate or stub **non-Apple CMake** branches | Clear configure errors vs missing-file cascade |
| P1 | Add **minimal CI** (build + run + log assertion) | Catches script and integration regressions |
| P2 | **`CMakePresets.json`** (Debug/Release) | IDE and agent onboarding without reading scripts |
| P2 | **`enable_testing()`** + smoke test target | Formalizes `main.c` harness |
| P2 | Create **`headers/internal/`** or drop CMake path | Removes false expectation of internal headers |
| P2 | Add **freelist to CMake** when implementation exists; until then mark API experimental | Aligns build graph with headers |
| P3 | **`install()` rules** for `MintApp` and libs | Packaging / downstream consumption |
| P3 | Script **repo-root detection** | Robust `run.sh` from any directory |
| P3 | Compiler **auto-detect** (cc/clang/gcc) with override env var | Portability beyond macOS Clang-shim-gcc |
| P3 | Demote/remove unused **Cocoa/OpenGL `find_library`** | Faster configure; fewer headless-mac edge cases |
| P3 | Wire **glad** behind optional renderer target | Prepares Scene/Renderer milestone from `plan.txt` |

---

*Generated from source inspection and local build/run verification. Cross-check with `.ai/knowledge/build-and-dev.md` and `roadmap-and-status.md` — those docs already track several of these items; this report consolidates build/integration scope for the refactor series.*
