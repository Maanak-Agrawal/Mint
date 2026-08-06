# Roadmap and Status

**Last reviewed:** July 22, 2026 (hotswap bare-name reload fix + `config_reload`)  
**Branch:** `File-Center`  
**Verified against:** `CMakeLists.txt`, `plan.txt`, `shell/*.sh`, `tooling/`, and source under `src/` + `include/` + `tests/` (incl. uncommitted working-tree fixes)

---

## Executive snapshot

Mint is a **C17 engine foundation** with a working macOS smoke path: GLFW window, OpenGL 3.3 (GLAD), custom allocators, generic containers, file/time/VM platform layer, and a **rectangle instancing pipeline**. The `MintApp` harness draws a centered spinning gray rectangle each frame, then **graceful shutdown** (**APP-1** Fixed — no `abort()`). **R-4** Fixed (`main` calls `mint_draw_rectangle`). Architecture-analysis P0 GL/container bugs (G-12/14/15, DS-5, …) are **Fixed**; see [graphics.md](./graphics.md).

**Public headers:** All `include/external/foundation/` and `include/external/graphics/` headers now carry Mint-style `/* … */` API contracts (ownership, returns, lifecycle). Prefer headers for call-site contracts; domain knowledge docs for behavior tables and known bugs. **Do not put `*/` inside block comments** (broke `logger.h` `mint_log_default` — Fixed).

**File manager:** Config + path + `Asset_Storage` + `fast_obj` + image/shader/**mesh** loaders under `file_center/loaders/`. `file_center.c` is orchestration only; **`hotswap.c`** owns DEBUG hot reload. FC caches by canonical path (shader pairs use `"vert|frag"`). Boot config `data/configs/file_center.json` supplies **string-array** search roots; bare-name resolution for configs/images/meshes; **shaders** resolve relative paths (incl. with `/`) under `shader_paths` via `asset_storage_resolve_under`. `hotswap_check` resolves for `file_info`, **reloads config/image/mesh in place** on mtime (reopen **resolved** path; mutate caller-key asset), then sets `dirty`. Covered by `test_file_center`. Graphics init uses `shader_load("rectangle/…")` under `src/graphics/pipelines/`. **FC-1/2/6/8 Fixed**; **FC-3** evolving (DEBUG poll + in-place reload; bare-name reopen Fixed July 22); remaining FC-4/5/7/9–12 open — [file-center.md](./file-center.md). Public FS API still todo. Maturity: **partial core / load-path complete**.

**Tests:** All **7** CTest suites passed July 22 (`test_allocators`, `test_containers`, `test_math`, `test_platform`, `test_path`, `test_core`, `test_file_center` — string arrays, bare-name `config_paths`, `shader_paths` relative load, `asset_storage_resolve`, `config_reload`, bare `log.json` hotswap register/check, relative hotswap register/check, mode mismatch). Graphics/window not covered. Run via `shell/test.sh`.

**Not started / stubbed:** rest of file manager, cooked Mint formats / import CLI, real hot reloading, ECS, scripting, circle/polygon pipelines, Linux/Windows platform, CI, graphics unit tests. Image pipeline `.c` files are **empty placeholders** despite being in CMake.

---

## Feature checklist

### Build & tooling

| Item | Status | Evidence |
|------|--------|----------|
| CMake 3.20+ / C17 | ✅ Done | `CMakeLists.txt:1-3` |
| `MintConfig` (`DEBUG` on; subsystem debug commented) | ⚠️ Done | `CMakeLists.txt:10-15` — `DEBUG` enables hotswap register/check path |
| `MintCore` static library | ✅ Done | `CMakeLists.txt:20-32` |
| `MintPlatform` static library | ⚠️ macOS only | `CMakeLists.txt:47-69` — Linux/Windows paths reference missing files |
| `MintGraphics` static library | ✅ Done | `CMakeLists.txt:88-107` |
| `Mint` INTERFACE aggregate | ✅ Done | `CMakeLists.txt:123-129` |
| `MintApp` executable | ✅ Done | `CMakeLists.txt:134-140`, `src/client/main.c` |
| GLFW dependency | ✅ Done | `CMakeLists.txt:39-40` |
| Shell scripts (`dbuild.sh`, `build.sh`, `run.sh`, `clean.sh`, `test.sh`) | ⚠️ Done w/ hazards | Mutual tree wipe (`dbuild`↔`build`); `rm` without `-f`; `clean.sh` one-tree only — see BUILD-* |
| `mint` CLI (`tooling/`) | ⚠️ Partial | `--mintonly` builds+launches; UI exits immediately; CLI-1…CLI-7 |
| `compile_commands.json` symlink | ✅ Done | `shell/dbuild.sh` / `build.sh` |
| CI / GitHub Actions | ❌ Missing | No `.github/` |
| Linguist: ignore `include/internal/**` | ✅ Done | `.gitattributes` (`linguist-vendored`) |
| Formal unit tests (foundation) | ✅ Done | `tests/` + CTest; `shell/test.sh`; graphics/window not covered yet |
| Inter-lib CMake links (Core↔Platform↔Graphics) | ❌ Missing | Implicit link-time only — Linux archive-order risk |
| `mint compile` | ❌ Missing | `plan.txt` Improvements |

### Core types & utilities

| Item | Status | Evidence |
|------|--------|----------|
| Fixed-width types (`u8`–`u64`, `f32`, `f64`, `b8`) | ✅ Done | `include/external/foundation/core/types.h` |
| Memory macros (`KB`, `MB`, `GB`, `ALIGN_UP`, alloc macros) | ✅ Done | `include/external/foundation/core/memory.h` |
| Hash helpers (`hashcstr`, `equalscstr`) | ✅ Done | `hash.c` — `equalscstr` is `strcmp == 0` |
| Global memory context | ⚠️ Mostly done | `persistent_*_generic` wired; 1 GiB `persistent_arena` still unused; NULL checks + partial cleanup in working tree |
| Generic allocator wrapper | ✅ In use | `persistent_heap_generic` / `persistent_arena_generic` on memory_context; FC config/image loads |
| Path helpers (`util/path`) | ✅ Done | `path.h` / `path.c` — normalize, join, decompose, `path_intern_key`, `path_guess_kind`; MintCore |

### Logger

| Item | Status | Evidence |
|------|--------|----------|
| Core file `data/logs/mint.log` | ✅ Done | `mint_logger_bootload` opens/truncates |
| Channels + levels (runtime) | ✅ Done | `Mint_Log_Channel` / `Mint_Log_Level`; per-dest enable + threshold |
| Subsystem macros (`ENGINE_*`, `MEMORY_*`, …) | ✅ Done | `logger.h`; `GRAPHICS_*` in `graphics/log.h`; `FILE_CENTER_*` in `file_center/log.h` |
| Call sites migrated off old `MEMORY_LOG` / bare `mint_log` | ✅ Done | Allocators, containers, GPU, window/time/memory_context |
| Format `%i` `%u` `%f` `%c` `%s`/`%sv` | ✅ Done | `logger.c` + `to_string.h` |
| Format `%p` / `%h` | ✅ Done | `hex_str` Fixed (**L-3**) |
| Optional logging (no bootload) | ✅ Done | Macros no-op without bootload |
| `log_limit` / `mint_log_set_limit` | ✅ Done | Call-count limit; ring; `0` = unlimited (cap `max_log_entries` **100000**, default limit 1000) |
| Multi-file client register | ⚠️ Partial | **L-5** Fixed (bounds + passed file); table size still 1 |
| TRACE flood by default | ✅ Mitigated | Default channel level `INFO` drops TRACE |
| Auto-create `data/logs/` | ✅ Done | Bootload mkdir + fail if open invalid (**L-4**) |

### Time

| Item | Status | Evidence |
|------|--------|----------|
| `mint_time_init`, `mint_now` | ✅ Done | `src/foundation/core/time.c` |
| `time_now` (monotonic), `time_now_wall` | ✅ Done | `src/foundation/platform/mac/mac_time.c:7-23` |
| `time_to_date` | ✅ Done | `src/foundation/platform/mac/mac_time.c:25-39` |
| `time_to_s`, `time_to_ms` | ✅ Done | `src/foundation/core/time.c:16-24` |
| `time_frequency` | ✅ Done | `time.c` — returns `1e9` (ns); covered by `test_platform` |
| `time_from_seconds` | ✅ Done | `time.c` |
| `time_from_ms` | ✅ Done | `time.c` |

### File I/O (macOS)

| Item | Status | Evidence |
|------|--------|----------|
| `file_open` / `file_close` | ✅ Done | `src/foundation/platform/mac/mac_file.c:6-50` |
| `file_read` / `file_write` | ✅ Done | `src/foundation/platform/mac/mac_file.c:52-80` |
| `file_truncate(handle, size)`, `file_seek`, `file_tell`, `file_size` | ✅ Done | `mac_file.c` — truncate sets length via `ftruncate` (pass `0` to clear) |
| `file_info` | ✅ Done | `src/foundation/platform/mac/mac_file.c` |
| Auto-create `data/logs/` | ✅ Done (logger) | Logger mkdir (**L-4**); platform `file_open` still does not create parents |
| Config API (`config_load` + `Generic_Allocator*` + getters) | ✅ Done | Flat getters + `config_get_keys` + `config_get_string_array` → `Array*` of `String_View` (caller destroys) |
| Path helpers for FC / parsers | ✅ Done | `util/path.h` — lexical only; ready for canonical FC keys |
| `fast_obj` (Wavefront OBJ) | ✅ Vendored | `include/internal/fast_obj.h` + `parsers/fast_obj.c` in MintCore; `mesh_load` wraps it |
| File Center init / shutdown | ✅ Done | Five `Asset_Storage` registries; orchestration in `file_center.c`; hot reload in `hotswap.c`; make/destroy/reload in `loaders/` |
| `Asset_Storage` | ✅ Done | `asset_storage.h` / `.c` — map+list + optional search dirs (bare-name get/get_or_load; `resolve`/`resolve_under` for any relative) |
| `fc_file_load(path, mode)` | ✅ Done | Mode stored on handle; mismatch rejected on cache hit (**FC-1** Fixed); `loaders/file.c` |
| `fc_config_load(path)` | ✅ Done | Uses `FILE_READ` (**FC-2** Fixed); bare name → `config_paths`; `loaders/config.c` |
| `image_load(path)` | ✅ Done | Cache + stb decode in `loaders/image.c`; bare name → `image_paths` if set |
| `shader_load(vert, frag)` | ✅ Done w/ caveats | Pair key `"vert|frag"` (FC-4); relative paths under `shader_paths` via `resolve_under`; CWD fallback |
| `mesh_load(path)` | ✅ Done | `loaders/mesh.c` + `fast_obj`; bare name → `mesh_paths`; double-open (FC-9) |
| `hotswap_register(path, type)` / `hotswap_register_shader` / `hotswap_check` | ⚠️ Partial | DEBUG (`hotswap.c`): resolve under search dirs; on mtime **reload config/image/mesh in place** (resolved FS path + caller-key asset) then `dirty`; shaders dirty-only. Bare-name reopen Fixed July 22. No watcher |
| Config hot reload / FC registry | ⚠️ Partial | `config_reload` + hotswap image·mesh swap + `hotswap_check` reopen-from-resolved-path; consumers clear `dirty` (logger/shader); no FS watcher |
| Nested config / write | ❌ Missing | Nested objects unsupported; top-level string arrays via `config_get_string_array`; missing scalar key → silent `false`/`0` |
| File manager public FS API | ❌ Todo | `plan.txt` File Manager; importers largely present via `*_load` |
| Dedicated KB doc | ✅ Done | [file-center.md](./file-center.md) |

### Virtual memory (macOS)

| Item | Status | Evidence |
|------|--------|----------|
| `vm_reserve` / `vm_commit` / `vm_decommit` / `vm_release` | ✅ Done | `src/foundation/platform/mac/mac_virtual_memory.c` |
| `vm_page_size`, `vm_granularity` | ✅ Done | `mac_virtual_memory.c:45-53` |
| `MAP_FAILED` handling | ✅ Done | `mac_virtual_memory.c` — returns `{NULL, 0}` on failure |
| Linux/Windows VM backends | ❌ Missing | Only `src/foundation/platform/mac/` exists |

### Window (GLFW)

| Item | Status | Evidence |
|------|--------|----------|
| Init / shutdown | ✅ Done | FORWARD_COMPAT on Apple (**W-3**); NULL-handle guards (**W-1**) |
| Poll, swap, should_close, vsync | ✅ Done | NULL-handle safe (**W-1**) |
| `mint_window_get_size` | ✅ Done | Live via framebuffer callback + `glfwGetFramebufferSize` |
| `mint_window_native_handle` | ✅ Done | `src/foundation/core/window.c` |
| Extended window API | ❌ Future | `plan.txt:37` |

### Allocators

| Item | Status | Evidence |
|------|--------|----------|
| Arena bump alloc / pop / clear | ✅ Done | `src/foundation/allocators/arena.c` |
| Arena incremental commit | ✅ Done | `ALIGN_UP(new_pos, commit_size)` capped to `reserved`; multi-page covered by `test_allocators` |
| Freelist alloc/free/realloc/reset | ✅ Done | **F-4/F-5/F-6/F-7/F-8/F-9** Fixed; **F-10** alignment still open |
| Freelist split/merge + page growth | ✅ Done | Empty-list growth + partial commit Fixed (**F-4/F-7**) |
| Arena list (chained arenas) | ✅ Done | **AL-2/AL-3/AL-4** Fixed; **AL-5** padding check still open |
| `arena_create` NULL on reserve/commit failure | ✅ Done | Checks `vm_reserve` + commit; releases on commit fail |
| Init NULL checks in memory context | ✅ Done | `memory_context.c` — destroys partial init on failure |
| `commit_size ≤ reserve_size` at create | ✅ Done | Clamp + Hashmap_Owned page reserve (**A-5**) |

### Data structures

| Item | Status | Evidence |
|------|--------|----------|
| Dynamic array (value + reference modes) | ✅ Done | **DS-2/DS-6** Fixed (`array_grow_to`) |
| Hashmap (owned/referenced, Robin Hood) | ✅ Done | **DS-1/3/4/10/11** Fixed; **DS-8/9** still open |
| Hashmap macros (`hmap_create`, `hmap_create_heap`) | ✅ Done | `hashmap.h:35-36` |
| String type (`String`, `String_View`, interning) | ⚠️ Mostly done | **DS-7** Fixed; intern init unchecked (**DS-8**) |
| Container unit tests | ⚠️ Shallow | Happy-path; rehash/collision/large push regressions still light after DS P0 Fixed |

### Math (header-only)

| Item | Status | Evidence |
|------|--------|----------|
| `Vec2` + ops (add, sub, mul, scale, dot, len, norm) | ✅ Done | `include/external/foundation/math/vec2.h` — covered by `test_math` |
| `Mat3`, `mat3_from_values` | ✅ Done | Column-major docs (**MATH-5** Fixed) |
| `mat3_identity` | ✅ Done | Diagonal ones; covered by `test_math` |
| Mat3 multiply / inverse / transpose / ortho helper | ⚠️ Partial | `mat3_ortho` done; mul/inverse/transpose still missing |
| Mat3 storage convention documented | ✅ Done | `mat3.h` documents column-major for `GL_FALSE` (**MATH-5**) |
| `test_math` edge / layout cases | ⚠️ Partial | Happy path only — no NaN, no upload/layout checks |

### Graphics — core

| Item | Status | Evidence |
|------|--------|----------|
| GLAD loader | ✅ Done | `include/internal/glad/` |
| GPU: VAO, VBO, EBO, FBO, texture | ✅ Done | `src/graphics/gpu/` |
| `Graphics_Program` compile/link/uniforms | ✅ Done | `src/graphics/gpu/graphics_program.c` |
| `mint_graphics_init/shutdown/render` | ✅ Done | `src/graphics/graphics.c` |
| `mint_draw_rectangle(_u)` API | ✅ Done | `graphics.c:67-70`, `graphics.h` — **not called from `main.c`** |
| stb_image (vendored header) | ✅ Done | `include/internal/stb_image.h`; impl TU `parsers/image.c` (STB only) |
| `image_load(path)` | ✅ Done | Cache + decode in `loaders/image.c`; 3→RGB / 4→RGBA8 |

### Graphics — rectangle pipeline

| Item | Status | Evidence |
|------|--------|----------|
| Instanced batched draws | ✅ Done | `src/graphics/pipeline/rectangle/pipeline.c` |
| Uniform batching via hashmap | ✅ Done | `pipeline.c:72-79`, `119-152` |
| Shaders on disk | ✅ Done | `src/graphics/pipeline/rectangle/rectangle.vert/.frag` |
| Instance stride / vertex attribs | ✅ Done | Fixed in `5e494ea`; `pipeline.c:9-34` |
| Batch internals | ✅ Done | `src/graphics/pipeline/internal/batch.c` |

### Graphics — image pipeline

| Item | Status | Evidence |
|------|--------|----------|
| CMake compilation | ⚠️ Stub | Listed `CMakeLists.txt:116-118` |
| `pipeline.c`, `instance.c`, `uniform.c` | ❌ Empty | All three files are 0 bytes |
| Headers `pipeline/image/*.h` | ❌ Empty | All three headers are 0 bytes |
| Shader files on disk | ❌ Empty | `image.vert`, `image.frag` are 0 bytes (placeholders only) |
| Wired in `mint_graphics_init` | ❌ No | `graphics.c` — rectangle only |

### Platform portability

| Item | Status | Evidence |
|------|--------|----------|
| macOS file/time/VM | ✅ Done | `src/foundation/platform/mac/` (3 files); `MAP_FAILED` → NULL |
| Windows file/time | ❌ Missing | `windows_file.c` exists **empty** (0 bytes); `windows_time.c` missing; CMake still lists both |
| Linux file/time | ❌ Missing | No `src/foundation/platform/linux/`; CMake lists `linux_file.c` / `linux_time.c` |
| Windows/Linux VM for allocators | ❌ Missing | Not in CMake `PLATFORM_SRC`; would block link even with file/time stubs |
| Platform unit tests | ⚠️ Partial | `test_platform` happy-path only — see [platform.md](./platform.md) |

### Future (plan.txt roadmap)

| Item | Status | Source |
|------|--------|--------|
| ECS (pool vs archetype TBD) | ❌ Future | `plan.txt:24` |
| Scripting (Python candidate) | ❌ Future | `plan.txt:25` |
| Circle pipeline | ❌ Future | `plan.txt:33` |
| Polygon pipeline | ❌ Future | `plan.txt:34` |
| Hot reloading | ❌ Todo | `plan.txt:21` |
| Build hierarchy refactor | ✅ Done | `include/external/foundation/` on disk; CMake include dirs skip that prefix |

---

## Active WIP / uncommitted work

| Item | Status | Notes |
|------|--------|-------|
| Project structure reorg | ✅ Done | `include/external/foundation/` + CMake roots that skip `foundation/` in `#include`s |
| Image pipeline implementation | Stub files only | All `.c`/`.h`/`image.vert`/`image.frag` are **0 bytes** (IMG-1) |

---

## Known bugs and issues

Verified against source July 18, 2026. Architecture-analysis **P0** bugs listed in the user fix sweep are **Fixed** in source (same day). All **7** CTest suites passed after the fix sweep. Remaining open items below are non-P0 or out of that sweep.

### Allocators (open remnants)

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| **F-10** | **Low** | freelist | User pointer not re-aligned to requested `alignment`. |
| **AL-5** | **Low** | `arena_list_alloc` | Space check ignores bump alignment padding. |
| **MC-1** | **Info** | `memory_context` | 1 GiB `persistent_arena` unused. |

Detail: [allocators.md](./allocators.md).

### Core systems (open remnants)

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| L-6 | **Low** | `logger.c` `mint_log` | No `file->valid` check; `KB(20)` format buffer unbounded. |
| L-7 | **Low** | `logger.c` shutdown | Flags cleared but `logs[0]` metadata stale; direct handle `0` after shutdown unsafe. |
| W-2 | **Low** | `window.c` | Init caches window coords; Retina framebuffer differs until `get_size`/callback. |
| APP-2 | **Low** | `main.c` init order | `mint_logger_init` after `file_center_init` — FC `register_channel` no-op (mitigated: bootload already enables channel). |
| T-2 | **Low** | `time.c` | `mint_now()` before `mint_time_init` returns absolute monotonic (baseline 0). |
| PATH-1 | **Low** | `tests/util/test_path.c` | Thin coverage — no UNC / drive / backslash / `lexically_relative` / `path_is_under` cases. |

Detail: [core-systems.md](./core-systems.md).


### Build, integration & tooling (July 18 architecture analysis)

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| BUILD-1 | **Medium** | `shell/dbuild.sh`, `build.sh` | Each script **`rm -rf`s the other** build tree — debug/release do not coexist when using scripts. |
| BUILD-2 | **Low** | `shell/dbuild.sh`, `build.sh` | `rm compile_commands.json` without `-f`; no `set -e` on build/run/clean. |
| BUILD-3 | **Low** | `shell/clean.sh` | Only removes the tree that currently has `MintApp`; orphan dirs without binary left behind. |
| BUILD-4 | **Medium** | `CMakeLists.txt` | No `MintCore→MintPlatform` / `MintGraphics→MintCore` link edges — implicit resolution; GNU ld archive-order hazard off Apple. Observed MintApp link: Core → Graphics → Platform. |
| BUILD-5 | **Medium** | `CMakeLists.txt` | `MintGraphics` OpenGL link is **APPLE-only**; Linux/Windows GL link rules absent. |
| BUILD-6 | **Low** | `MintConfig` | `DEBUG` always on (incl. Release); batch `highest_instance_count` always compiled (CFG-1). Channel logs are runtime-gated, not `#ifdef DEBUG`. |
| CLI-1 | **Medium** | `tooling/debugger/debugger.py` | `Program.run()` calls `exit_program()` immediately — debugger UI unusable. |
| CLI-2 | **Low** | `tooling/base/fio.py` | `recurse_search` returns `rglob` generator; `bool(gen)` always True → false “found” for missing logs. |
| CLI-3 | **Low** | `debugger.py` | `--clean` only applied when `--mintonly` is set. |
| CLI-4 | **Low** | `run_mint()` | `Popen(run.sh)` without wait — CLI does not surface MintApp exit status. |
| CLI-5 | **Low** | `tooling/` | No `pyproject.toml` / requirements lock; pygame expected but undocumented in-repo. |
| CLI-6 | **Low** | `debugger.py` flag parse | Hand-rolled; values before any `--flag` → `AttributeError`. |
| CLI-7 | **Info** | `plan.txt` | `mint compile` not implemented. |

Cross-refs: ~~APP-1 / L-4~~ Fixed (harness + logs); PL-1 / PL-2 / PF-B1 (platform configure blockers). Detail: [architecture.md](./architecture.md), [build-and-dev.md](./build-and-dev.md), [tooling.md](./tooling.md).

### Data structures (open remnants)

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| DS-8 | **Medium** | `string_intern_ensure` | Marks ready without checking arena/map create success. |
| DS-9 | **Medium** | owned `hashmap_put` update | New arena key/value copies orphaned on key hit. |
| DS-12 | **Low** | `hashmap.h` comment | Stale destroy guidance. |
| DS-13 | **Low** | NULL heap | Create APIs do not reject NULL freelist. |

Detail: [data-structures.md](./data-structures.md).

### Graphics (open remnants)

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| G-20 | **Low** | `batch.c` | Instance VBO `GL_DYNAMIC_READ` + size 1 without initial `glBufferData`. |
| G-21 | **Low** | render path | No depth test; raw int depth as clip `.z`. |
| G-22 | **Low** | `fbo.c` | Incomplete until attach; no completeness check. |
| G-23 | **Low** | `texture.c` | Null/mipmap/unit-31 bind footguns (unused path). |
| IMG-1 | **Info** | image pipeline | All stubs + shaders are 0-byte; still in CMake. |
| R-2 | **Low** | `graphics.c` | Shader names are `shader_paths`-relative (`rectangle/…`); still needs repo-root CWD for that root to resolve. |
| R-4 | — | **Fixed** | `main.c` | Centered spinning gray rectangle via `mint_draw_rectangle` each frame. |
| G-24 | — | **Fixed** | `rectangle/pipeline.c` | `sizeof(rectangle_mesh.vertices)` was pointer size; upload now uses counts. |
| G-25 | — | **Fixed** | `graphics_program_compile` | Hot-reload left old shaders attached → `duplicate definition of main`; now detach/delete via `GL_ATTACHED_SHADERS` before recompile. |

Detail: [graphics.md](./graphics.md).

### Remaining (math + graphics coupling)

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| MATH-3 | Gap | `mat3.h` | No multiply / inverse / transpose yet (`mat3_ortho` done). |
| MATH-8 | **Low** | `tests/math/test_math.c` | Coverage is happy-path only — no layout, NaN/Inf, or projection contract tests. |
| MATH-6 | **Low** | `mat3.h` | Unused `#include"math/vec2.h"`. |
| MATH-7 | **Low** | `vec2_norm` | Exact-zero guard only; no epsilon / NaN policy. |
| GFX-MATH-8 | **Low** | graphics | No public camera / projection update API. |

Detail: [math.md](./math.md).

### Platform (open remnants)

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| PF-B1 / PL-1 | **Blocker** | CMake + `platform/` | Linux tree absent; Windows has empty `windows_file.c`, missing `windows_time.c`. |
| PL-2 | **Blocker** | CMake Win/Linux branches | No `*_virtual_memory.c` — allocators cannot link off macOS. |
| PF-F4 | **Low** | `mac_file.c` `file_close` | `close()` return ignored after invalidate. |
| PF-F5 | **Low** | `file.h` contract | Read/tell cannot distinguish EOF/error from zero. |
| PF-F6 | **Port** | `mac_file.c` `file_info` | `st_mtimespec` not portable to Linux (`st_mtim`). |
| PF-T2 | **Low** | `mac_time.c` | `clock_gettime` / `localtime_r` unchecked. |
| PF-V1 | **Low** | `mac_virtual_memory.c` | `munmap` errors ignored in `vm_release`. |

Detail: [platform.md](./platform.md).

### File Center (open remnants)

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| FC-4 | **Medium** | `fc_shader_cache_key` | `"vert|frag"` collides if paths contain `|`. |
| FC-5 | **Medium** | `path_intern_key` / `asset_storage_get` | Case preserved; no realpath. Bare get may hit full-path cache via search join; other aliasing (case / abs vs rel) remains. |
| FC-7 | **Medium** | `config.c` | yyjson with NULL alc → libc malloc. |
| FC-9 | **Low–Med** | `fc_make_mesh` | Double-open; xyz-only; `path_guess_kind` over-promises formats. |
| FC-10 | **Low** | `fc_make_image` | Only 3/4 channels accepted. |
| FC-11 | **Low** | `file_center.h` | MintCore includes graphics asset headers. |
| FC-12 | **Low** | `file_center_init` | Re-init without shutdown leaks storages. |

Detail: [file-center.md](./file-center.md).

### Fixed (July 18, 2026 — architecture P0 + earlier same-day sweep)

| Item | Notes |
|------|-------|
| **F-4** empty freelist growth | Grow when `head == NULL` if reserve remains |
| **A-5** commit≤reserve + Hashmap_Owned page reserve | Clamp at create |
| **AL-2 / AL-3** | NULL checks after `arena_create`; `cur` advances with `next` |
| **F-5 / F-6** fit/split accounting | Whole-block consume + correct free size |
| **F-7** partial commit | `MIN(commit_size, remaining)` |
| **F-8** NULL guards | Freelist alloc/free/realloc |
| **F-9** realloc MIN memcpy | `memcpy(..., MIN(old,new))` |
| **G-1** (allocator) `generic_allocate` | Returns `u8*` |
| **AL-4** clear NULL head | Guarded |
| **DS-1 / DS-3** | Rehash resets length + probe |
| **DS-4** | Remove RH search matches get |
| **DS-2 / DS-6** | Safe realloc + loop grow |
| **DS-5 / G-13** | Uniforms `char*` Referenced |
| **DS-7** | Empty delim rejected |
| **DS-10 / DS-11** | contains_value occupied; destroy null entries |
| **G-12** | Length to `glShaderSource` |
| **G-14** | EBO bound per VAO |
| **G-15** | `vao_link_attrib_i` |
| **G-19** | `valid` only after success; compile returns `b8` |
| **FC-6 / G-18** | Seek before shader read |
| **GFX-MATH-5/6** | Resize projection + viewport |
| **GFX-MATH-7** | CCW `mat2` fix |
| **MATH-5** + `mat3_ortho` | Column-major docs + ortho helper |
| **L-3** hex_str | `%p`/`%h` emit hex |
| **L-4** mkdir | `data/logs` + fail if open invalid |
| **L-5** register_file | Bounds + uses passed file |
| **APP-1** | `abort()` removed from harness |
| **W-1 / W-3** | NULL-handle guards; FORWARD_COMPAT on Apple |
| **FC-1** | Mode mismatch rejected; mode on `Mint_File_Handle` |
| **FC-2** | Config uses `FILE_READ` |
| **FC-3** | `hotswap.c`: register + check; in-place reload on mtime + `dirty`; bare-name reopen Fixed July 22; relative resolve; no watcher |
| **FC-8** | `asset_storage_put` no duplicate `all` |
| **PF-T1** | `time.h` monotonic vs wall docs |
| **PF-F1–F3** | file_size / truncate / seek default |
| A-1…A-4 / A-6/A-7 / AL-1 / F-1…F-3 / MAP_FAILED | Earlier same-day allocator/VM sweep |
| G-2…G-11 / GFX-MATH-1…4 / T-1 / R-1/L-2 / R-3 / window live size | Earlier graphics/core sweep |
| Generic allocator NULL-safe | allocate/realloc/free |

### Fixed earlier

| Item | Notes |
|------|-------|
| Arena bump end / inverted `MIN` / `arallocate_n` UB | Current source |
| Rectangle instance stride | `5e494ea` |
| MTH-1 / MTH-2 `vec2_sub` / `mat3_identity` | Covered by `test_math` |
| L-1 `float_str` / H-1 `equalscstr` | Covered by tests |

---

## Test surface

### Manual smoke test (engine)

```bash
mkdir -p data/logs
./mint debug --mintonly    # preferred: shell/dbuild.sh then shell/run.sh via CLI
# equivalent:
# ./shell/dbuild.sh && ./shell/run.sh
```

**Expected (current `main.c`):** Window opens; centered spinning gray (125/255) rectangle; **graceful shutdown** (APP-1 Fixed — no abort). Log lines in `data/logs/mint.log` (L-4 mkdir). **R-4** Fixed.

**Flags:** `--clean` with `--mintonly` runs `shell/clean.sh` first. Do **not** rely on bare `./mint debug` or `--debuggeronly` for engine tests — pygame UI path currently exits immediately (see [tooling.md](./tooling.md)).

**Not exercised by default:** hashmap/array stress, image pipeline, init failure paths. Foundation covered by all **7** CTest suites (passed after bugfix).

### Debug compile flags

`DEBUG` is **always** defined in `MintConfig` (Debug and Release). Channel logger macros (`ENGINE_*`, `MEMORY_*`, …) are **runtime**-level gated (default INFO) — not `#ifdef DEBUG`. Remaining compile-time use: `batch.c` / `batch.h` `highest_instance_count` under `#if defined(GRAPHICS_DEBUG) || defined(DEBUG)` (BUILD-6 / CFG-1). See `build-and-dev.md`.

### Suggested future test targets (none exist)

| Area | What to test |
|------|--------------|
| Arena | Alloc past first page; commit growth; pop/clear; commit-clamp regression (**A-5** Fixed) |
| Freelist | Empty-list growth / split / realloc shrink regressions (**F-4/F-6/F-9** Fixed) |
| Hashmap | Rehash / collision remove regressions; owned update leak (**DS-9**) |
| Array | Large `push_bytes` / OOM realloc regressions (**DS-2/DS-6** Fixed) |
| String | Empty delimiter rejected; intern init failure (**DS-8**) |
| Graphics | Multi-rectangle / resize / shader compile failure |
| Platform | `MAP_FAILED` simulation; file_open invalid paths |
| File Center | Mode mismatch regression; `\|` shader key (FC-4); case aliases |

---

## plan.txt sync

Source: `plan.txt` @ `e62680b` (matches latest commit message "Updated Plan").

| plan.txt section | KB status | Drift notes |
|------------------|-----------|-------------|
| **Implemented: Platforms (File, Time, VM)** | ✅ macOS only | Core time helpers done; **PF-T1/PF-F1–F3** Fixed; Win/Linux blockers PL-1/PL-2 |
| **Implemented: Allocators (Arena, Freelist, Arena List)** | ✅ Done | Arena incremental commit fixed (July 18) |
| **Implemented: Containers (Array, Hashmap, String)** | ✅ Mostly done | DS P0 Fixed; **DS-8/9** open; **FC-8** Fixed |
| **Implemented: Logging** | ✅ Done | Channels/levels; **L-3/L-4/L-5** Fixed |
| **Implemented: Graphics Rectangles** | ✅ Smoke path | GL P0 Fixed (G-12/14/15, DS-5); **R-4** Fixed (spinning rect in `main`); no abort (**APP-1** Fixed) |
| **Implemented: Window** | ✅ Done | Live resize; **W-1/W-3** Fixed |
| **Todo: String + log support** | ✅ Done | |
| **Todo: File Manager** | ⚠️ In progress | Loaders + caches done; **FC-1/2/3/6/8** Fixed; public FS API + real hot reload todo — see [file-center.md](./file-center.md) |
| **Todo: Hot Reloading** | ⚠️ Scoping / partial | `hotswap.c` DEBUG: in-place config/image/mesh reload + `dirty`; shaders dirty-only; no FS watcher |
| **Roadmap: ECS** | ❌ Future | |
| **Roadmap: Scripting (Python)** | ❌ Future | |
| **Improvements: Debug/log hierarchy** | ⚠️ Partial | Logger channels/levels done; TRACE flood mitigated |
| **Improvements: Circle/Polygon pipelines** | ❌ Future | |
| **Improvements: Windows platform** | ❌ Not started | Empty `windows_file.c` only; time/VM missing |
| **Improvements: Build hierarchy** | ✅ Done | `foundation/` + dual include roots |
| **Improvements: DLL / hot-reload libs** | ❌ Future | `plan.txt` — convert static libs for hot reload |
| **plan.txt CLI (`mint debug` / `mint compile`)** | ⚠️ Partial | `--mintonly` usable; UI dead (CLI-1); `mint compile` missing (CLI-7); script hazards BUILD-1…3 |

---

## Suggested next steps

Prioritized by impact and `plan.txt` alignment:

### P0 — Correctness / safety

~~**Done** July 18, 2026:~~ earlier sweep (arena commit, MAP_FAILED, G-1…G-11, logger trailing `%`, time stubs, window resize, main init guards) **and** architecture-analysis P0 list below. All **7** CTest suites passed after the fix sweep.

1. ~~**F-4**~~ / ~~**A-5**~~ / ~~**AL-2 / AL-3**~~ — Fixed (empty freelist growth; commit clamp; arena_list NULL + `cur` advance).
2. ~~**G-12**~~ / ~~**G-14 / G-15**~~ / ~~**DS-5**~~ / ~~**G-19 / FC-6**~~ — Fixed (shader length; EBO/VAO; int attribs; uniforms; valid + seek).
3. ~~**DS-1 / DS-3**~~ / ~~**DS-4**~~ / ~~**DS-6 / DS-2**~~ — Fixed (rehash; remove; array grow).
4. ~~**PF-T1**~~ / ~~**PF-F1–F3**~~ — Fixed (time docs; file_size/truncate/seek default).
5. ~~**L-3**~~ / ~~**L-4**~~ / ~~**L-5**~~ / ~~**APP-1**~~ / ~~**W-1 / W-3**~~ — Fixed (hex; mkdir; register_file; abort; window).
6. ~~**FC-1**~~ / ~~**FC-2**~~ / ~~**FC-6**~~ / ~~**FC-8**~~ — Fixed (mode reject; FILE_READ config; seek; put). **FC-3** in progress (`hotswap.c` in-place reload + `dirty`; bare-name reopen Fixed July 22). Also ~~**F-5…F-9**~~ / ~~**AL-4**~~ / ~~**G-1**~~ / ~~**DS-7/10/11**~~ / ~~**GFX-MATH-5/6/7**~~ / ~~**MATH-5**~~ + `mat3_ortho`.

**No open architecture-analysis P0 items.** Next priority is P2 features / remaining low-sev bugs.

### P1 — API completeness (plan.txt todo)

1. ~~**Logger `%s` for `String`**~~ — `%s` / `%sv` already wired in `logger.c`.
2. ~~**Fix `equalscstr`**~~ — done (`strcmp == 0`; covered by `test_core`).
3. ~~**`time_frequency` / `time_from_*`**~~ — done in `time.c`.
4. ~~**Fix `vec2_sub` / `mat3_identity`**~~ — done (covered by `test_math`).

### P2 — Features / platform

5. ~~**Document Mat3 layout + add ortho helper** (MATH-5)~~ — **Fixed** (`mat3.h` + `mat3_ortho`); still add `mat3_mul` before broader camera math.
6. ~~**Fix shader `mat2` rotation** (GFX-MATH-7)~~ — **Fixed** (CCW).
7. ~~**Resize path** (GFX-MATH-5/6)~~ — **Fixed**.
8. **Expand `test_math`** — full `mat3_from_values` slots; layout/NaN cases (MATH-8).
9. **Graphics/window unit tests** — deferred; need GL context.
10. ~~**Wire rectangle draw in `main.c`**~~ — **Done** (R-4 Fixed: centered spinning gray rect).
11. **Implement image pipeline** `.c` stubs or remove from CMake until ready.
12. **File manager next** (`plan.txt`) — public FS API + hot reload; optional absolute asset root so `shader_paths` need not be CWD-relative (R-2).
13. **Optional:** nested keys / config write if systems need more than flat load.
14. **Windows platform** — replace empty `windows_file.c`; implement file, time, **and** VM — clears PF-B1/PL-1/PL-2.
15. **Extend `test_platform`** — invalid open, truncate failures, wall-vs-mono date misuse.

### P3 — Infrastructure / build hygiene

16. ~~**Document public headers**~~ — **Done** July 18, 2026 (core/util, platform, allocators, data_structures, math, file_center, graphics).
17. **CI / GitHub Actions** — at least macOS + `shell/test.sh`.
18. **BUILD-1…3** — stop mutual tree wipe; `rm -f` + `set -e`; fix `clean.sh`.
19. **BUILD-4 / BUILD-5** — declare Core↔Platform↔Graphics link edges; add non-Apple OpenGL link before Linux port.
20. **CLI-1…4** — wait/check MintApp; fix `recurse_search`; honor `--clean` consistently; revive or drop debugger UI.
21. Use or drop unused `persistent_arena` (MC-1); gate Release `DEBUG` (BUILD-6).

---

## Recent git history (context)

| Commit | Summary |
|--------|---------|
| `2ab7fff` | Updated plan & comments in main |
| `04a690e` | Graphics uses File Center; hot-reload prep |
| `a70f3cf` | Logging comments / bootload cleanup |
| `4808c7d` | Merged File Center into main |
| `b6dcc23` | Unit tests + FC logging |
| `65927f3` | File Center loading |
| `c848827` | Path utility functions |

---

## Related knowledge docs

| Doc | Use for |
|-----|---------|
| [overview.md](./overview.md) | Vision, layout, capabilities |
| [architecture.md](./architecture.md) | CMake targets, layer diagram |
| [core-systems.md](./core-systems.md) | Logger, time, file, window detail |
| [allocators.md](./allocators.md) | Arena/freelist internals |
| [graphics.md](./graphics.md) | Pipeline and GPU module map |
| [math.md](./math.md) | Vec2/Mat3, projection layout, remaining math bugs |
| [platform.md](./platform.md) | macOS bindings, portability gaps |
| [data-structures.md](./data-structures.md) | Array/hashmap API |
| [build-and-dev.md](./build-and-dev.md) | Shell scripts, runtime setup, BUILD-* |
| [tooling.md](./tooling.md) | `mint` CLI, debugger, CLI-* |
| [file-center.md](./file-center.md) | FC loaders, caches, FC-* bugs |

Point-in-time analysis in `refactor/*.md` (June 2026) — verify against source before trusting; several findings are incorporated above with line citations.
