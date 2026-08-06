# Platform Layer

OS-specific implementations under `src/foundation/platform/`. Public contracts live in `include/external/foundation/platform/` (`file.h`, `time.h`, `virtual_memory.h`). **Only macOS has a complete implementation** (`src/foundation/platform/mac/`). Windows has an empty stub file; Linux has no sources.

**Public headers** (`file.h`, `time.h`, `virtual_memory.h`) carry block-comment API docs for every public type, enum, and function (error returns, handle validity, clock domains, reserve/commit semantics). Prefer the headers as the call-site contract; this doc summarizes platform behavior and port status.

**Last reviewed:** July 18, 2026 (public header API comments; PF-T1, PF-F1–F3 Fixed).

---

## Role in the build

```
MintApp → Mint (INTERFACE) → MintCore + MintGraphics + MintPlatform
```

| Target | Platform relationship |
|--------|----------------------|
| `MintPlatform` | Compiles OS-specific `.c` files; exposes no platform-only public headers |
| `MintCore` | Calls platform symbols but does **not** `target_link_libraries(MintCore MintPlatform)` — symbols resolve when the app links `Mint` |
| `MintGraphics` | Uses `file_*` for shader loading (via File Center / program paths); links OpenGL on Apple separately from Platform |
| Unit tests | `test_platform` links MintCore + MintPlatform (`tests/platform/test_platform.c`) |

Windowing (`src/foundation/core/window.c`) is **not** in MintPlatform — GLFW lives in MintCore. There is no custom platform window API.

---

## CMake platform selection

Source: root `CMakeLists.txt` (Platform section ~lines 60–104).

### Branch logic

| Condition | `PLATFORM_SRC` | Extra link libs (MintPlatform) |
|-----------|----------------|-------------------------------|
| `APPLE` | `mac_file.c`, `mac_time.c`, `mac_virtual_memory.c` | `Cocoa`, `OpenGL` via `find_library` |
| `WIN32` | `windows_file.c`, `windows_time.c` | *(none in CMake today)* |
| `UNIX` (non-Apple) | `linux_file.c`, `linux_time.c` | *(none in CMake today)* |

Notes:

- macOS hits `APPLE` only — the `UNIX` branch is **not** taken on Darwin.
- **Windows and Linux branches omit virtual memory sources entirely.** Even after adding file/time stubs, allocators will fail to link until `*_virtual_memory.c` is added to those branches.
- `find_library(COCOA …)` and `find_library(OPENGL …)` are required on Apple at configure time. Platform file/time/VM code does **not** call Cocoa or OpenGL; OpenGL is also linked into `MintGraphics` on Apple.
- `MintPlatform` uses `target_include_directories(… PUBLIC include/external/foundation include/external PRIVATE include/internal)` and links `MintConfig` PUBLIC.

### On-disk vs CMake (July 18, 2026)

| Path | Status |
|------|--------|
| `src/foundation/platform/mac/mac_file.c` | ✅ Complete |
| `src/foundation/platform/mac/mac_time.c` | ✅ Complete |
| `src/foundation/platform/mac/mac_virtual_memory.c` | ✅ Complete (`MAP_FAILED` → `{NULL,0}`) |
| `src/foundation/platform/windows/windows_file.c` | ⚠️ **Exists but 0 bytes** — not a usable implementation |
| `src/foundation/platform/windows/windows_time.c` | ❌ Missing (CMake still lists it) |
| `src/foundation/platform/linux/` | ❌ Directory does not exist |
| `*_virtual_memory.c` for Win/Linux | ❌ Not in CMake and not on disk |

**Configure outcome:** Linux/Windows CMake configure fails (missing listed sources). An empty `windows_file.c` does not unblock Windows — `windows_time.c` is still required, and VM symbols would still be missing at link.

---

## API split: platform vs core

| Symbol | Header | Implemented in |
|--------|--------|----------------|
| `file_*`, `file_info` | `file.h` | Platform (`mac_file.c`) |
| `time_now`, `time_now_wall`, `time_to_date` | `time.h` | Platform (`mac_time.c`) |
| `mint_time_init`, `mint_now`, `time_to_s`, `time_to_ms`, `time_frequency`, `time_from_seconds`, `time_from_ms` | `time.h` | Core (`src/foundation/core/time.c`) |
| `vm_*` | `virtual_memory.h` | Platform (`mac_virtual_memory.c`) |

`Mint_Time` is `u64` nanoseconds. **Clock domain is not uniform:**

| API | Clock | Epoch-anchored? |
|-----|-------|-----------------|
| `time_now()` | `CLOCK_MONOTONIC` | **No** |
| `time_now_wall()` | `CLOCK_REALTIME` | Yes |
| `time_to_date(t)` | `localtime_r` on `t / 1e9` | Expects wall/epoch `t` |
| `file_info().last_write` | `st_mtimespec` | Yes (mtime ns) |
| `mint_now()` | delta of two `time_now()` | Monotonic elapsed |

`time.h` documents monotonic vs wall domains (**PF-T1** Fixed) — use `time_now_wall()` for `time_to_date()`.

---

## Consumers (why platform must be complete)

| Subsystem | Platform APIs used |
|-----------|-------------------|
| Logger | `file_open` / `file_write` / `file_truncate` / `file_seek` / `file_size` / `file_read` / `file_close` on `data/logs/mint.log`; `time_now_wall` + `time_to_date` for timestamps |
| File Center | `file_open` / `file_close` / `file_size` / `file_seek` / `file_read` for assets |
| Graphics program | `file_size` / `file_read` on shader handles |
| Arena / freelist | `vm_reserve`, `vm_commit`, `vm_release`; `vm_page_size()` as commit chunk from `memory_context_init` |
| Hashmap / string intern | `vm_page_size()` for arena / arena_list chunk sizing |
| Core time façade | `time_now` for `mint_time_init` / `mint_now` |

`vm_decommit` is implemented on macOS but **never called** — allocators only grow commits.

**Directory creation is not a platform API.** `file_open` with `O_CREAT` does not create parent directories. Logger bootload does **not** `mkdir` `data/logs/` (verified in `logger.c`); missing dirs → `file_open` fails → `valid = false` → writes no-op. `shell/test.sh` / manual `mkdir -p data/logs` remain required for logging.

---

## Error-handling conventions (all platforms)

Mint platform APIs generally **do not surface `errno` or OS error codes**. Callers infer failure from return values:

| Pattern | Examples |
|---------|----------|
| Boolean validity flag | `Mint_File_Handle.valid`; `file_seek` → `b8` |
| Zero = failure / empty | `file_read` / `file_write` return `0` on error; `file_tell` / `file_size` → `0`; `File_Info` all-zero when `stat` fails |
| `b8` from syscall success | `vm_commit`, `vm_decommit` → `mprotect == 0` |
| Silent no-op | `file_close` on invalid handle; `file_truncate` ignores `ftruncate` return; `vm_release` ignores `munmap` return |

Implications:

- Distinguishing EOF from read error is **not possible** (`file_read` returns `0` for both EOF and `read == -1`).
- Failed `file_open` sets `valid = false`; **`handle` field still holds `(u64)-1`** (POSIX `fd == -1` widened).
- Logger does not disable itself when open fails (`enabled` stays true; writes hit invalid handle → no-op).
- Allocators check `vm_reserve` NULL and `vm_commit` failure (July 18 hardening).

---

## macOS — file (`mac_file.c`)

POSIX: `<fcntl.h>`, `<unistd.h>`, `<sys/stat.h>`.

### Types

- `Mint_File_Handle`: `{ u64 handle; u8 valid; File_Mode mode; }` — `handle` stores the integer file descriptor cast to `u64`; `mode` echoes `file_open`.
- `File_Info`: `{ u64 size; Mint_Time last_write; b8 exists; b8 is_directory; }`

### Per-API behavior

| API | macOS implementation | Success | Failure / edge cases |
|-----|---------------------|---------|----------------------|
| `file_open(path, mode)` | `open(path, flags, 0644)` | `valid = true`, `handle = fd` | `fd == -1` → `valid = false`, handle still `(u64)-1` |
| `file_close(handle*)` | `close(fd)` | Clears handle to `(u64)-1`, `valid = 0` | No-op if `NULL` or `!valid`; **`close` return ignored** |
| `file_read(handle, buf, size)` | `read(fd, buf, size)` | `(u64)bytes` (may be `< size`) | `0` if `!valid`, `buf == NULL`, or `read < 0` (also `0` at EOF) |
| `file_write(handle, buf, size)` | `write(fd, buf, size)` | `(u64)bytes` | `0` if invalid/null or `write < 0` |
| `file_truncate(handle, size)` | `ftruncate(fd, (off_t)size)` | Sets length (shrink discards; grow zero-fills) | No-op if invalid; **return ignored**; **cursor not moved** (header-documented) |
| `file_seek(handle, offset, mode)` | `lseek(fd, offset, whence)` | `true` if result `!= -1` | `false` if invalid; no `default` in switch |
| `file_tell(handle)` | `lseek(fd, 0, SEEK_CUR)` | `(u64)offset` | `0` if invalid or lseek fails (**ambiguous** vs real offset 0) |
| `file_size(handle)` | tell → seek END → tell → restore BEGIN | file byte length | Seek failures **unchecked**; restore may move cursor incorrectly if initial tell failed |
| `file_info(path)` | `stat(path, &st)` | `exists`, `size`, `is_directory`, `last_write` | Zeroed struct if `stat != 0` |

### `File_Mode` → POSIX flags

| Mode | Flags |
|------|-------|
| `FILE_READ` | `O_RDONLY` |
| `FILE_WRITE` | `O_WRONLY \| O_CREAT \| O_TRUNC` |
| `FILE_READ_WRITE` | `O_RDWR \| O_CREAT` |
| `FILE_WRITE_APPEND` | `O_WRONLY \| O_CREAT \| O_APPEND` |

Created files: mode `0644` (owner RW, group/other R) per header comment.

### `file_info` portability note

Uses **`st.st_mtimespec`** (BSD/macOS `stat` field). Linux typically exposes `st_mtim` (`timespec`); a Linux port must not copy this line verbatim. `last_write` is **`tv_sec * 10⁹ + tv_nsec`** (absolute ns, wall-clock mtime).

### macOS-specific details

- No `O_BINARY` — not needed on Unix.
- Paths passed through unchanged (UTF-8 assumed; no wide-char layer).
- No directory creation — parent dirs for `O_CREAT` must exist.

---

## macOS — time (`mac_time.c`)

POSIX: `<time.h>` (`clock_gettime`, `localtime_r`).

### Per-API behavior

| API | Clock / call | Return | Checks |
|-----|--------------|--------|--------|
| `time_now()` | `CLOCK_MONOTONIC` | `tv_sec * 10⁹ + tv_nsec` | **`clock_gettime` return not checked** |
| `time_now_wall()` | `CLOCK_REALTIME` | same encoding | return not checked |
| `time_to_date(wall_time)` | `localtime_r(&seconds, &tm)` | `Mint_Date_Time` (month 1–12, year calendar) | return not checked; **local timezone** |

Core layer (`src/foundation/core/time.c`):

- `mint_time_init()` — sets `g_start_time = time_now()` (monotonic baseline).
- `mint_now()` — `time_now() - g_start_time`.
- `time_to_s` / `time_to_ms` — divide by `1e9` / `1e6`.
- `time_frequency()` — returns `1000000000ull` (ns tick rate).
- `time_from_seconds` / `time_from_ms` — convert with `<= 0` → `0` clamp.

Covered by `test_platform` (monotonic non-decreasing, wall > 0, conversions, date fields from **wall** time).

---

## macOS — virtual memory (`mac_virtual_memory.c`)

POSIX: `<sys/mman.h>`, `<unistd.h>` (`mmap`, `mprotect`, `munmap`, `getpagesize`).

Reserve/commit/release model matches Windows `VirtualAlloc`-style usage in arena/freelist allocators.

### Per-API behavior

| API | Implementation | Notes |
|-----|----------------|-------|
| `vm_reserve(size)` | `mmap(…, PROT_NONE, MAP_PRIVATE \| MAP_ANON, …)` | **`MAP_FAILED` → `{NULL, 0}`** (fixed July 18). |
| `vm_commit(ptr, size)` | `mprotect(ptr, size, PROT_READ \| PROT_WRITE)` | `true` if `mprotect == 0`. No NULL guard. Region must lie in a prior reserve; ptr/size should be page-aligned. |
| `vm_decommit(ptr, size)` | `mprotect(ptr, size, PROT_NONE)` | Success `b8`. **Unused by allocators.** |
| `vm_release(ptr, size)` | `munmap` after NULL/zero-size guard | **Void — `munmap` errors ignored.** Must match prior `mmap` size/base. |
| `vm_page_size()` | `getpagesize()` | Apple Silicon often **16384**; Intel macOS often **4096**. |
| `vm_granularity()` | `getpagesize()` | Same as page size on macOS (Windows allocation granularity may differ). |

### Allocator coupling

```text
arena_create / freelist_create:
  1. block = vm_reserve(reserve_size)   // MAP_FAILED → NULL
  2. if (!block.data) return NULL
  3. vm_commit(ptr, initial_commit_size) // failure → release + NULL
  …
  arena_alloc / freelist_alloc (growth):
  vm_commit(page, delta) at commit_pos boundary
  …
  destroy:
  vm_release(ptr, reserved_size)
```

`memory_context_init` uses `vm_page_size()` as the **commit chunk size** for 1 GiB arena, 15 MiB scratch, and 2 GiB freelist.

---

## Window vs platform

| Concern | Location | Backend |
|---------|----------|---------|
| File, time, VM | MintPlatform | POSIX (mac) |
| Window, GL context | MintCore `window.c` | GLFW 3 (`find_package(glfw3 CONFIG REQUIRED)`) |

No platform abstraction wraps GLFW. Porting windowing means satisfying GLFW on the target OS, not implementing `mint_window_*` in `src/foundation/platform/`.

---

## Tests (`tests/platform/test_platform.c`)

| Covered | Not covered |
|---------|-------------|
| `vm_reserve` / commit / write / decommit / release | Forced `MAP_FAILED` / OOM |
| Round-trip write/read, seek BEGIN, tell, truncate+size, `file_info` | Invalid path open, seek failures, append mode, truncate error, cursor-past-EOF after shrink |
| `time_now` non-decreasing, wall, `mint_now`, conversions, `time_to_date(wall)` | Misuse `time_to_date(time_now())`, `clock_gettime` failure |

---

## Known bugs (platform layer — July 18, 2026)

### Fixed (architecture P0)

| ID | Status | One-line note |
|----|--------|---------------|
| **PF-T1** | **Fixed** | `time.h` docs split monotonic vs wall; do not pass `time_now()` to `time_to_date` |
| **PF-F1** | **Fixed** | `file_size` checks seek/tell failures |
| **PF-F2** | **Fixed** | `file_truncate` checks `ftruncate` (still `void` — failure not reported to caller) |
| **PF-F3** | **Fixed** | open/seek switches have `default` (invalid enum rejected) |
| P-1 / MAP_FAILED | **Fixed** | `vm_reserve` returns `{NULL, 0}` on `MAP_FAILED` |
| P-2 reserve checks | **Fixed** | arena/freelist create NULL-check + release on commit fail |
| Time stubs | **Fixed** | `time_frequency` / `time_from_*` in `time.c` |

### Open

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| **PF-B1** / **PL-1** | **Blocker** | CMake + missing sources | Linux tree absent; Windows empty/missing files. |
| **PL-2** | **Blocker** | Win/Linux CMake | No `*_virtual_memory.c` — allocators cannot link off macOS. |
| **PF-F4** | **Low** | `mac_file.c` `file_close` | `close()` return ignored; handle always invalidated. |
| **PF-F5** | **Low** | `file.h` contract | Read/tell cannot distinguish EOF/error from zero. |
| **PF-F6** | **Port** | `mac_file.c` `file_info` | `st_mtimespec` not portable to Linux (`st_mtim`). |
| **PF-T2** | **Low** | `mac_time.c` | `clock_gettime` / `localtime_r` unchecked. |
| **PF-V1** | **Low** | `mac_virtual_memory.c` | `munmap` errors ignored in `vm_release`. |
| **PF-V2** | **Info** | allocators | `vm_decommit` unused — RSS never shrinks via platform API. |

---

## Cross-platform port checklist

Priority from `plan.txt`: **Windows first** (author has no Linux machine). Both non-Apple paths need the same symbol set for link success.

### 1. CMake

- [ ] Replace empty `windows_file.c` with a real implementation; add `windows_time.c` + `windows_virtual_memory.c` to `WIN32` `PLATFORM_SRC`.
- [ ] Add `linux_file.c`, `linux_time.c`, `linux_virtual_memory.c` under `src/foundation/platform/linux/`.
- [ ] Declare any extra libs per OS (Windows: no Cocoa; OpenGL/GLFW already on Core/Graphics).
- [ ] Keep `elseif(UNIX)` as non-Apple Linux (current structure is correct).

### 2. File port (`file.h` contract)

- [ ] Implement all 10 functions with identical signatures and return conventions.
- [ ] Map `File_Mode` to OS open/create flags; add `default` / assert for invalid enums.
- [ ] Preserve `0644`-equivalent default ACL/attributes where applicable.
- [ ] `file_info`: populate `last_write` as **ns since epoch**; use OS-specific metadata (`GetFileAttributesEx`, `stat` + `st_mtim` on Linux).
- [x] Prefer checking truncate/seek syscall returns (PF-F1/F2 Fixed on macOS).
- [ ] Handle invalid paths without crashing; match `valid` / zero-return semantics.

### 3. Time port (`time.h` platform subset)

- [ ] `time_now` — monotonic ns (`QueryPerformanceCounter` + frequency on Windows, `CLOCK_MONOTONIC` on Linux).
- [ ] `time_now_wall` — wall ns (`CLOCK_REALTIME` / `GetSystemTimePreciseAsFileTime`).
- [ ] `time_to_date` — local calendar fields; thread-safe (`localtime_r` / Win32 `_localtime64_s`).
- [ ] Check syscall return values (macOS currently does not).
- [x] Fix or rewrite `Mint_Time` header docs to split monotonic vs wall domains (PF-T1 Fixed).

### 4. Virtual memory port (`virtual_memory.h`)

- [ ] **Windows:** `VirtualAlloc` reserve/commit/decommit/release; `vm_page_size` / `vm_granularity` via `GetSystemInfo` (**granularity may differ from page size**).
- [ ] **Linux:** Same mmap/mprotect model as macOS; verify `MAP_ANONYMOUS` vs `MAP_ANON`.
- [ ] Keep `MAP_FAILED` / NULL contract; allocators already check.
- [ ] **`vm_decommit`:** implement for API parity even if unused.

### 5. Integration smoke tests

- [ ] Configure + link `MintApp` on target OS.
- [ ] Create `data/logs/`; verify logger timestamps (wall clock).
- [ ] Run from repo root; File Center / shaders load.
- [ ] Exercise allocator growth commits.
- [ ] Extend `test_platform` for invalid open, truncate+cursor, wall-vs-mono date misuse.

### 6. Out of scope for MintPlatform (but required to run)

- [ ] GLFW on target (MintCore).
- [ ] OpenGL loader (GLAD) + driver — MintGraphics.
- [ ] Runtime paths: CWD, shader paths, log directory (see `build-and-dev.md`).

---

## Planned work (`plan.txt`)

- Windows platform before Linux (hardware constraint).
- Expand window API beyond GLFW wrapper (would still likely sit in Core unless split).
- Future pipelines (circle, particles) may want compute shaders on capable platforms — separate from file/time/VM port.

---

## Known gaps summary

| Gap | Impact |
|-----|--------|
| Incomplete Win/Linux sources (empty stub / missing files / no VM) | **Build fails** off macOS |
| ~~PF-T1 / PF-F1–F3~~ | **Fixed** July 18, 2026 |
| `st_mtimespec` | Linux port must adapt |
| No errno / error strings | Harder debugging on all platforms |
| Cocoa/OpenGL on MintPlatform unused by file/time/VM | Harmless but confusing |
| Logger mkdir | **L-4 Fixed** in core logger (still no generic platform mkdir API) |

When adding a platform, implement **every symbol** in `file.h`, platform subset of `time.h`, and `virtual_memory.h` referenced by Core, allocators, File Center, and Graphics.
