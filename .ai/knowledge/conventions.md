# Conventions and Patterns

Verified against `include/external/`, `src/`, and `CMakeLists.txt` as of **July 2026**. Mint is early-stage; conventions are emerging and **not uniformly enforced** — treat tables below as observed norms plus documented exceptions.

---

## Overview

| Layer | Prefix / pattern | Example paths |
|-------|------------------|---------------|
| Core subsystems (app lifecycle) | `mint_*` | `logger.c`, `window.c`, `memory_context.c`, `graphics.c` |
| Platform implementations | `<os>_*` in `src/foundation/platform/<os>/` | `mac_file.c`, `mac_time.c`, `mac_virtual_memory.c` |
| Domain modules | `<module>_*` (no `mint_`) | `arena_*`, `file_*`, `array_*`, `rectangle_pipeline_*` |
| GPU wrappers | short acronym + `_` | `vbo_*`, `ebo_*`, `fbo_*`, `graphics_program_*` |
| Math (header-only) | `vec2_*`, `mat3_*` | `include/external/foundation/math/` |

Public API lives under `include/external/foundation/` (core, platform, allocators, math, data_structures, file_center) and `include/external/graphics/`. Implementations live under `src/foundation/` and `src/graphics/`. `include/internal/` is third-party only. CMake PUBLIC include dirs are `include/external/foundation` and `include/external`, so `#include` paths skip those roots (`#include"platform/file.h"`, not `#include"foundation/platform/file.h"`).

---

## Naming

### Fixed-width and boolean types (`core/types.h`)

| Alias | C type | Usage |
|-------|--------|-------|
| `u8`–`u64`, `i8`–`i64` | `stdint` widths | All sizes, counts, handles stored as integers |
| `f32`, `f64` | `float`, `double` | Math, time conversions |
| `b8` | `u8` | Boolean; `true`/`false` macros (not `<stdbool.h>`) |

### Functions — by category

| Category | Pattern | Init / shutdown | Examples |
|----------|---------|-----------------|----------|
| Mint core lifecycle | `mint_<subsystem>_<verb>` | `_init` / `_shutdown` | `mint_logger_init`, `mint_memory_context_shutdown`, `mint_window_init`, `mint_graphics_init` |
| Mint core operations | `mint_<verb>` or `mint_<noun>_<verb>` | — | `mint_log`, `mint_render`, `mint_draw_rectangle_u`, `mint_window_poll_events` |
| Time queries | mixed `time_*` and `mint_*` | `mint_time_init` only | `time_now`, `time_now_wall`, `mint_now`, `time_to_s`, `time_to_date` |
| File I/O | `file_*` | — | `file_open`, `file_read`, `file_seek`, `file_info` |
| Config (file center) | `config_*` | `config_load(source, Generic_Allocator*, Config_Code*)` → `Config*` | `config_destroy(config)`; allocator stored on Config |
| Virtual memory | `vm_*` | — | `vm_reserve`, `vm_commit`, `vm_page_size` |
| Arena | `arena_*` | `arena_create` / `arena_destroy` | `arena_alloc`, `arena_pop`, `arena_clear` |
| Freelist | `freelist_*` | `freelist_create` / `freelist_destroy` | `freelist_alloc`, `freelist_free`, `freelist_reset` |
| Arena list | `arena_list_*` | `arena_list_create` / `arena_list_destroy` | `arena_list_alloc`, `arena_list_clear` |
| Generic allocator | `generic_*` | — | `generic_allocate`, `generic_free`, `generic_realloc` |
| Array | `array_*` | `array_create` / `array_destroy` | `array_push`, `array_get`, `array_pop` |
| Hashmap | `hashmap_*` | `hashmap_create` / `hashmap_destroy` | `hashmap_put`, `hashmap_get`, `hashmap_contains_key` |
| String | `string_*`, `string_view_*`, `create_string` | `create_string` / `string_destroy` | `string_concat`, `string_intern`, `string_view_indexof` |
| Path (util) | `path_*`, `hash_path` | — | `path_normalize`, `path_join`, `path_intern_key`, `path_guess_kind` |
| Hash helpers | `<name>cstr` (no underscore) | — | `hashcstr`, `equalscstr` |
| GPU objects | `<acronym>_*` | `<acronym>_create` / `_destroy` | `vbo_create`, `ebo_bind`, `texture_destroy`, `fbo_attach` |
| Graphics program | `graphics_program_*` | `graphics_program_create` / `_destroy` | `graphics_program_compile`, `graphics_program_set_uniform_mat3` |
| Pipelines | `<shape>_pipeline_*` | `<shape>_pipeline_create` / `_destroy` | `rectangle_pipeline_add`, `rectangle_pipeline_render` |
| Pipeline instances | `<shape>_*` | `<shape>_create` | `rectangle_create`, `rectangle_serialize` |
| Pipeline uniforms | `<shape>_uniform_*` | `<shape>_uniform_create` | `rectangle_uniform_set`, `rectangle_uniform_hash` |
| Batch (internal) | `batch_*` | `batch_create` / `batch_destroy` | `batch_add`, `batch_upload`, `batch_reset` |
| Math (inline) | `vec2_*`, `mat3_*` | — | `vec2_add`, `vec2_norm`, `mat3_from_values`, `mat3_identity` |
| Platform (macOS) | implied by file; no `mac_` prefix on symbols | — | `file_open` lives in `mac_file.c`; time helpers in `mac_time.c` |

**Lifecycle pairing:** subsystems that own global state use `_init` / `_shutdown` (`mint_logger_*`, `mint_memory_context_*`, `mint_window_*`, `mint_graphics_*`, `mint_time_init`). Heap/arena objects use `_create` / `_destroy`. Value-type GPU handles (`VBO`, `EBO`, `VAO`) are returned by `_create` and invalidated via `_destroy` on a pointer.

### Types and structs

| Style | When used | Examples |
|-------|-----------|----------|
| `Pascal_Case` struct tag | Most domain types | `Arena`, `Array`, `Hashmap`, `Freelist`, `Graphics_Program`, `Rectangle_Pipeline`, `Config`, `Image`, `Shader`, `Mesh` |
| `Mint_` prefix | Selected core handles / flags | `Mint_File_Handle`, `Mint_Allocation_Flags`, `Mint_Date_Time`, `Mint_Time` |
| ALLCAPS acronyms | GL wrapper structs | `VBO`, `EBO`, `VAO`, `FBO` |
| Short Pascal name | Math, instances, views | `Vec2`, `Mat3`, `Rectangle`, `Rectangle_Uniform`, `Batch`, `Texture`, `String`, `String_View` |
| `Memory_Context` | Global allocator bundle | Fields: `persistent_arena`, `scratch_arena`, `persistent_heap` |
| Opaque forward decl | Hide impl in `.c` | `typedef struct Freelist Freelist;` |
| By-value vs pointer | Mixed | `Hashmap` returned/ passed by value; `Array*`, `Arena*`, `Freelist*` are pointers |

Internal-only structs (defined in `.c`, not exported): `MintWindow` (`window.c`), `Graphics` (`graphics.c`).

### Enums

| Style | Examples |
|-------|----------|
| Enum tag: `Pascal_Case` or descriptive | `File_Mode`, `File_Seek_Mode`, `Array_Mode`, `Hashmap_Ownership` |
| Values: `Pascal_Case` or `SCREAMING_SNAKE` | `Array_Value`, `Array_Reference`; `Hashmap_Referenced`, `Hashmap_Owned`; `FILE_READ`, `FILE_WRITE`, `FILE_SEEK_END` |
| Mint-prefixed flags | `MINT_ALLOCATION_NONE`, `MINT_ALLOCATION_ZERO` |

### Macros

| Macro | Purpose | Example call |
|-------|---------|--------------|
| `KB` / `MB` / `GB` | Size literals | `arena_create(GB(1), vm_page_size())` |
| `ALIGN_UP` / `ALIGN_DOWN` | Alignment math | `ALIGN_UP(size, alignof(T))` |
| `arallocate`, `arallocate_n` | Typed arena alloc | `arallocate(arena, MyStruct, MINT_ALLOCATION_ZERO)` |
| `flallocate`, `flallocate_n`, `flrealloc` | Typed freelist alloc | `flallocate(heap, Node, 0)` |
| `allocate`, `allocate_n` | Generic allocator | `allocate(&ga, T, flags)` |
| `arr_create`, `arr_create_reserve`, `arr_create_custom` | Array factory | `arr_create(i32, Array_Value)` |
| `hmap_create`, `hmap_create_heap` | Hashmap factory | `hmap_create(cstr, MyVal, Hashmap_Owned, hashcstr, equalscstr)` |
| `MEMORY_TRACE` / `DATASTRUCTURE_*` / `GRAPHICS_*` / `FILE_CENTER_*` / `ENGINE_*` | Runtime-filtered subsystem logs | `MEMORY_TRACE("Arena %p …", arena)` |
| `mint_draw_rectangle` | Default-uniform draw sugar | Expands to `mint_draw_rectangle_u(..., {0})` |
| `Serialize_declare`, `Set_Uniforms_declare`, `VAO_Link_declare` | Callback signature helpers | Used when defining pipeline hooks |

Arena constants: `ARENA_ALIGN`, `ARENA_BASE_POS`. Array: `ARRAY_BASE_RESERVE`.

### Callback / function-pointer typedefs

| Typedef | Signature role |
|---------|----------------|
| `hashfn`, `equalsfn` | Hashmap key ops (`hashmap.h`) |
| `allocate_fn`, `free_fn`, `realloc_fn` | Generic allocator vtable (`generic_allocator.h`) |
| `Serialize`, `Set_Uniforms`, `VAO_Link` | Pipeline batch hooks (`batch.h`) — note `Pascal_Case` names for some typedefs |

### Files and directories

| Kind | Pattern | Examples |
|------|---------|----------|
| Public header | mirrors domain, snake folders | `include/external/foundation/platform/file.h`, `graphics/pipeline/rectangle/pipeline.h` |
| Implementation | same stem as primary header | `include/external/foundation/platform/file.h` → `src/foundation/platform/mac/mac_file.c` |
| Platform sources | `<os>_<domain>.c` under `src/foundation/platform/<os>/` | `mac_file.c`, `mac_time.c`, `mac_virtual_memory.c` |
| Client entry | `src/client/main.c` | Test harness; comment says main should be client-defined |
| Shaders | `<shape>.vert` / `.frag` next to pipeline | `src/graphics/pipeline/rectangle/rectangle.vert` |
| Internal third-party | `include/internal/` | `glad/`, `stb_image.h`, `yyjson.h` / `yyjson.c` — compiled into targets, not public includes |

CMake references `linux_*` and `windows_*` sources that **do not exist** yet; only `src/foundation/platform/mac/` is present.

---

## Header layout and includes

### Directory layout

```
include/
├── external/
│   ├── foundation/    # CMake PUBLIC include dir → #include"core/...", "platform/...", …
│   └── graphics/      # via include/external → #include"graphics/..."
└── internal/          # PRIVATE — glad, stb_image, yyjson
```

All public headers use `#pragma once`. No include guards with `#ifndef`.

Public API contracts use `/* … */` block comments. **Never write `*/` inside a block comment** (e.g. avoid `ENGINE_*/MEMORY_*` — use `ENGINE_*, MEMORY_*` instead). A stray `*/` ends the comment early and breaks the header for the compiler/clangd.

### Include path rules

CMake adds `include/external/foundation` and `include/external` as PUBLIC roots, so `#include` paths skip those directories:

```c
#include"core/types.h"
#include"platform/file.h"
#include"allocators/arena.h"
#include"math/vec2.h"
#include"graphics/gpu/vbo.h"
#include"graphics/pipeline/rectangle/pipeline.h"
```

**Exception:** `graphics/graphics.h` includes sibling pipeline headers without the `graphics/` prefix:

```c
#include"pipeline/rectangle/uniform.h"
#include"pipeline/rectangle/instance.h"
```

Because the file lives in `include/external/graphics/`, those resolve under the same folder. Prefer the fully qualified `graphics/pipeline/...` form in `.c` files for consistency.

### System and internal headers

| Kind | Delimiter | Examples |
|------|-----------|----------|
| C standard / POSIX | `<...>` | `<string.h>`, `<stdalign.h>`, `<fcntl.h>`, `<sys/mman.h>` |
| Third-party (linked) | `<...>` | `<GLFW/glfw3.h>`, `<math.h>` |
| Third-party (bundled, from `include/internal`) | `"..."` or `<...>` in sources with `PRIVATE include/internal` | `"yyjson.h"`, `<glad/glad.h>`, `<stb_image.h>` |
| Mint public | `"..."` without `include/` prefix | `#include"core/logger.h"` |

### Include spacing (inconsistency)

Dominant style is **no space** after `#include`:

```c
#include"core/types.h"
#include<glad/glad.h>
```

A minority of lines use a space (`#include "core/memory.h"`, `#include <stdalign.h>`). Observed in `arena.c`, `generic_allocator.h`, `memory_context.c`, `graphics.c`, `hashmap.c`, `graphics_program.c`, `rectangle/pipeline.c`. **Not enforced** — match the surrounding file when editing.

### Typical `.c` include order

1. Own module header (matching path under `include/external/`)
2. Other Mint headers (allocators, containers, graphics)
3. System / third-party headers (`<string.h>`, `<glad/glad.h>`)

Platform `.c` files include POSIX headers first, then `"core/..."`.

### Header dependency notes

- `core/memory.h` does **not** include `types.h`; comment warns `u64` must be defined first.
- Container macros (`arr_create`, `hmap_create`) require `memory_context.h` for the global `memory_context`.
- `array.h` documents that `memory_context.h` is included explicitly for macro expansion.
- Math headers are header-only with `static inline` functions.
- Allocator headers embed `static` generic-adapter functions (`arena_generic_alloc`, `freelist_generic_*`) for `Generic_Allocator` wiring.

### Opaque types

Public header exposes pointer only; struct body in `.c`:

- `Freelist` — `typedef struct Freelist Freelist;` in `freelist.h`; definition in `freelist.c`

Other structs (`Arena`, `Array`, etc.) are fully defined in public headers.

---

## Error handling

No unified `Result` type. Patterns vary by subsystem:

| Subsystem | Success | Failure | Notes |
|-----------|---------|---------|-------|
| File open | `Mint_File_Handle` with `valid == true` | `valid == false` (fd `-1`) | Handle is by value |
| Config load/parse | `Config*` + `*code == CONFIG_OK` | NULL; `*code` set | NULL `code` → `FILE_CENTER_ERROR`, return NULL (no load) |
| File read/write/seek/tell/size | byte count or `b8 true` | `0` or `false` | Guard invalid handle / NULL buffer first |
| File close | void | no-op if invalid / NULL | Invalidates handle in place |
| Arena / freelist alloc | `u8*` | `NULL` | `MEMORY_ERROR` / `MEMORY_TRACE` when logging up |
| Arena / freelist create | `Arena*` / `Freelist*` | `NULL` | VM commit failure |
| Array create | `Array*` | `NULL` | |
| Hashmap get | `void*` | `NULL` | |
| Hashmap predicates | `b8` | `false` | `hashmap_contains_key`, etc. |
| VM commit / decommit | `b8` | `false` | |
| Window init | `b8` | `false` | `ENGINE_ERROR` / `ENGINE_INFO`; may `glfwTerminate()` |
| GLAD load | void init | early `return` in `mint_graphics_init` | Leaves `graphics.valid == false` |
| Graphics shutdown / render | void | guarded by `graphics.valid` | |

### Init / shutdown discipline

Observed startup order in `main.c`:

```
mint_logger_bootload → mint_logger_init → mint_time_init → mint_memory_context_init → mint_window_init
→ mint_graphics_init → loop → reverse shutdown
```

`main.c` does **not** check return values from `mint_window_init` or allocation failures from `mint_memory_context_init`. Graphics init silently no-ops if GLAD fails.

### Logging on error

- Window: `ENGINE_ERROR` / `ENGINE_INFO`
- Allocators: `MEMORY_TRACE` / `MEMORY_ERROR` (filtered by channel level; default INFO)
- Graphics: `GRAPHICS_*` via `graphics/log.h`
- File Center: `FILE_CENTER_*` via `file_center/log.h`

There are no assert macros in project code (only in vendored `stb_image.h`).

---

## Memory conventions

### Global context

```c
extern Memory_Context memory_context;  // memory_context.h
```

Initialized in `mint_memory_context_init()` with fixed sizes:

| Field | Size | Allocator kind |
|-------|------|----------------|
| `persistent_arena` | 1 GiB reserved | Arena (page commit) |
| `scratch_arena` | 15 MiB reserved | Arena |
| `persistent_heap` | 2 GiB reserved | Freelist |

Commit chunk size for all three: `vm_page_size()`.

### Allocator roles

| Allocator | Use case | Reset style |
|-----------|----------|-------------|
| **Arena** | Bump/scoped, frame or load temp | `arena_pop`, `arena_popto`, `arena_clear`, destroy |
| **Freelist** | General heap, dynamic containers | `freelist_free`, `freelist_reset`, destroy |
| **Arena_List** | Chained bumps (hashmap entry storage) | Per-arena bump; list destroy |
| **Generic_Allocator** | Indirection via function pointers | Wraps arena or freelist |

### Container defaults

- `arr_create` / `hmap_create` macros default to `memory_context.persistent_heap`.
- Override with `arr_create_custom` / `hmap_create_heap`.
- Hashmap **owned** keys: entry bytes from `arena_list`; metadata from freelist.

### Allocation flags

`Mint_Allocation_Flags`: `MINT_ALLOCATION_NONE`, `MINT_ALLOCATION_ZERO` (zero-fill after alloc).

### Size and alignment

- Literals: `KB(n)`, `MB(n)`, `GB(n)`.
- Alignment: `ALIGN_UP` / `ALIGN_DOWN`; per-type `alignof(T)` at call sites.
- Arena base offset: `ARENA_BASE_POS` (sizeof header struct).

### Raw memory returns

Low-level alloc APIs return `u8*`; typed macros cast to `T*`. Freelist `free` takes `b8*` (implementation detail).

---

## Logging conventions

### Sink

Custom logger writes to **`data/logs/mint.log`** via `file_open` / `file_write` — not stdout/stderr. Truncate on `mint_logger_bootload()`.

### Subsystem macros

| Macro family | Header | Control |
|--------------|--------|---------|
| `ENGINE_*`, `MEMORY_*`, `DATASTRUCTURE_*` | `core/logger.h` | Runtime channel enable + level (default INFO+) |
| `GRAPHICS_*` | `graphics/log.h` | Same default dest |
| `FILE_CENTER_*` | `file_center/log.h` | Same default dest |

### `mint_log` format specifiers

Custom mini-printf (not libc `printf`):

| Spec | Type | Notes |
|------|------|-------|
| `%i` | `i64` | Signed decimal |
| `%u` | `u64` | Unsigned decimal |
| `%f` | `f64` | Fixed 6 decimal places |
| `%p` | `void*` | Hex with `0x` prefix, 16 digits |
| `%h` | `u64` | Hex (non-pointer) |
| `%c` | `char*` | C string (not a character) |
| `%s` / `%sv` | `String` / `String_View` | Owned string or view |
| `%c` | `char*` | C string (not a single char) |
| `\t` in format | — | Expands to 6 spaces |

Each line prefixed with `[YYYY-MM-DD HH:MM:SS]` from `time_to_date(time_now_wall())`.

**Gaps:** No severity levels yet (planned in `plan.txt`). No `%s` for a future owned string type. Window init incorrectly uses `%c` for window title (string) in `window.c`.

---

## CMake conventions

### Targets

| Target | Kind | Sources / role |
|--------|------|----------------|
| `MintConfig` | INTERFACE | Global compile defs (`DEBUG`; optional `*_DEBUG`) |
| `MintCore` | STATIC | Core, allocators, data structures, window (GLFW), file_center config + yyjson |
| `MintPlatform` | STATIC | OS-specific file/time/VM |
| `MintGraphics` | STATIC | GLAD, GPU, pipelines, `graphics.c` |
| `Mint` | INTERFACE | Links Core + Platform + Graphics |
| `MintApp` | EXECUTABLE | `src/client/main.c` only |

### Include directories

| Target | PUBLIC | PRIVATE |
|--------|--------|---------|
| MintCore, MintPlatform, MintGraphics | `include/external/foundation`, `include/external` | `include/internal` |
| MintApp | — | `include/internal` (for GLAD in client) |

Consumers link `Mint` or individual libraries; they get both PUBLIC roots transitively.

### Platform selection

```cmake
if (APPLE)     → src/foundation/platform/mac/*
elseif (WIN32) → src/foundation/platform/windows/*   # missing on disk
elseif (UNIX)  → src/foundation/platform/linux/*     # missing on disk
```

macOS links Cocoa + OpenGL for Platform and Graphics.

### Conventions for adding modules

1. Foundation code: header under `include/external/foundation/<domain>/`, source under `src/foundation/<domain>/`.
2. Engine subsystems: header under `include/external/<subsystem>/`, source under `src/<subsystem>/`.
3. Do **not** add Mint-authored headers to `include/internal/` (third-party only for now).
4. Append source to the appropriate library in root `CMakeLists.txt`.
5. Use `target_link_libraries` / `find_package` on the library that needs them (GLFW on MintCore).

Debug ASan/UBSan flags exist but are commented out in `MintConfig`.

---

## Graphics conventions

### Init sequence

1. GLFW window created and context current (`mint_window_init`).
2. `gladLoadGL()` in `mint_graphics_init`.
3. Shaders loaded from **repo-relative paths** at runtime, e.g. `src/graphics/pipeline/rectangle/rectangle.vert`.
4. Pipeline created with projection matrix + shader file handles + `memory_context.persistent_heap`.

Run **`MintApp` from repo root** so shader paths resolve.

### Module structure

```
graphics/
├── graphics.h / graphics.c     # Public mint_* draw API, static Graphics state
├── gpu/                          # VBO, VAO, EBO, FBO, Texture, Graphics_Program
├── pipeline/
│   ├── rectangle/                # instance, uniform, pipeline, shaders
│   ├── image/                    # sources in CMake; headers mostly stub
│   └── internal/batch.c          # Shared batching
└── mesh.h                        # Static vertex/index arrays (rectangle)
```

### Naming patterns

| Concept | Pattern | Example |
|---------|---------|---------|
| Pipeline type | `<Shape>_Pipeline` | `Rectangle_Pipeline` |
| Pipeline API | `rectangle_pipeline_*` | create, destroy, add, render |
| Instance struct | `<Shape>` | `Rectangle` with `rectangle_create`, `rectangle_serialize` |
| Uniform struct | `<Shape>_Uniform` | `rectangle_uniform_create`, `rectangle_uniform_set` |
| Draw entry | `mint_draw_rectangle_u` | Macro wrapper `mint_draw_rectangle` |
| GPU buffer | acronym | `vbo_create`, `vao_bind`, `ebo_destroy` |

### Batching model

- Instances serialized into `Array` bytes via `Serialize` callback.
- Uniforms keyed in `Hashmap` → one `Batch` per distinct uniform.
- `batch_upload` pushes instance data to GL buffers; `rectangle_pipeline_render` iterates batches.

### Value-type GPU handles

`VBO`, `EBO`, `VAO`, `FBO`, `Texture` are structs returned by value from `_create`; `_destroy` takes a pointer and zeroes GL names.

### Internal state

`graphics.c` keeps `static Graphics graphics` with `valid`, window dimensions, camera placeholder (`cam_pos`), `projection_mat`, and `rectangle_pipeline`.

Image pipeline `.c` files are in CMake but not wired through `mint_graphics_init` yet; `pipeline/image/pipeline.h` is empty.

---

## Code structure patterns

| Pattern | Where | Notes |
|---------|-------|-------|
| `static` module singleton | `g_window`, `graphics`, `g_mint_log`, `g_start_time` | Hidden state in `.c` |
| `extern` global | `memory_context` | Single process-wide allocator bundle |
| Header-only math | `vec2.h`, `mat3.h` | `static inline` helpers |
| Static mesh data | `mesh.h` | `static const` arrays |
| Generic adapters in headers | `arena.h`, `freelist.h` | `static` functions for vtable |
| By-value hashmap | `Hashmap hashmap_create(...)` returns struct | Large struct on stack |
| Serialize hooks | `void* instance` erased type | Pipeline-specific `*_serialize` |

---

## Known inconsistencies and gaps

Document these when touching related code; do not assume uniformity.

| Area | Issue |
|------|-------|
| Type prefixes | `Mint_` on some core types only; containers/allocators unprefixed |
| Time API | `mint_time_init` vs `time_now` / `mint_now` split |
| Hash naming | `hashcstr` / `equalscstr` vs typedefs `hashfn` / `equalsfn` |
| Enum value style | `FILE_READ` vs `Array_Value` vs `Hashmap_Owned` |
| Include spacing | `#include"..."` vs `#include "..."` mixed |
| `graphics.h` includes | Shorter `pipeline/...` paths vs rest of codebase |
| GPU struct names | ALLCAPS acronyms vs `Pascal_Case` elsewhere |
| Callback typedefs | `Serialize` (Pascal) vs `hashfn` (lowercase) |
| Return-value checks | `main.c` ignores window init failure |
| Window size | `mint_window_get_size` returns cached init size, not live GLFW query; `graphics.c` typo passes `&graphics.win_width` twice |
| Logger format | `%c` used for strings in window logs |
| Platform | CMake lists Linux/Windows sources that are absent |
| Image pipeline | Built but not integrated in client graphics path |
| Freelist free param | `b8*` rather than `u8*` |
| `mat3_identity` | Diagonal identity (fixed July 2026; covered by `test_math`) |
| `vec2_sub` | Component-wise subtract (fixed July 2026; covered by `test_math`) |

---

## Unit tests

Homemade CTest suites live under `tests/` (see [build-and-dev.md](./build-and-dev.md)).

| Rule | Detail |
|------|--------|
| One binary per suite `.c` | Group related APIs; split later if a file grows |
| Asserts | `ENGINE_ASSERT` / `MEMORY_ASSERT` / `DATASTRUCTURE_ASSERT` (abort on fail) |
| Boot | `#include"mint_test.h"` — `mint_test_boot` or `mint_test_boot_memory` |
| Link | MintCore + MintPlatform only (no graphics/window for now) |
| CWD | Repo root (fixtures, `data/logs`) |
| Add a suite | New `.c` under the right `tests/<area>/`; call `mint_add_unit_test(...)` in `tests/CMakeLists.txt` |
| Run | `bash shell/test.sh` |

---

## Agent maintenance

When updating `.ai/knowledge/` after substantive work (see `.ai/AGENTS.md`):

1. **Re-verify conventions** — sample `include/external/` and matching `src/` before editing this file; naming drifts fast in early-stage code.
2. **Sync CMake** — if sources or targets change, update this doc and `architecture.md`.
3. **Record new patterns** — add a row to the relevant table (naming, error handling, graphics) rather than prose-only notes.
4. **Track inconsistencies** — when fixing a convention bug, remove or update the row in *Known inconsistencies* and note the fix in `roadmap-and-status.md`.
5. **Include style** — when adding files, prefer `#include"domain/header.h"` (no space) to match the majority of existing headers.
6. **New subsystems** — if a domain gains enough API surface, ensure `overview.md` / domain doc exists; extend naming tables here.
7. **Last reviewed** — bump `roadmap-and-status.md` date when convention or pattern docs change materially.

**Gitignored agent files:** `.ai/`, root `AGENTS.md`, `.cursor/rules/` — local only; not in remote repo. Knowledge in `.ai/knowledge/` may still exist on developer machines that created it.

**Do not** duplicate long code blocks from source; cite paths and symbol names. Prefer tables for scanability.
