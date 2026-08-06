# Overview

**Last reviewed:** July 17, 2026 (unit tests)

## What is Mint?

Mint is a **C17 game/engine foundation** built from scratch with minimal reliance on the C standard library for I/O and allocation. The codebase is organized into four CMake layers — **core** (portable logic), **platform** (OS bindings), **graphics** (OpenGL via GLAD), and a client executable — linked through a single aggregate target `Mint`.

The project has moved beyond pure infrastructure: windowing (GLFW), a batched rectangle rendering pipeline, generic containers, and a global memory context are implemented and exercised by `MintApp`. ECS, scripting, additional pipelines, and cross-platform support remain future work per `plan.txt`.

| Attribute | Value |
|-----------|-------|
| Language | C17 (`CMakeLists.txt` sets `CMAKE_C_STANDARD 17`) |
| Build | CMake 3.20+, Ninja, GCC |
| Primary platform | macOS (builds and runs) |
| Commits | 43 on `master` (as of `e62680b`, 2026-07-08) |
| Source files | 32 `.c`, 35 `.h` (excluding build artifacts) |
| Executable | `MintApp` — window + render loop smoke test |

---

## Project phase

Mint is in an **early interactive-rendering phase**: core systems, allocators, containers, logging, macOS platform bindings, GLFW windowing, and a working rectangle pipeline are in place. The client is still a harness, not a game.

### Evolution (from git history)

| Phase | Approx. commits | Milestones |
|-------|-----------------|------------|
| Foundation | `4d5fd53` → `e4fcd20` | macOS file/time, basic logging, file API |
| Memory & containers | mid-history | Arena, freelist, arena list, array, hashmap, memory context |
| Math & window | `ff98f84` → `b05c609` | Vec2, Mat3, GLFW window wrapper |
| Graphics | `30de784` → `6dd6f1e` | GPU primitives, batch, rectangle pipeline, `graphics.c` entry API |
| Planning sync | `e62680b` | `plan.txt` updated to reflect current state |

Recent work: logger hierarchy, **Python `mint` CLI**, file-center loaders, and **foundation unit tests** (`tests/` + `shell/test.sh`). Prefer `./mint debug --mintonly` for engine smoke tests (see [tooling.md](./tooling.md)). Graphics/window tests deferred.

---

## Design goals

Each goal maps to concrete paths in the repo.

| Goal | Rationale | Key paths |
|------|-----------|-----------|
| **Platform independence** | Portable headers; OS code isolated under `src/foundation/platform/` | `include/external/foundation/platform/file.h`, `time.h`, `virtual_memory.h` → `src/foundation/platform/mac/mac_*.c` |
| **Custom memory** | Avoid malloc/free for engine lifetime; VM-backed allocators | `include/external/foundation/allocators/`, `src/foundation/allocators/`, `src/foundation/core/memory_context.c` |
| **Minimal stdio** | Logging via custom file API, not printf/stdio for app output | `src/foundation/core/logger.c` → `data/logs/mint.log`; hand-rolled `mint_log` format subset |
| **Modular CMake** | Static libs per layer + INTERFACE aggregate | `CMakeLists.txt` — `MintCore`, `MintPlatform`, `MintGraphics`, `Mint` |
| **Debug instrumentation** | Subsystem log macros gated by compile definitions | `MintConfig` in `CMakeLists.txt`; macros in `include/external/foundation/core/logger.h` |
| **Generic containers** | Type-erased array/hashmap usable from macros | `include/external/foundation/data_structures/array.h`, `hashmap.h` |
| **Batch-friendly 2D rendering** | Instanced rectangle draws grouped by uniform state | `src/graphics/pipeline/rectangle/`, `src/graphics/pipeline/internal/batch.c` |

---

## Repository layout (complete tree)

```
Mint/
├── CMakeLists.txt              # All CMake targets and source lists
├── plan.txt                    # Informal roadmap (authoritative for intent)
├── AGENTS.md                   # Agent workflow pointer (gitignored — see .ai/AGENTS.md)
├── .gitignore                  # Ignores build/, .ai/, AGENTS.md, *.log, etc.
│
├── include/
│   ├── external/
│   │   ├── foundation/         # CMake PUBLIC → #include"core/...", "platform/...", …
│   │   │   ├── core/           # types, memory, memory_context, logger, window, hash
│   │   │   ├── platform/       # file, time, virtual_memory
│   │   │   ├── allocators/     # arena, arena_list, freelist, generic_allocator
│   │   │   ├── math/           # vec2, mat3 (header-only)
│   │   │   ├── data_structures/# array, hashmap, string
│   │   │   └── file_center/    # config.h, asset_storage.h, file_center.h, log.h
│   │   └── graphics/           # via include/external → #include"graphics/..."
│   └── internal/               # PRIVATE — third-party only (glad, stb_image, yyjson)
│
├── src/
│   ├── foundation/             # not a subsystem
│   │   ├── core/               # logger, time, memory_context, window, hash
│   │   ├── allocators/         # arena, arena_list, freelist, generic_allocator
│   │   ├── data_structures/    # array, hashmap, string
│   │   ├── file_center/        # config, asset_storage, file_center, loaders/, parsers/
│   │   └── platform/
│   │       ├── mac/            # mac_file, mac_time, mac_virtual_memory (implemented)
│   │       └── windows/        # windows_file.c stub; CMake also expects windows_time.c
│   ├── graphics/               # engine subsystem
│   │   ├── graphics.c
│   │   ├── gpu/
│   │   └── pipeline/           # internal/batch, rectangle, image (+ shaders)
│   └── client/
│       └── main.c              # MintApp harness
│
├── mint                        # CLI → .venv python -m tooling
├── tooling/                    # mint CLI + pygame debugger (see tooling.md)
├── tests/                      # Homemade CTest unit tests (foundation)
├── shell/                      # build.sh, dbuild.sh, run.sh, clean.sh, test.sh
├── data/logs/
└── refactor/                   # June 2026 point-in-time analysis (may be stale)
```

**Not in tree but referenced by CMake:** `src/foundation/platform/linux/linux_file.c`, `linux_time.c`; `src/foundation/platform/windows/windows_time.c`.

**Gitignored locally:** `.ai/` (knowledge base + agent instructions), `AGENTS.md`, `build/`, `compile_commands.json`, `.venv/`.

---

## Build system

### Shell scripts

| Script | Output | Notes |
|--------|--------|-------|
| `shell/dbuild.sh` | `build/debug/MintApp` | Debug; symlinks `compile_commands.json` to repo root |
| `shell/build.sh` | `build/release/MintApp` | Release build |
| `shell/run.sh` | — | Prefers debug binary; does **not** create `data/logs/` |

Both configure scripts hard-code `-DCMAKE_C_COMPILER=gcc` and `-G Ninja`.

### CMake targets

| Target | Type | Role | Key sources / links |
|--------|------|------|---------------------|
| `MintConfig` | INTERFACE | Compile definitions | `DEBUG` always on; `MEMORY_DEBUG`, `DATA_STRUCTURE_DEBUG`, `GRAPHICS_DEBUG` commented out |
| `MintCore` | STATIC | Portable core + memory allocators + containers + window + config | `.c` under `src/foundation/` + `include/internal/yyjson.c`; links **glfw** + `MintConfig`; PUBLIC `include/external/foundation` + `include/external` |
| `MintPlatform` | STATIC | OS file/time/VM | mac: 3 files; WIN32/UNIX branches list missing sources |
| `MintGraphics` | STATIC | OpenGL rendering | glad + gpu + pipeline + `graphics.c`; links OpenGL on Apple |
| `Mint` | INTERFACE | Engine aggregate | Links Core + Graphics + Platform |
| `MintApp` | EXE | Test harness | `src/client/main.c`; PRIVATE `Mint`; PRIVATE `include/internal` (for glad) |

### External dependencies

| Dependency | Consumed by | CMake declaration |
|------------|-------------|-------------------|
| **glfw3** | `MintCore` (window) | `find_package(glfw3 CONFIG REQUIRED)` |
| **OpenGL** | `MintPlatform`, `MintGraphics` (macOS) | `find_library(OPENGL OpenGL REQUIRED)` |
| **Cocoa** | `MintPlatform` (macOS) | `find_library(COCOA Cocoa REQUIRED)` |

**Link note:** `MintCore` does not link `MintPlatform` directly; symbol resolution happens when `MintApp` links the aggregate `Mint` target. See `architecture.md` for the dependency diagram.

---

## Capabilities by layer

### Core (`MintCore`)

| Area | Status | API / implementation |
|------|--------|----------------------|
| Fixed-width types | Done | `include/external/foundation/core/types.h` |
| Memory macros | Done | `include/external/foundation/core/memory.h` — `KB`/`MB`/`GB`, `ALIGN_UP`/`ALIGN_DOWN` |
| Global memory context | Done | `memory_context.c` — 1 GiB persistent arena, 15 MiB scratch arena, 2 GiB freelist heap |
| Logger | Done | `mint_log` with `%i` `%u` `%f` `%p` `%h` `%c` (C string via `%c`); timestamps via `time_to_date(time_now_wall())`; writes to `data/logs/mint.log` |
| Time | Partial | `time_now`, `time_now_wall`, `mint_now`, `time_to_s`/`time_to_ms`, `time_to_date` implemented; `time_frequency`, `time_from_seconds`, `time_from_ms` declared in `time.h` but not implemented |
| Hash helpers | Done | `hashcstr`, `equalscstr` (`strcmp == 0`) in `src/foundation/core/hash.c` |
| Window (GLFW) | Done | `mint_window_init/shutdown`, poll, swap, vsync, size, native handle — `src/foundation/core/window.c` |
| Config (file center) | Done (flat load) | FC primitive like Image (`source`, `dirty`, `handle`); `config_load` / `config_get_*`; yyjson private |

### Platform (`MintPlatform`)

| OS | File I/O | Time | Virtual memory | Build status |
|----|----------|------|----------------|--------------|
| **macOS** | `mac_file.c` | `mac_time.c` | `mac_virtual_memory.c` (mmap/mprotect/munmap) | Builds and runs |
| **Linux** | — | — | — | CMake lists `linux_file.c`, `linux_time.c` — **files missing** |
| **Windows** | `windows_file.c` (0 bytes) | — | — | CMake lists `windows_time.c` — **file missing** |

Public platform API lives in `include/external/foundation/platform/` — no OS-specific public headers.

### Allocators (`MintCore`)

| Allocator | Backing | Key operations | Used by |
|-----------|---------|----------------|---------|
| **Arena** | VM reserve + incremental commit | alloc, pop, clear, destroy | Memory context persistent/scratch arenas |
| **Freelist** | VM reserve + commit growth | alloc, free, realloc, reset, split/merge | Memory context heap; array backing storage |
| **Arena list** | Chain of arenas | push arena, alloc across chain | Hashmap entry storage |
| **Generic allocator** | Function-pointer wrapper | Uniform alloc/free/realloc interface | APIs that accept any allocator |

Macros: `arallocate`, `flallocate`, `hmap_create`, etc. — see `allocators.md`.

### Data structures (`MintCore`)

| Container | Modes | Backing | Notes |
|-----------|-------|---------|-------|
| **Array** | `Array_Value` / `Array_Reference` | Freelist | push/pop/insert/remove/reserve; macro helpers `arr_create` |
| **Hashmap** | `Hashmap_Owned` / `Hashmap_Referenced` keys | Freelist + arena list | open addressing; macro `hmap_create` |

String type is implemented (`string.h` / `string.c`); logger `%s` support is still todo.

### Math (header-only, included by graphics)

| Type | Location | Status |
|------|----------|--------|
| `Vec2` | `include/external/foundation/math/vec2.h` | Inline ops including correct `vec2_sub` |
| `Mat3` | `include/external/foundation/math/mat3.h` | `mat3_from_values`, `mat3_identity` (diagonal) |

### Graphics (`MintGraphics`)

| Component | Status | Paths |
|-----------|--------|-------|
| GLAD loader | Done | `include/internal/glad/glad.c` |
| GPU objects | Done | `src/graphics/gpu/` — VAO, VBO, EBO, FBO, texture, shader program |
| Image loading (stb) | ✅ FC | `parsers/image.c` in MintCore; `image_load` caches `Image*` |
| Batch system | Done | `src/graphics/pipeline/internal/batch.c` |
| **Rectangle pipeline** | Done | Full impl: `pipeline.c`, `instance.c`, `uniform.c`; shaders `rectangle.vert`/`rectangle.frag`; batched by uniform via hashmap |
| **Image pipeline** | Stub only | All `.c`/`.h` under `pipeline/image/` are **0 bytes**; placeholder shaders empty; compiled into target but unused |
| Entry API | Done | `mint_graphics_init`, `mint_graphics_shutdown`, `mint_draw_rectangle`/`mint_draw_rectangle_u`, `mint_render` |

`mint_render()` clears to dark blue-gray (`0.08, 0.08, 0.1`), renders rectangle batches, swaps buffers.

Known graphics init issues (see `roadmap-and-status.md`): window height not read correctly in `graphics.c`; duplicate `file_close` on vertex shader handle.

### Client (`MintApp`)

`src/client/main.c` initializes subsystems in order — logger → time → memory context → window (800×800, vsync) → graphics — then loops poll/render until close, then shuts down in reverse. **No draw calls** in the harness; the window shows a cleared background only.

---

## Roadmap alignment (`plan.txt`)

Mapping from `plan.txt` (commit `e62680b`) to source verification.

### Implemented (confirmed in source)

| plan.txt item | Evidence |
|---------------|----------|
| Platforms — File, Time, Virtual Memory | `src/foundation/platform/mac/mac_file.c`, `mac_time.c`, `mac_virtual_memory.c` |
| Allocators — Arena, Freelist, Arena List | `src/foundation/allocators/*.c` |
| Containers — Dynamic Array, Hashmap | `src/foundation/data_structures/array.c`, `hashmap.c` |
| Logging | `src/foundation/core/logger.c` |
| Graphics — Rectangles | `src/graphics/pipeline/rectangle/pipeline.c` + `graphics.c` |
| Window | `src/foundation/core/window.c` (GLFW) |

### Todo (in plan.txt, not in source)

| Item | Notes |
|------|-------|
| String (+ log `%s` support) | No `string.h`/`string.c` in tree |
| File manager | Not started |
| Hot reloading | Not started |

### Roadmap (future)

| Item | plan.txt detail |
|------|-----------------|
| ECS | Architecture TBD (pool-based vs archetypes) |
| Scripting | Python (current choice) |
| Circle pipeline | Particles; ideally compute shader where available |
| Polygon pipeline | Sparks, water, etc. |
| Windows platform | Priority over Linux (author has no Linux machine) |
| Logger severity | Trace/Debug/Error/Assert hierarchy; reduce log flood |
| Build hierarchy | Possible CMake restructure for maintainability |

### Improvements tracked in plan but not started

- More debug options / logger hierarchy
- Expanded window API
- Cross-platform platform layer (Windows first)

---

## Test surface

Mint has **no formal test framework, no unit tests, and no CI**. Validation is manual via `MintApp`.

### Prerequisites

```bash
mkdir -p data/logs          # required before mint_logger_init()
./shell/dbuild.sh           # or ./shell/build.sh for release
```

### Run

```bash
./shell/run.sh              # from repo root (shader paths are CWD-relative)
```

### Expected behavior

| Step | What happens |
|------|--------------|
| Init | Logger truncates `data/logs/mint.log`; memory context allocates VM-backed arenas/heap; 800×800 GLFW window opens |
| Loop | Dark clear color each frame; no rectangles queued in current `main.c` |
| Shutdown | Graphics → window → memory context → logger torn down in order |
| Logs | Timestamped lines in `data/logs/mint.log`; verbose when `DEBUG` enables subsystem macros |

### What is not tested automatically

- Allocator edge cases, hashmap collisions, arena commit growth
- Rectangle draw correctness (no instances submitted in harness)
- Image pipeline (stubs)
- Non-macOS platforms
- Time API stubs (`time_frequency`, etc.)

---

## Related documentation

| Doc | Scope |
|-----|-------|
| [architecture.md](./architecture.md) | Layer diagram, link order, header visibility |
| [build-and-dev.md](./build-and-dev.md) | Requirements, scripts, runtime setup |
| [roadmap-and-status.md](./roadmap-and-status.md) | Feature checklist, known bugs, next steps |
| [core-systems.md](./core-systems.md) | Logger, time, file, VM, window detail |
| [allocators.md](./allocators.md) | Arena/freelist/arena_list internals |
| [data-structures.md](./data-structures.md) | Array/hashmap API and ownership |
| [graphics.md](./graphics.md) | Pipeline and GPU layer detail |
| [platform.md](./platform.md) | macOS bindings and portability gaps |
| [math.md](./math.md) | Vec2/Mat3 status and bugs |
| [conventions.md](./conventions.md) | Naming, headers, error handling |

Point-in-time analysis in `refactor/` (June 2026) may be stale — always verify against source and this knowledge base.
