# Core Systems

Portable core modules: public headers in `include/external/foundation/core/` (plus `include/external/foundation/platform/` for OS API decls), implementations in `src/foundation/core/`, with OS backends in `src/foundation/platform/mac/` (file, time, virtual memory).

**CMake:** `MintCore` links `time.c`, `logger.c`, `memory_context.c`, `window.c`, `hash.c`, allocators/data structures, `util/path.c`, full file_center (`config` / `asset_storage` / `file_center` / parsers), and vendored `yyjson.c`. Platform symbols come from `MintPlatform` (`mac_file.c`, `mac_time.c`, `mac_virtual_memory.c`). PUBLIC include dirs: `include/external/foundation` + `include/external` (so `#include` paths skip those roots).

**Public header API comments:** Core (`types`, `memory`, `memory_context`, `logger`, `window`, `hash`) and util (`path`, `to_string`) headers carry block-comment contracts for callers (ownership, init order, nullability, format specs). Prefer the headers for call-site contracts; this doc for behavior tables and known bugs.

**Last reviewed:** July 19, 2026 (`config_get_string_array`).

---

## Types (`include/external/foundation/core/types.h`)

Fixed-width aliases over `<stdint.h>`. No functions.

| Type | Underlying | Notes |
|------|------------|-------|
| `u8`, `u16`, `u32`, `u64` | `uint8_t` … `uint64_t` | Unsigned |
| `i8`, `i16`, `i32`, `i64` | `int8_t` … `int64_t` | Signed |
| `f32`, `f64` | `float`, `double` | |
| `b8` | `u8` | Boolean; `true`/`false` macros cast to `(b8)(1)` / `(b8)(0)` |
| `NULL` | `(void*)(0)` | Defined if not already set |

**Requires:** nothing (stdlib only).

---

## Memory macros (`include/external/foundation/core/memory.h`)

| Symbol | Kind | Signature / expansion | Notes |
|--------|------|----------------------|-------|
| `KB(x)` | macro | `(u64)(x) * (1<<10)` | Requires `u64` from `types.h` |
| `MB(x)` | macro | `(u64)(x) * (1<<20)` | |
| `GB(x)` | macro | `(u64)(x) * (1<<30)` | |
| `ALIGN_UP(n, a)` | macro | Round `n` up to alignment `a` | Power-of-2 `a` assumed |
| `ALIGN_DOWN(n, a)` | macro | Round `n` down to alignment `a` | |
| `Mint_Allocation_Flags` | enum | `MINT_ALLOCATION_NONE`, `MINT_ALLOCATION_ZERO` | Used by arena/freelist; zero flag zeroes returned memory |

**Requires:** `core/types.h` (or any prior include that defines `u64`).

---

## Hash (`include/external/foundation/core/hash.h`, `src/foundation/core/hash.c`)

String-key helpers for hashmap (`hashfn` / `equalsfn`).

| Function | Returns | Parameters | Behavior |
|----------|---------|------------|----------|
| `hashcstr` | `u64` | `void* key` | djb2-style: hash = hash * 33 + c, seed 5381; iterates as `const char*` |
| `equalscstr` | `b8` | `void* key1`, `void* key2` | `strcmp == 0` — `true` when keys match. Covered by `test_core`. |

**Failure modes:** `NULL` keys → undefined behavior (`strcmp` / deref) — not guarded (H-NULL).

`equalscstr` returns `strcmp == 0` (fixed; covered by `test_core`).

---

## Path helpers (`include/external/foundation/util/path.h`, `src/foundation/util/path.c`)

Pure path **string** utilities (no `stat`/`open`). Logical separator is `/`; `\` accepted on input. Owned results are freelist `String`s — caller `string_destroy`s. Decomposition returns `String_View`s into the input (or static `"."` / `"/"`).

Compiled into **MintCore** (`CMakeLists.txt`). Intended as the shared layer under file center + parsers (canonical keys, extension routing, asset-root joins).

### Policies

| Topic | Rule |
|-------|------|
| Stem / extension | Last `.` in filename; leading-dot names (`.gitignore`) have **no** extension |
| `path_extensions` | Full multi-dot suffix after first non-leading `.` (`file.tar.gz` → `tar.gz`) |
| Normalize | Collapse `.` / `..`, redundant seps; empty → `"."`; strip trailing `/` except root; keep UNC `//` and drive `C:/` |
| Case | Preserved (including `path_intern_key`) |
| Absolute | `/…`, UNC `//…`, or drive `X:/` / `X:\` |

### API groups

| Group | Functions |
|-------|-----------|
| Views | `path_from_cstr`, `path_view`, `path_to_string` |
| Classify | `path_is_empty`, `path_is_absolute` / `relative`, `path_is_dot` / `dotdot`, `path_has_extension` |
| Decompose | `path_dirname`, `path_filename`, `path_stem`, `path_extension`, `path_extensions` |
| Compose | `path_join`, `path_join_n`, `path_join_cstr`, `path_append`, `path_with_extension` / `filename`, `path_change_extension` |
| Normalize | `path_normalize`, `path_resolve(root, rel)`, `path_lexically_relative` |
| Keys / eq | `path_equals`, `path_extension_equals`, `path_match_extension`, `path_is_under`, `path_intern_key`, `hash_path`, `path_view_equals` |
| Split | `path_split` → `Array*` of `String_View` (value mode; views into input), `path_foreach_segment` |
| Parser hint | `path_guess_kind` → `PATH_KIND_IMAGE` / `CONFIG` / `SHADER` / `MESH` / `UNKNOWN` |

**Requires:** `memory_context.persistent_heap` for owned strings and split arrays; `string_intern` for `path_intern_key`.

---

## File Center

Full architecture, ownership, cache keys, shutdown order, and **FC-\*** bugs: **[file-center.md](./file-center.md)**.

Summary: global `File_Center* fc` with five `Asset_Storage` registries (files / configs / images / shaders / meshes). Loaders use `path_intern_key` (shader pairs use `"vert|frag"`). MintCore owns sources; public header includes graphics `Image`/`Shader`/`Mesh` types. Hot reload lives in `hotswap.c` (DEBUG). Config API detail remains below; path helpers above.

---

## Logger (`include/external/foundation/core/logger.h`, `src/foundation/core/logger.c`)

Hierarchical file logger: one core destination (`data/logs/mint.log`) with per-channel enable + level threshold. Call sites use subsystem macros (no handle plumbing). Graphics macros live in `include/external/graphics/log.h`; file center macros in `include/external/foundation/file_center/log.h`.

### Lifecycle

| Function | Behavior |
|----------|----------|
| `mint_logger_bootload` | Opens `data/logs/mint.log` with `FILE_READ_WRITE`, truncates to 0, seeks begin; installs default destination with all 5 channels enabled at `MINT_LOG_INFO`. Default `log_limit = 1000`. Sets `bootloaded`. **Does not** `mkdir` parents; **does not** check `def_log_f.valid` before enabling. Idempotent if already bootloaded. |
| `mint_logger_init` | Sets `initialized = true` only. Required for policy APIs (`register_*`, `set_level`, `set_limit`, …). |
| `mint_logger_shutdown` | Clears `initialized` + `bootloaded`; closes `def_log_f` if `valid`; resets `cur_log_idx`. Does **not** zero `logs[]` ring state. |

Two flags matter: **`bootloaded`** gates `mint_log_default()` / early `mint_log` writes; **`initialized`** gates policy APIs. Macros can log after bootload alone (before `mint_logger_init`). Without bootload, `mint_log_default()` returns `-1` and `mint_log` early-outs for that path.

### Destinations & policy

| Function | Behavior |
|----------|----------|
| `mint_log_default` | Handle `0` if bootloaded, else `-1` |
| `mint_logger_register_file` | Bounds-checked; uses passed `file` (**L-5** Fixed) |
| `mint_logger_register_channel` | Enable channel + set level on one destination; no-op if `!initialized` |
| `mint_logger_set_level` / `enable_channel` / `disable_channel` | Runtime policy across destinations; no-op if `!initialized` |
| `mint_log_set_limit` | Per-destination max accepted **calls** (`0` = unlimited; capped at `max_log_entries` **100000**). Trims immediately via drop-oldest. |
| `mint_log(handle, channel, level, fmt, …)` | Skip if master off, `file == NULL`, channel off, or level below threshold. Drop-oldest while `entry_count >= log_limit`. Does **not** check `file->valid`. |

Internals: static `logs[num_log_files]` with `num_log_files == 1`, `num_channels == 5`, `max_log_entries == 100000` (`entry_bytes` ring ≈ 800 KiB BSS). Drop-oldest needs a readable/writable handle (`FILE_READ_WRITE`).

### Call-site macros

| Channel | Macros |
|---------|--------|
| Engine | `ENGINE_TRACE/DEBUG/INFO/WARNING/ERROR`, `ENGINE_ASSERT` (`logger.h`) |
| Memory | `MEMORY_*` (`logger.h`) |
| Data structures | `DATASTRUCTURE_*` (`logger.h`) |
| Graphics | `GRAPHICS_*` in `graphics/log.h` |
| File Center | `FILE_CENTER_*` in `file_center/log.h` |

Macros expand to `mint_log(mint_log_default(), CHANNEL, LEVEL, …)`. Asserts abort on **failed** condition (`if (!(expression))`).

### Format specifiers (`mint_log`)

Mint uses **custom** specifiers (not libc `printf`). Helpers in `util/to_string.h`.

| Spec | `va_arg` type | Output |
|------|---------------|--------|
| `%i` | `i64` | Signed decimal |
| `%u` | `u64` | Unsigned decimal |
| `%f` | `f64` | Fixed 6 decimal places (zero-padded fraction; clamps tiny negative FP error) |
| `%p` | `void*` | Intended `0x` + hex — **broken for non-zero** (see L-3) |
| `%h` | `u64` | Same as `%p` — **broken for non-zero** (see L-3) |
| `%c` | `char*` | C string (via `string_view_from_cstr`) |
| `%s` / `%sv` | `String` / `String_View` | Owned string or view |

Line prefix: wall timestamp via `time_to_date(time_now_wall())` + `[CHANNEL]` + `[LEVEL]`. Buffers: `KB(20)` output, `KB(5)` parse scratch — **no overflow guard**.

### Failure modes

| Condition | Result |
|-----------|--------|
| `data/logs/` missing | `file_open` fails (`valid = false`); bootload still marks destination enabled — writes no-op / fail silently (**no auto-mkdir**) |
| No bootload | Macros no-op via `mint_log_default() == -1` |
| TRACE under INFO threshold | Dropped (default policy) |
| `%c` / `%s` with NULL | Crash / UB |
| `%p` / `%h` | Hex via `hex_str` (**L-3** Fixed) |

`uint_str(0)` writes `'0'` into the caller buffer (must not return a string literal — that broke `date_str` zero-padding for hour/minute/second = 0).

### Known bugs / gaps (logger + format)

| ID | Severity | Status | Notes |
|----|----------|--------|-------|
| L-3 | — | **Fixed** | `hex_str` emits `0x…` for `%p`/`%h` |
| L-4 | — | **Fixed** | Bootload `mkdir data` + `data/logs`; fails if open invalid |
| L-5 | — | **Fixed** | `register_file` bounds + uses passed `file` |
| L-6 | **Low** | Open | No `file->valid` check; `KB(20)` buffer can overflow on long formats. |
| L-7 | **Low** | Open | Shutdown clears flags but leaves `logs[0]` metadata; direct handle after shutdown unsafe. |
| — | Info | — | Cap `max_log_entries` **100000**; default `log_limit` 1000. |
| — | Gap | — | Multi-file destinations unfinished (`num_log_files` still small). |
| — | Gap | — | `float_str` whole part cast to `u64`; no NaN/Inf policy. |

---

## Time (`include/external/foundation/platform/time.h`)

`Mint_Time` is `typedef u64 Mint_Time`. Header claims “nanoseconds since Unix epoch” (`time.h:4-8`) — **only accurate for wall-clock values**. Monotonic and elapsed values are also stored as ns but are not epoch timestamps.

### Portable API (`src/foundation/core/time.c`)

| Function | Returns | Parameters | Implemented | Behavior |
|----------|---------|------------|-------------|----------|
| `mint_time_init` | `void` | — | ✅ | `g_start_time = time_now()`; `ENGINE_INFO("Initialized Time")` (`time.c:5-8`) |
| `mint_now` | `Mint_Time` | — | ✅ | `time_now() - g_start_time` — elapsed monotonic ns (`time.c:11-14`) |
| `time_to_s` | `f64` | `Mint_Time time` | ✅ | `time / 1e9` (`time.c`) |
| `time_to_ms` | `f64` | `Mint_Time time` | ✅ | `time / 1e6` (`time.c`) |
| `time_frequency` | `Mint_Time` | — | ✅ | Returns `1e9` (ns ticks per second) |
| `time_from_seconds` | `Mint_Time` | `f64 s` | ✅ | `s * 1e9` |
| `time_from_ms` | `Mint_Time` | `f64 ms` | ✅ | `ms * 1e6` |

### Platform API (`src/foundation/platform/mac/mac_time.c`)

| Function | Returns | Parameters | Implemented | Behavior |
|----------|---------|------------|-------------|----------|
| `time_now` | `Mint_Time` | — | ✅ macOS | `clock_gettime(CLOCK_MONOTONIC)` → sec×10⁹ + nsec (`mac_time.c:7-13`) |
| `time_now_wall` | `Mint_Time` | — | ✅ macOS | `clock_gettime(CLOCK_REALTIME)` (`mac_time.c:16-22`) |
| `time_to_date` | `Mint_Date_Time` | `Mint_Time wall_time` | ✅ macOS | `localtime_r` on `(time_t)(wall_time / 1e9)`; month 1–12, year = 1900 + tm_year (`mac_time.c:25-38`) |

### `Mint_Date_Time` (`time.h:11-18`)

| Field | Type | Source (macOS) |
|-------|------|----------------|
| `year`, `month`, `day` | `i32` | `tm_year+1900`, `tm_mon+1`, `tm_mday` |
| `hour`, `minute`, `second` | `i32` | `tm_hour`, `tm_min`, `tm_sec` |

### Clock semantics (actual vs header comments)

| API | Clock domain | Header comment accuracy |
|-----|--------------|---------------------------|
| `time_now()` | Monotonic ns | Comment says “real world time (monotonic)” — contradictory (`time.h:24-25`) |
| `time_now_wall()` | Wall epoch ns | Matches epoch-ns typedef for this path |
| `mint_now()` | Elapsed monotonic ns since `mint_time_init` | Not epoch-based |
| `time_to_date()` | Expects **wall** ns | Passing monotonic values yields meaningless calendar fields |

### Failure modes

| Condition | Result |
|-----------|--------|
| `mint_now()` before `mint_time_init()` | `g_start_time == 0` → returns full monotonic clock, not elapsed (`time.c:3-4`, `:11-14`) |
| `clock_gettime` failure | Return value not checked — garbage possible (`mac_time.c:10`, `:19`) |
| `time_to_date` on 32-bit `time_t` | Values beyond 2038 overflow when cast to `time_t` (`mac_time.c:27`) |

---

## File I/O (`include/external/foundation/platform/file.h`, `src/foundation/platform/mac/mac_file.c`)

POSIX wrapper on macOS (`open`, `read`, `write`, `lseek`, `ftruncate`, `stat`, `close`).

### Types

| Type | Fields | Notes |
|------|--------|-------|
| `Mint_File_Handle` | `u64 handle` (fd), `u8 valid` | Invalid: `valid == false`, fd not used |
| `File_Info` | `size`, `last_write` (`Mint_Time` ns), `exists`, `is_directory` | Zeroed when path missing |
| `File_Mode` | `FILE_READ`, `FILE_WRITE`, `FILE_READ_WRITE`, `FILE_WRITE_APPEND` | |
| `File_Seek_Mode` | `FILE_SEEK_END`, `FILE_SEEK_BEGIN`, `FILE_SEEK_CURRENT` | |

### API

| Function | Returns | Parameters | Behavior / failure |
|----------|---------|------------|-------------------|
| `file_open` | `Mint_File_Handle` | `path`, `File_Mode` | `open(path, flags, 0644)`. Modes: `O_RDONLY`; `O_WRONLY\|O_CREAT\|O_TRUNC`; `O_RDWR\|O_CREAT`; `O_WRONLY\|O_CREAT\|O_APPEND` (`mac_file.c:6-37`). `fd == -1` → `valid = false`. Does not create parent directories. |
| `file_close` | `void` | `Mint_File_Handle*` | No-op if NULL or `!valid`. `close(fd)`; `handle = (u64)-1`; `valid = 0` (`mac_file.c:40-49`) |
| `file_read` | `u64` | handle, `buffer`, `size` | Returns 0 if `!valid` or `buffer == NULL` or `read < 0` (`mac_file.c:52-66`) |
| `file_write` | `u64` | handle, `buffer`, `size` | Returns 0 if `!valid` or `buffer == NULL` or `write < 0` (`mac_file.c:69-82`) |
| `file_truncate` | `void` | handle | No-op if `!valid`. `ftruncate(fd, 0)` — errors ignored (`mac_file.c:85-93`) |
| `file_seek` | `b8` | handle, `offset`, mode | `false` if `!valid` or `lseek == -1` (`mac_file.c:97-119`) |
| `file_tell` | `u64` | handle | 0 if `!valid` or seek fails (`mac_file.c:122-136`) |
| `file_size` | `u64` | handle | Saves cursor, seek end, tell, restore (`mac_file.c:139-152`) |
| `file_info` | `File_Info` | `path` | `stat`; on failure returns zeroed struct (`mac_file.c:155-172`). `last_write` from `st_mtimespec` in ns. |

**Permissions:** new files mode `0644` (owner rw, group/other r) per header comment (`file.h:33-37`).

**Consumers:** logger (`data/logs/mint.log`); File Center (`fc_file_load` / loaders — see [file-center.md](./file-center.md)); graphics reads shader bytes via FC-owned handles (`graphics_program_compile`). Paths are typically CWD-relative.

---

## Config (`include/external/foundation/file_center/config.h`, `src/foundation/file_center/config.c`)

File Center **primitive** (`source` + `dirty` + `handle`, like Image). Load returns `Config*`; status via `Config_Code*`. Struct allocation via caller `Generic_Allocator*` — **no** scratch arena. yyjson stays private. Registry / cache ownership: [file-center.md](./file-center.md).

### Types

| Type | Role |
|------|------|
| `Config` | `{ source, dirty, handle, Generic_Allocator allocator }` — allocator copied on create for destroy |
| `Config_Code` | `CONFIG_OK`, `INVALID_INPUT`, `PARSE`, `READ`, `MEMORY` |

### API

| Function | Behavior |
|----------|----------|
| `config_parse(bytes, length, allocator, code)` | New `Config*` via `allocate`. NULL `code` → `FILE_CENTER_ERROR`, return NULL. |
| `config_load(source, allocator, code)` | Temp read buffer from allocator, parse, return `Config*`. Does not close `source`. |
| `config_destroy(config)` | Free yyjson + `generic_free` Config via stored allocator. Safe on NULL. |
| `config_get_*(const Config*, key)` | Top-level keys only. Missing/wrong type → defaults (`false`/`0`/empty) — silent. |
| `config_get_keys(const Config*)` | New `Array*` of top-level key `String_View`s (`Array_Value` on `persistent_heap`). Views live until `config_destroy`; caller `array_destroy`s the Array. NULL config/root → NULL. |
| `config_get_string_array(const Config*, key)` | Top-level JSON string array → new `Array*` of `String_View` (`Array_Value` on `persistent_heap`). Views live until `config_destroy`; caller destroys the Array. Missing/not-array → NULL; empty array → length 0; non-string elements skipped. |

**Not provided:** nested objects, write API, JSON tree APIs. Hot reload: `config_reload` (fresh open of resolved path) + `hotswap_check` (DEBUG) reload in place and set `dirty`; bare caller keys (e.g. `log.json`) resolve under `config_paths` for both stat and reopen; consumers clear (e.g. `mint_logger_hotswap`). **yyjson doc** uses libc malloc when `alc == NULL` (see FC-7 in [file-center.md](./file-center.md)).

---

## Virtual memory (`include/external/foundation/platform/virtual_memory.h`, `src/foundation/platform/mac/mac_virtual_memory.c`)

Anonymous `mmap` / `mprotect` / `munmap` backing arenas and freelists.

### Types

| Type | Fields |
|------|--------|
| `VM_Block` | `void* data`, `u64 size` |

### API

| Function | Returns | Parameters | macOS implementation |
|----------|---------|------------|---------------------|
| `vm_reserve` | `VM_Block` | `u64 size` | `mmap(...)`; **`MAP_FAILED` → `{NULL, 0}`** |
| `vm_commit` | `b8` | `ptr`, `size` | `mprotect(ptr, size, PROT_READ\|PROT_WRITE) == 0` (`mac_virtual_memory.c:22-28`) |
| `vm_decommit` | `b8` | `ptr`, `size` | `mprotect(ptr, size, PROT_NONE)` (`mac_virtual_memory.c:31-37`) |
| `vm_release` | `void` | `ptr`, `size` | `munmap(ptr, size)` — status ignored (`mac_virtual_memory.c:40-42`) |
| `vm_page_size` | `u64` | — | `getpagesize()` (`mac_virtual_memory.c:45-47`) |
| `vm_granularity` | `u64` | — | Same as page size on macOS (`mac_virtual_memory.c:50-52`) |

### Failure modes

| Condition | Result |
|-----------|--------|
| `mmap` fails | `VM_Block.data == NULL` — arena/freelist create return NULL |
| `mprotect` fails | `vm_commit` returns `false`; `arena_create` returns `NULL` (`arena.c:23-26`) |
| Touch uncommitted reserved memory | SIGSEGV (PROT_NONE) |
| `size == 0` in `vm_reserve` | Platform-defined; may fail |

### Known bugs

None for macOS VM path after July 18, 2026 (`MAP_FAILED` handled; create paths NULL-check).

---

## Memory context (`include/external/foundation/core/memory_context.h`, `src/foundation/core/memory_context.c`)

Global allocator bundle for the process.

### Type

| Field | Type | Default size at init | Role |
|-------|------|---------------------|------|
| `persistent_arena` | `Arena*` | 1 GiB reserved | Long-lived bump allocations |
| `scratch_arena` | `Arena*` | 15 MiB reserved | Short-lived scratch |
| `persistent_heap` | `Freelist*` | 2 GiB reserved | Heap-style (containers, hashmap) |
| `persistent_arena_generic` | `Generic_Allocator` | — | GA view of `persistent_arena` (`alloc` only; `free`/`realloc` NULL) |
| `persistent_heap_generic` | `Generic_Allocator` | — | GA view of `persistent_heap` (alloc/free/realloc) |

`extern Memory_Context memory_context;` — single global (`memory_context.c`).

### API

| Function | Behavior |
|----------|----------|
| `mint_memory_context_init` | Creates all three with `vm_page_size()` commit granularity; wires both `*_generic` views; logs sizes. On any create failure: logs `ENGINE_ERROR` with `%p` (**L-3** Fixed), destroys partial successes, zeroes `memory_context`, returns. |
| `mint_memory_context_shutdown` | `arena_destroy` ×2, `freelist_destroy`; zeroes `memory_context`; logs |

Commit size for each arena equals one OS page from `vm_page_size()` at init.

**Singleton risk:** process-global `memory_context`; containers default to `persistent_heap` via macros. Re-init without shutdown leaks prior VM. `persistent_arena` (1 GiB) reserved but unused by current consumers (MC-1).

---

## Window (`include/external/foundation/core/window.h`, `src/foundation/core/window.c`)

GLFW wrapper in **MintCore** (not MintPlatform). Requires `find_package(glfw3)` at configure time.

### Internal state (`window.c`)

Static `MintWindow` (`g_window`): `GLFWwindow* handle`, cached `width`/`height`, `vsync` flag. Framebuffer-size callback updates cache; `mint_window_get_size` also polls `glfwGetFramebufferSize`.

### API

| Function | Returns | Parameters | Behavior / failure |
|----------|---------|------------|-------------------|
| `mint_window_init` | `b8` | `width`, `height`, `title` | `glfwInit`; OpenGL 3.3 **core** + `GLFW_OPENGL_FORWARD_COMPAT` on Apple (**W-3** Fixed); create; make current; set framebuffer callback. On failure: log, `glfwTerminate`, `false`. Caches **window** size args (not framebuffer). |
| `mint_window_shutdown` | `void` | — | Destroy window if non-NULL; always `glfwTerminate` |
| `mint_window_should_close` | `b8` | — | NULL-handle safe (**W-1** Fixed) |
| `mint_window_poll_events` | `void` | — | `glfwPollEvents` (safe without window) |
| `mint_window_swap_buffers` | `void` | — | NULL-handle safe (**W-1** Fixed) |
| `mint_window_set_vsync` | `void` | `b8 enabled` | Stores flag; `glfwSwapInterval` (needs current context) |
| `mint_window_get_size` | `void` | `u32* width`, `u32* height` | Refreshes from framebuffer size when handle non-NULL; NULL out-params skipped |
| `mint_window_native_handle` | `void*` | — | `(void*)g_window.handle` |

**Note:** Logs use `%c` for `title` (Mint C-string convention).

### Known bugs (window)

| ID | Severity | Status | Notes |
|----|----------|--------|-------|
| W-1 | — | **Fixed** | NULL-handle guards on should_close / swap / set_vsync |
| W-2 | **Low** | Open | Init stores create args (window coords); Retina framebuffer may differ until `get_size` / callback. |
| W-3 | — | **Fixed** | `GLFW_OPENGL_FORWARD_COMPAT` set on Apple |

Working-tree `main.c` checks `mint_window_init` and tears down on failure.

---

## Initialization order

Authoritative sequence in working-tree `src/client/main.c`:

```
mint_logger_bootload()           // open mint.log; channels at INFO (needs data/logs/)
mint_time_init()                 // ENGINE_INFO (bootload sufficient)
mint_memory_context_init()       // NULL-check path; main aborts if heap NULL
file_center_init()               // register_channel no-op until logger_init (channels already on via bootload)
mint_logger_init()               // enables policy APIs
mint_window_init(w,h,title)      // checked; fail → shutdown FC/memory/logger
mint_window_set_vsync(true)
mint_graphics_init()             // needs GL context + memory + (typically) FC shaders
--- loop (until should_close) ---
  mint_window_poll_events(); mint_render();  // APP-1 Fixed — no abort
mint_graphics_shutdown()
mint_window_shutdown()
file_center_shutdown()
mint_memory_context_shutdown()
mint_logger_shutdown()
```

Shutdown is reverse of subsystems (graphics → window → file_center → memory → logger). Time has no explicit shutdown.

### Module dependencies

```
logger.c  → time.h, file.h, to_string.h, string.h
time.c    → logger.h (ENGINE_INFO)
file.h    → time.h (File_Info.last_write)
path.c    → string.h, array.h, memory_context (no platform I/O)
memory_context.c → logger.h, arena, freelist, vm
window.c  → logger.h, GLFW
graphics  → graphics/log.h → logger.h
file_center → file_center/log.h → logger.h
```

**Critical:** `mint_logger_bootload` before any logging. `mint_window_init` before `mint_graphics_init` (GL context). Memory before FC / containers.

### Runtime prerequisites

| Requirement | Reason |
|-------------|--------|
| `data/logs/` | Bootload mkdir + fail-loud if open invalid (**L-4** Fixed); helpers still create dirs |
| Run from repo root (typical) | Shader / asset paths relative to CWD |
| GLFW + OpenGL available | Window and graphics |

### Client harness bugs

| ID | Severity | Status | Notes |
|----|----------|--------|-------|
| APP-1 | — | **Fixed** | `abort()` removed; loop runs until should_close then graceful shutdown |
| APP-2 | **Low** | Open | `mint_logger_init` after `file_center_init` — FC `register_channel` no-op; mitigated by bootload. |

---

## Path helpers — edge-case notes

| Topic | Observation |
|-------|-------------|
| Tests | `tests/util/test_path.c` covers basics, one normalize, join, resolve, intern, guess_kind — **not** UNC, drive letters, backslash, `lexically_relative`, or `path_is_under` |
| Absolute | Leading `/` (incl. UNC `//…`), or `X:/` / `X:\`; drive-relative `C:foo` is **not** absolute |
| Heap | Owned strings / split arrays need `memory_context.persistent_heap` initialized |
| NULL cstr | `path_from_cstr(NULL)` → empty view via `string_view_from_cstr` |

---

## Cross-reference

| Topic | Doc |
|-------|-----|
| Arena/freelist using VM | [allocators.md](./allocators.md) |
| macOS platform details | [platform.md](./platform.md) |
| Hashmap + `equalscstr` | [data-structures.md](./data-structures.md) |
| File Center / asset loading | [file-center.md](./file-center.md) |
| Feature checklist / bugs | [roadmap-and-status.md](./roadmap-and-status.md) |

Point-in-time analysis in `refactor/core-systems.md` may describe older logger bugs (e.g. missing `default` branch, infinite `float_str` loop) — **verify against current source**; this doc reflects July 18, 2026 architecture analysis against working tree.
