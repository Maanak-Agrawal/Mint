# Platform — Refactor Analysis

Scope: macOS implementations (`src/platform/mac/mac_file.c`, `mac_time.c`, `mac_virtual_memory.c`) and public headers (`headers/external/core/file.h`, `time.h`, `virtual_memory.h`). Cross-checked against `CMakeLists.txt`, `src/allocators/arena.c`, `src/core/time.c`, and `src/core/logger.c`.

---

## Summary

The macOS platform layer is a thin POSIX wrapper that is **functional for the current MintApp smoke path** (logger file I/O, monotonic timing, arena VM). It is **not production-hardened**: several APIs collapse errors into `0`/`false`, `vm_reserve` does not surface `MAP_FAILED`, and three `time.h` symbols have no implementation anywhere in the tree.

The largest **contract-level** problem is inconsistent `Mint_Time` semantics: `time.h` documents nanoseconds since Unix epoch, but `time_now()` returns monotonic nanoseconds. Downstream code (`mint_now`, arena timing) relies on the monotonic interpretation; `time_to_date` and `file_info().last_write` require wall-clock epoch ns.

CMake references **Linux and Windows platform files that do not exist**. The Windows branch omits virtual memory entirely, so `arena_create` cannot work there even after file/time stubs are added.

---

## Confirmed bugs

### 1. `vm_reserve` returns `MAP_FAILED` as a normal pointer

`mmap` failure is not checked. On failure, `data` is `(void*)-1` and `size` is still set to the requested size — callers cannot distinguish success from failure without knowing the sentinel.

```6:19:src/platform/mac/mac_virtual_memory.c
VM_Block vm_reserve(u64 size)
{
    VM_Block block = {0};
    void* data = mmap(
        NULL, // Get memory from anywhere
        size, // how much we want
        PROT_NONE, // touching reserved (but not committed) memory crashes 
        MAP_PRIVATE | MAP_ANON, // Memory belongs to only Mint processes and is not file backed
        -1, // ignored
        0
    );
    block.size = size;
    block.data = data;
    return block;
}
```

**Downstream impact:** `arena_create` uses `.data` directly with no sentinel check:

```27:28:src/allocators/arena.c
    // reserve memory
    Arena* arena = vm_reserve(reserve_size).data;
```

If reserve fails, `vm_commit` on `(void*)-1` fails and `arena_create` returns `NULL`, but the failed mapping is never released and callers get no explicit error reason. If a future caller dereferences `data` before commit, it invokes undefined behavior.

**Fix direction:** Check `data == MAP_FAILED`, set `data = NULL` (or add `VM_Block.valid`), document the contract in `virtual_memory.h`.

---

### 2. Three `time.h` APIs are declared but never defined

`time_frequency`, `time_from_seconds`, and `time_from_ms` appear only in the header. They are not implemented in `mac_time.c` or `src/core/time.c`. Any call site will fail at link time.

```39:67:headers/external/core/time.h
/*
 *  Ticks per second (resolution)
 */
Mint_Time time_frequency();
// ...
Mint_Time time_from_seconds(f64 s);
// ...
Mint_Time time_from_ms(f64 ms);
```

**Fix direction:** Implement in `time.c` (portable) or `mac_time.c` (if OS-specific), or remove/stub behind a feature macro until needed.

---

### 3. `Mint_Time` header comment contradicts `time_now()` behavior

The typedef comment claims all `Mint_Time` values are epoch-based; `time_now()` uses `CLOCK_MONOTONIC`, which is **not** anchored to the Unix epoch.

```4:8:headers/external/core/time.h
/*
 *  Mint_Time represents nanoseconds since Unix epoch
 *
 *  All conversion helpers assume the value is a valid Mint_Time.
 */
typedef u64 Mint_Time;
```

```7:13:src/platform/mac/mac_time.c
Mint_Time time_now()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    Mint_Time time =  (Mint_Time)ts.tv_sec * 1000000000
                    + (Mint_Time)ts.tv_nsec;
    return time;
}
```

`mint_now()` subtracts two monotonic samples in `time.c` — correct only if `time_now()` is monotonic. Passing `time_now()` into `time_to_date` would produce meaningless calendar dates.

**Fix direction:** Split typedef documentation by clock domain (monotonic vs wall), or rename APIs (`time_now_mono` / `time_now_epoch`) to make misuse harder.

---

### 4. `file_open` / `file_seek` switches lack `default` — undefined behavior on invalid enum

If `mode` or `whence` is not a valid enumerator (corrupt value, bad cast), `flag` / `whence` are uninitialized before the POSIX call.

```8:23:src/platform/mac/mac_file.c
    u32 flag;
    switch(mode)
    {
        case FILE_READ:
            flag = O_RDONLY;
            break;
        case FILE_WRITE:
            flag = O_WRONLY | O_CREAT | O_TRUNC;
            break;
        case FILE_READ_WRITE:
            flag = O_RDWR | O_CREAT;
            break;
        case FILE_WRITE_APPEND:
            flag = O_WRONLY | O_CREAT | O_APPEND;
            break;
    }
```

```103:116:src/platform/mac/mac_file.c
    int whence;

    switch(mode)
    {
        case FILE_SEEK_END:
            whence = SEEK_END;
            break;
        case FILE_SEEK_BEGIN:
            whence = SEEK_SET;
            break;
        case FILE_SEEK_CURRENT:
            whence = SEEK_CUR;
            break;
    }
```

**Fix direction:** Add `default: return invalid handle / false` branches.

---

## Likely bugs / risks (MAP_FAILED, error propagation, stat edge cases)

### Virtual memory

| Risk | Evidence | Consequence |
|------|----------|-------------|
| `vm_release` ignores `munmap` failure | `munmap(ptr, size);` with no return check (`mac_virtual_memory.c:40-43`) | Silent leak of VA; double-release attempts undetected |
| No `size == 0` guard on `vm_reserve` | `mmap(..., size, ...)` with caller-supplied `size` | Zero-length `mmap` behavior is implementation-defined; may return `MAP_FAILED` or a non-releasable mapping |
| `mprotect` alignment requirements undocumented | `vm_commit` / `vm_decommit` pass `ptr` and `size` straight through | macOS `mprotect(2)` requires page-aligned `addr`; misaligned callers get `EINVAL` with no guidance in `virtual_memory.h` |
| `vm_granularity()` equals page size | Both call `getpagesize()` (`mac_virtual_memory.c:45-53`) | Correct on macOS today; on Windows granularity is typically 64 KiB — porters must not copy this blindly |

### File I/O

| Risk | Evidence | Consequence |
|------|----------|-------------|
| Read/write errors indistinguishable from “wrote/read 0 bytes” on some paths | `if (bytes < 0) return 0;` (`mac_file.c:61-63`, `78-80`) | Valid for `read` (0 = EOF), but **errors also return 0** — callers cannot tell `EINTR`/`EIO` from EOF without extending the API |
| `file_truncate` swallows errors | `ftruncate(fd, 0);` no return check (`mac_file.c:92-93`), API is `void` | Logger's `file_truncate(g_mint_log)` after open can fail silently if handle invalid or fd not truncatable |
| `file_size` ignores seek failures | `file_seek` return values discarded (`mac_file.c:147-150`) | On non-seekable fds (pipes, some devices), size may read as `0` and cursor may not restore |
| `file_tell` returns `0` on error | `if (result == -1) return 0;` (`mac_file.c:132-135`) | Indistinguishable from position zero |
| No `path == NULL` guard | `file_open`, `file_info` dereference `path` without check | Undefined behavior if callers pass null |
| `st_mtimespec` is Apple/BSD-specific | `st.st_mtimespec.tv_sec` / `tv_nsec` (`mac_file.c:170-171`) | Linux port must use `st_mtim`; Windows needs `GetFileTime` — not a macOS bug, but a portability trap |
| `stat` follows symlinks | Uses `stat`, not `lstat` | `file_info` reports target metadata; symlinks themselves are invisible |
| Directory `size` semantics | `info.size = (u64)st.st_size` for all existing paths (`mac_file.c:166-167`) | Directory `st_size` is not meaningful on POSIX; consumers may misinterpret |
| `umask` alters create mode | `open(path, flag, 0644)` (`mac_file.c:26`) | Actual permissions are `0644 & ~umask`; header promises “owner RW, others R” but OS policy can narrow |

### Time

| Risk | Evidence | Consequence |
|------|----------|-------------|
| `clock_gettime` return unchecked | No error branch in `time_now` / `time_now_wall` (`mac_time.c:10`, `19`) | On failure, returns uninitialized or partial `timespec` content |
| `localtime_r` return unchecked | `localtime_r(&seconds, &date);` (`mac_time.c:29`) | On failure, returns uninitialized `Mint_Date_Time` |
| Sub-second loss in `time_to_date` | `time_t seconds = (time_t)(wall_time / 1000000000);` (`mac_time.c:27`) | Fractional seconds discarded; may be intentional but is undocumented |
| `time_t` truncation | Wall ns cast to `time_t` before `localtime_r` | Times beyond `time_t` range (year 2038 on 32-bit `time_t`) wrap or produce incorrect dates |

### Error propagation into core (not platform `.c`, but platform API shape enables it)

`mint_logger_init` does not check `file_open` success before `file_truncate` / `file_write`:

```10:14:src/core/logger.c
void mint_logger_init()
{
    g_mint_log = file_open("data/logs/mint.log", FILE_READ_WRITE);
    file_truncate(g_mint_log);
    mint_log("Initialized Logger");
}
```

With the current file API (no errno, no error enum), core code cannot recover or report why logging failed.

---

## Improvements

### API design

1. **Structured errors** — Add `Mint_File_Result` / `Mint_VM_Result` (or thread-local `mint_last_error()`) instead of overloading `0` and `false`.
2. **`VM_Block` validity flag** — Mirror `Mint_File_Handle.valid` so `vm_reserve` failures are explicit without pointer sentinel knowledge.
3. **`vm_release` → `b8`** — Propagate `munmap` status; consider `vm_release` calling `munmap` only when `ptr != NULL && ptr != MAP_FAILED`.
4. **Retry on `EINTR`** — Wrap `read`, `write`, `open`, `close`, `lseek`, `ftruncate` in a small POSIX helper loop.
5. **Short-write loop** — `file_write` could loop until all bytes are written or a non-recoverable error occurs (matches expectations of a “write N bytes” API).
6. **`file_info` richness** — Consider `lstat` variant, symlink bit, `exists` vs “permission denied”, and skipping `size` for directories.
7. **Header documentation pass** — Document per-function clock domain for `Mint_Time`, `mprotect` alignment requirements for `vm_commit`, and `MAP_FAILED` handling for `vm_reserve`.
8. **Complete time helpers** — `time_from_seconds` / `time_from_ms` are trivial `f64` multiply; `time_frequency` can return `1_000_000_000` for ns-based clocks or query `clock_getres`.

### Code quality (mac implementations)

1. **Consistent invalid sentinels** — `file_close` sets `handle->valid = 0` (`mac_file.c:49`) while other paths use `false`; harmless but inconsistent.
2. **Include style** — `#include<fcntl.h>` missing space after `#include` (minor, differs from other files).
3. **Redundant typedefs in `mac_time.c`** — `typedef struct timespec timespec;` (`mac_time.c:4-5`) is unnecessary in C17.
4. **`vm_page_size` caching** — `getpagesize()` on every call is cheap but could be cached at init if hot-path sensitive.

### Testing gaps

No platform unit tests were found. High-value tests:

- `file_open` failure (missing path, permission denied)
- `file_info` on file, directory, missing path
- `vm_reserve` + `vm_commit` + touch memory + `vm_release` round-trip
- `vm_reserve` with absurdly large size (expect graceful failure)
- `time_to_date(time_now_wall())` sanity check vs known epoch second

---

## Cross-platform gaps (CMake vs missing linux/windows)

### CMake references non-existent sources

```35:57:CMakeLists.txt
if (APPLE)
    set(PLATFORM_SRC
        src/platform/mac/mac_file.c
        src/platform/mac/mac_time.c
        src/platform/mac/mac_virtual_memory.c
    )
    ...
elseif (WIN32)
    set(PLATFORM_SRC
        src/platform/windows/windows_file.c
        src/platform/windows/windows_time.c
    )

elseif (UNIX)
    set(PLATFORM_SRC
        src/platform/linux/linux_file.c
        src/platform/linux/linux_time.c
    )

endif()
```

| Branch | Files on disk | Virtual memory | Build status |
|--------|---------------|----------------|--------------|
| `APPLE` | 3/3 exist under `src/platform/mac/` | `mac_virtual_memory.c` | **Builds** |
| `WIN32` | **0 files** under `src/platform/windows/` | **Not listed** | **Configure/build fails** |
| `UNIX` (non-Apple) | **0 files** under `src/platform/linux/` | **Not listed** | **Configure/build fails** |

Only `src/platform/mac/` exists in the repository (verified via glob). Linux and Windows cannot compile today.

### Windows VM gap blocks arena

`MintCore` always compiles `arena.c`, which depends on `vm_reserve` / `vm_commit` / `vm_release`. The Windows `PLATFORM_SRC` list has no `windows_virtual_memory.c` (or equivalent). Even if file/time stubs were added, **linking `MintApp` on Windows would fail** on unresolved VM symbols unless arena is gated or a Win32 `VirtualAlloc` backend is added.

### macOS-only CMake dependencies

```42:43:CMakeLists.txt
    find_library(COCOA Cocoa REQUIRED)
    find_library(OPENGL OpenGL REQUIRED)
```

Frameworks are located but **not linked** to any target (commented placeholder). Harmless for current builds, but `REQUIRED` will break headless/macOS CI that does not have these SDK paths unless made optional.

### POSIX → OS porting notes (for future linux/windows work)

| macOS usage | Linux likely mapping | Windows likely mapping |
|-------------|---------------------|------------------------|
| `st_mtimespec` | `st_mtim` | `GetFileTime` / `GetFileAttributesEx` |
| `mmap` + `mprotect` reserve/commit | Same pattern | `VirtualAlloc`/`VirtualFree` with `MEM_RESERVE`/`MEM_COMMIT` |
| `MAP_ANON` | `MAP_ANONYMOUS` (alias) | N/A |
| `getpagesize()` | `sysconf(_SC_PAGESIZE)` | `GetSystemInfo` |
| `localtime_r` | Same (POSIX) | `localtime_s` or thread-safe wrapper |
| `O_APPEND` / `ftruncate` | Same | `CreateFile` + `SetEndOfFile` |

---

## Suggested refactor tasks

Priority-ordered, scoped to platform layer and its public headers. Does not include arena allocator logic except where VM contract changes require it.

| P | Task | Files | Rationale |
|---|------|-------|-----------|
| P0 | Handle `MAP_FAILED` in `vm_reserve`; document failure contract | `mac_virtual_memory.c`, `virtual_memory.h` | Prevents `(void*)-1` from propagating as a valid arena base |
| P0 | Implement or remove `time_frequency`, `time_from_seconds`, `time_from_ms` | `time.c` or `mac_time.c`, `time.h` | Eliminates link-time landmines |
| P0 | Add `default` cases to `file_open` / `file_seek` switches | `mac_file.c` | Prevents UB on invalid enum |
| P1 | Fix `Mint_Time` documentation (monotonic vs wall) | `time.h` | Prevents semantic misuse across modules |
| P1 | Check `clock_gettime` / `localtime_r` return values | `mac_time.c` | Avoid garbage dates/timestamps on failure |
| P1 | Add Linux + Windows stub `PLATFORM_SRC` files **or** guard CMake with `FATAL_ERROR` and document macOS-only | `CMakeLists.txt`, new `src/platform/{linux,windows}/*` | Non-Apple builds fail opaquely today |
| P1 | Add `windows_virtual_memory.c` / `linux_virtual_memory.c` when porting | new platform files | Required for `MintCore` arena on non-macOS |
| P2 | Propagate `vm_release` / `file_truncate` errors (API change) | headers + all platform impls | Enables logger and allocators to fail loudly |
| P2 | Add `VM_Block.valid` or `vm_reserve` returns nullable pointer | `virtual_memory.h`, `arena.c` | Explicit reserve failure without sentinel knowledge |
| P2 | `file_read`/`file_write` error distinction (errno or result enum) | `file.h`, `mac_file.c` | Callers can retry or log |
| P2 | `file_size` check `file_seek` results; avoid clobbering cursor on failure | `mac_file.c` | Correct behavior on pipes/sockets |
| P3 | `EINTR` retry wrappers for POSIX I/O | `mac_file.c` (shared posix helper for linux) | Robustness under signals |
| P3 | `file_info` use `lstat` or document symlink behavior | `mac_file.c`, `file.h` | Predictable metadata for links |
| P3 | Platform test target (file round-trip, VM round-trip, wall clock date) | new `tests/platform_*` | Regressions caught before porting |
| P3 | Make `COCOA`/`OPENGL` `find_library` optional until window platform exists | `CMakeLists.txt` | Cleaner headless builds |

---

*Generated by platform refactor analysis. Verify against source before implementing; knowledge base overlap: `.ai/knowledge/platform.md`, `.ai/knowledge/core-systems.md`.*
