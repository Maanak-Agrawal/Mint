# Architecture

**Last reviewed:** July 18, 2026 (build / integration / tooling cross-cut)  
Verified against `CMakeLists.txt`, `tests/CMakeLists.txt`, `shell/*.sh`, `tooling/`, `src/client/main.c`, and macOS `build/debug/build.ninja` link lines.

## High-level layer diagram

```
┌──────────────────────────────────────────────────────────────┐
│  MintApp  (EXECUTABLE)                                       │
│    src/client/main.c                                         │
│    PRIVATE: Mint, include/internal                           │
└────────────────────────────┬─────────────────────────────────┘
                             │ links PRIVATE
                             ▼
┌──────────────────────────────────────────────────────────────┐
│  Mint  (INTERFACE aggregate)                                 │
│    MintCore + MintGraphics + MintPlatform                    │
│    (no sources; usage requirements propagate to consumers)   │
└──────┬──────────────────┬──────────────────┬─────────────────┘
       │                  │                  │
       ▼                  ▼                  ▼
┌─────────────┐   ┌──────────────┐   ┌────────────────┐
│ MintCore    │   │ MintGraphics │   │ MintPlatform   │
│ STATIC      │   │ STATIC       │   │ STATIC         │
│ + GLFW      │   │ + glad       │   │ mac file/time/ │
│ allocators  │   │ + OpenGL*    │   │ VM             │
│ containers  │   │ gpu/ pipeline│   │ + Cocoa*       │
│ window, FC  │   │              │   │ + OpenGL*      │
└──────┬──────┘   └──────┬───────┘   └────────┬───────┘
       │                 │                     │
       │  * link-time    │                     │
       │  symbols only   │                     │
       └─────────────────┴─────────────────────┘
                    (no CMake inter-lib links)
                             │
         ┌───────────────────┴───────────────────┐
         ▼                                       ▼
  include/external/foundation +                  include/internal/ (PRIVATE)
  include/external (PUBLIC)                      glad, stb_image, yyjson, fast_obj
  (skip those roots in #include paths)
```

**Key architectural choice:** `MintCore`, `MintGraphics`, and `MintPlatform` are **sibling** static libraries. CMake declares **no** `target_link_libraries` edges between them. Cross-module calls (`file_open`, `vm_page_size`, `time_now`, etc.) resolve at the **final** link of `MintApp` (or any target that links aggregate `Mint`). This keeps platform swappable but hides compile-time coupling from CMake — a deliberate dependency-inversion tradeoff with real link-order risk (see [Symbol resolution model](#symbol-resolution-model)).

---

## CMake target graph (PUBLIC / PRIVATE / INTERFACE)

### Target summary

| Target | CMake type | Role |
|--------|------------|------|
| `MintConfig` | INTERFACE | Shared compile definitions (`DEBUG`, optional debug flags) |
| `MintCore` | STATIC | Portable core: time façade, logger, memory context, window, hash, allocators, containers, util/path, file_center (+ yyjson/stb/fast_obj TUs) |
| `MintPlatform` | STATIC | OS implementations of `file`, `time`, `virtual_memory` APIs |
| `MintGraphics` | STATIC | OpenGL loader (glad), GPU wrappers, pipelines, top-level `graphics.c` |
| `Mint` | INTERFACE | Umbrella: links Core + Graphics + Platform for consumers |
| `MintApp` | EXECUTABLE | Reference client / integration harness |
| `test_*` | EXECUTABLE + CTest | Foundation unit tests under `tests/` (Core + Platform only) |

### Unit tests

Root CMake: `enable_testing()` + `add_subdirectory(tests)`. Macro `mint_add_unit_test` in `tests/CMakeLists.txt` builds each suite with **MintCore + MintPlatform**, includes `tests/` + `include/internal`, registers CTest with `WORKING_DIRECTORY` = repo root.

```
tests/
  mint_test.h
  memory/test_allocators.c
  data_structures/test_containers.c
  math/test_math.c
  platform/test_platform.c
  util/test_path.c
  core/test_core.c
  file_center/test_file_center.c
  fixtures/
```

Graphics/window not covered. Run: `bash shell/test.sh`.

### Link edges (exact CMake)

```
MintConfig
  (no link deps)

MintCore
  PUBLIC  → glfw          (find_package(glfw3 CONFIG REQUIRED); target name is `glfw`)
  PUBLIC  → MintConfig

MintPlatform
  PUBLIC  → MintConfig
  PRIVATE → Cocoa       (APPLE only; find_library)
  PRIVATE → OpenGL      (APPLE only; find_library)

MintGraphics
  PUBLIC  → MintConfig
  PRIVATE → OpenGL      (APPLE only; same ${OPENGL} variable)

Mint
  INTERFACE → MintCore, MintGraphics, MintPlatform

MintApp
  PRIVATE → Mint

test_* (unit tests)
  PRIVATE → MintCore, MintPlatform
```

**Not declared anywhere in CMake:**

- `MintCore` → `MintPlatform` (despite many Core `.c` files calling platform symbols)
- `MintGraphics` → `MintCore` (despite graphics code using `file_*`, `window_*`, `memory_context`, containers, file_center)
- `MintGraphics` → `MintPlatform`
- `MintPlatform` → `MintCore`
- Any `target_compile_options`, `target_compile_features`, install/export rules, or shader asset copying

### Observed final link line (macOS Ninja, July 18 2026)

From `build/debug/build.ninja` for `MintApp`:

```
libMintCore.a  libglfw…  libMintGraphics.a  libMintPlatform.a  -framework Cocoa  -framework OpenGL
```

For `test_*`:

```
libMintCore.a  libMintPlatform.a  libglfw…  -framework Cocoa  -framework OpenGL
```

Cocoa/OpenGL appear on the final exe even though they are `PRIVATE` on `MintPlatform` / `MintGraphics` — CMake propagates static-lib link deps into the consumer link line on this toolchain.

### Include directories (exact CMake)

| Target | PUBLIC | PRIVATE |
|--------|--------|---------|
| `MintCore` | `include/external/foundation`, `include/external` | `include/internal` |
| `MintPlatform` | `include/external/foundation`, `include/external` | `include/internal` |
| `MintGraphics` | `include/external/foundation`, `include/external` | `include/internal` |
| `MintApp` | — | `include/internal` |

Disk layout keeps `include/external/foundation/{core,platform,...}` and `include/external/graphics/`. CMake adds those as include roots so `#include` paths skip them:

```c
#include"core/logger.h"       // → include/external/foundation/core/logger.h
#include"platform/file.h"     // → include/external/foundation/platform/file.h
#include"graphics/graphics.h" // → include/external/graphics/graphics.h
```

`MintApp` does **not** set those PUBLIC roots directly. It inherits them through **transitive** `PUBLIC` include dirs on the three static libs linked via `Mint` INTERFACE.

`MintApp` adds `include/internal` **explicitly** because `main.c` includes `<glad/glad.h>` and glad lives under `include/internal/glad/`. That path is `PRIVATE` on `MintGraphics` and does **not** propagate to dependents.

### Compile definitions (`MintConfig`)

```cmake
target_compile_definitions(MintConfig INTERFACE
    DEBUG
    # MEMORY_DEBUG
    # DATA_STRUCTURE_DEBUG
    # GRAPHICS_DEBUG
)
```

`DEBUG` is **always** on (Debug and Release `CMAKE_BUILD_TYPE`). After the channel-based logger rewrite, most logging is **runtime**-gated (`MINT_LOG_INFO` defaults), not `#ifdef DEBUG`. Remaining compile-time use of `DEBUG` / `GRAPHICS_DEBUG`: `batch.c` / `batch.h` (`highest_instance_count` field and tracking).

---

## Per-target source inventory

### `MintCore` — 20 translation units

| Source | Primary headers | Notes |
|--------|-----------------|-------|
| `src/foundation/core/time.c` | `platform/time.h` | `mint_time_init`, `mint_now`, converters; calls `time_now()` (platform) |
| `src/foundation/core/logger.c` | `core/logger.h` | File-backed channel logger via `file_*` (platform); `mint_logger_hotswap` clears config `dirty` |
| `src/foundation/core/memory_context.c` | `core/memory_context.h` | Defines global `memory_context`; uses `vm_page_size()` |
| `src/foundation/core/window.c` | `core/window.h` | GLFW window; static `g_window` state |
| `src/foundation/core/hash.c` | `core/hash.h` | `hashcstr`, `equalscstr` |
| `src/foundation/allocators/*` | `allocators/*` | Arena, arena_list, freelist, generic_allocator |
| `src/foundation/data_structures/*` | `data_structures/*` | array, hashmap, string |
| `src/foundation/util/path.c` | `util/path.h` | Pure path string ops; no FS I/O |
| `include/internal/yyjson.c` | `yyjson.h` | Vendored JSON (PRIVATE include) |
| `src/foundation/file_center/*` | `file_center/*` | Config, asset_storage, `file_center.c`, **`hotswap.c`**, loaders, parsers |

**External link dependency:** GLFW only (window creation, context, events, swap).

**Implicit link dependency (undeclared):** `MintPlatform` symbols — `file_*`, `time_now`, `time_now_wall`, `time_to_date`, `vm_*`.

**Layering smell:** `file_center.h` includes `graphics/{image,mesh,shader}.h` (CPU resource types). MintCore compiles FC; no GL link required, but foundation headers depend on graphics type headers. Full FC analysis: [file-center.md](./file-center.md) (FC-11).

### `MintPlatform` — platform-conditional sources

| OS branch | Sources in CMake | Present in repo? |
|-----------|-------------------|------------------|
| `APPLE` | `mac_file.c`, `mac_time.c`, `mac_virtual_memory.c` | Yes (`src/foundation/platform/mac/`) |
| `WIN32` | `windows_file.c`, `windows_time.c` | **Partial** — `windows/windows_file.c` exists as **0-byte stub**; `windows_time.c` **missing**; no VM sources |
| `UNIX` (non-Apple) | `linux_file.c`, `linux_time.c` | **No** — paths listed but files missing; no VM |

**macOS link libraries:** `Cocoa` and `OpenGL` are linked **PRIVATE**, but **no** platform `.c` file references Cocoa APIs (dead link today). OpenGL on Platform is also unused by platform sources — graphics links OpenGL separately.

### `MintGraphics` — 15 translation units

| Source | Notes |
|--------|-------|
| `include/internal/glad/glad.c` + `src/graphics/gpu/*` | GLAD + VAO/VBO/EBO/FBO/texture/program |
| `pipeline/rectangle/*` + `pipeline/internal/batch.c` | Active rectangle pipeline |
| `pipeline/image/{instance,uniform,pipeline}.c` | **Empty stubs** (0 bytes) still listed in CMake |
| `src/graphics/graphics.c` | Subsystem init/render; uses `shader_load` (File Center) |

**Runtime shader assets** (not CMake targets; loaded by path at runtime via FC):

| Path | Used by |
|------|---------|
| `src/graphics/pipelines/rectangle/rectangle.vert/.frag` | `mint_graphics_init()` via `shader_load("rectangle/…")` + `shader_paths` |
| `src/graphics/pipeline/image/image.vert/.frag` | On disk; image pipeline not wired (still under `pipeline/`, not `pipelines/`) |

**Implicit link dependency (undeclared):** `MintCore` + `MintPlatform` symbols (`file_*` via FC, `window_*`, `memory_context`, logging).

### `MintApp` — 1 translation unit

| Source | Includes | Notes |
|--------|----------|-------|
| `src/client/main.c` | core, file_center, graphics, `<glad/glad.h>` | Integration harness; **currently aborts on first frame** (see init section) |

---

## Header layout and visibility

### Directory tree

```
include/
├── external/
│   ├── foundation/                    # CMake PUBLIC include dir (skipped in #include paths)
│   │   ├── core/                      # types, memory, memory_context, logger, window, hash
│   │   ├── platform/                  # file, time, virtual_memory
│   │   ├── allocators/                # arena, arena_list, freelist, generic_allocator
│   │   ├── math/                      # vec2, mat3
│   │   ├── data_structures/           # array, hashmap, string
│   │   ├── util/                      # path.h, to_string.h
│   │   └── file_center/               # config, asset_storage, file_center, log, priv (hotswap API in file_center.h)
│   └── graphics/                      # via CMake PUBLIC include/external
│       ├── graphics.h, mesh.h, image.h, shader.h, log.h
│       ├── gpu/
│       └── pipeline/
└── internal/                          # PRIVATE — third-party only
    ├── glad/
    ├── stb_image.h
    ├── fast_obj.h
    ├── yyjson.h
    └── yyjson.c
```

### Glad / GLFW / OpenGL visibility to consumers

| Dependency | Where linked | Where headers appear | Propagates to `MintApp`? |
|------------|--------------|----------------------|--------------------------|
| **GLFW** | `MintCore` PUBLIC | `window.c` only (`<GLFW/glfw3.h>`) | GLFW include dirs via PUBLIC link; window.h does not include GLFW |
| **glad** | Sources in `MintGraphics` | Public GPU headers + `main.c` | `include/internal` only PRIVATE — consumers must add it (`MintApp` does) |
| **OpenGL** | PRIVATE on Platform + Graphics (macOS) | Via glad after `gladLoadGL()` | Framework on final binary; **not** linked for Graphics on non-Apple |

---

## Dependency direction

### Intended layering (conceptual)

```
Client (MintApp or future game code)
    → Mint (INTERFACE)
        → MintGraphics   (rendering)
        → MintCore       (portable engine logic)
        → MintPlatform   (OS services)
```

### Actual compile-time includes (by module)

**MintCore → Platform (link-time, not CMake-declared):** logger, memory_context/allocators, time façade.

**MintGraphics → Core + Platform:** `graphics.c` (window, memory_context, file_center/`shader_load`, logging), GPU/pipeline modules (containers, logger).

**MintPlatform:** Implements `platform/*.h` only. Does not include graphics or container headers.

### Rules (enforced by convention, not tooling)

- Platform implementations live only under `src/foundation/platform/<os>/`.
- No platform-specific headers in `include/external/`.
- Graphics shaders are **not** installed or embedded; runtime paths are relative to CWD (repo root).
- Containers default to `memory_context.persistent_heap` via macros — implicit global coupling.
- File Center must be initialized before graphics shader load in the reference client.

---

## GLFW and OpenGL placement

### GLFW — owned by Core

| Concern | Location |
|---------|----------|
| `find_package(glfw3 CONFIG REQUIRED)` | Root `CMakeLists.txt` |
| `target_link_libraries(MintCore PUBLIC glfw)` | Propagates to `Mint` consumers |
| Window + GL 3.3 core context | `src/foundation/core/window.c` |
| `glfwMakeContextCurrent` | `mint_window_init` — **must run before** `gladLoadGL()` |

### OpenGL — split across Graphics + Platform (macOS)

| Step | Where | What |
|------|-------|------|
| 1 | `window.c` | Create GLFW window, make context current |
| 2 | `graphics.c` → `gladLoadGL()` | Load function pointers |
| 3 | GPU / pipelines | Call OpenGL via glad |
| Link (macOS) | `MintGraphics` PRIVATE `${OPENGL}` | Needed |
| Link (macOS) | `MintPlatform` PRIVATE `${OPENGL}` | **Redundant** — platform `.c` unused |
| Link (non-Apple) | — | **Missing** — no `OpenGL::GL` / `opengl32` rules |

### glad — owned by Graphics

- Source: `include/internal/glad/glad.c` in `MintGraphics`.
- Public GPU headers include `<glad/glad.h>`, coupling the public API to the internal loader path.

---

## Global state

| Symbol | Linkage | Defining TU | Initialized by | Shutdown |
|--------|---------|-------------|----------------|----------|
| `memory_context` | extern | `memory_context.c` | `mint_memory_context_init()` | `mint_memory_context_shutdown()` |
| logger `logs[]` / `def_log_f` | static | `logger.c` | `mint_logger_bootload()` | `mint_logger_shutdown()` |
| `fc` / `g_file_center` | extern | `file_center.c` | `file_center_init()` | `file_center_shutdown()` |
| `g_window` | static | `window.c` | `mint_window_init()` | `mint_window_shutdown()` |
| `graphics` | static | `graphics.c` | `mint_graphics_init()` | `mint_graphics_shutdown()` |
| `g_start_time` | static | `time.c` | `mint_time_init()` | No shutdown API |

**Memory context layout:** 1 GiB persistent arena, 15 MiB scratch arena, 2 GiB freelist heap (VM-backed).

---

## Initialization and shutdown order

### `MintApp` reference sequence (`src/client/main.c`, July 18 2026)

**Startup (order is load-bearing):**

| Step | Function | Prerequisites |
|------|----------|---------------|
| 1 | `mint_logger_bootload()` | Opens `data/logs/mint.log` via `file_open` — **does not mkdir**; missing parent dirs → invalid handle, silent drop |
| 2 | `mint_time_init()` | Prefer logger already bootloaded |
| 3 | `mint_memory_context_init()` | `vm_*`; `main` checks `persistent_heap == NULL` |
| 4 | `file_center_init()` | Memory context (FC allocators) |
| 5 | `mint_logger_init()` | Enables “initialized” flag for multi-file register API |
| 6 | `mint_window_init` + vsync | GLFW; checked for failure in `main` |
| 7 | `mint_graphics_init()` | Current GL context; `gladLoadGL`; **requires FC** for `shader_load`; void return — failures only set `graphics.valid = false` |

**Loop / teardown defect:** After first `mint_render()`, `main` logs and calls **`abort()`** (“faster development”). Normal shutdown path (graphics → window → FC → memory → logger) is **unreachable** in the current harness. Smoke tests via `mint debug --mintonly` / `shell/run.sh` therefore exit abnormally.

**Shutdown (intended reverse order, currently dead code):**

| Step | Function |
|------|----------|
| 1 | `mint_graphics_shutdown()` |
| 2 | `mint_window_shutdown()` |
| 3 | `file_center_shutdown()` |
| 4 | `mint_memory_context_shutdown()` |
| 5 | `mint_logger_shutdown()` |

---

## Symbol resolution model

Because static libraries are **not** linked to each other in CMake:

1. Each of `MintCore`, `MintGraphics`, `MintPlatform` compiles independently.
2. Undefined symbols remain until the **executable** (or shared lib) link step.
3. `Mint` INTERFACE pulls all three archives into `MintApp`.
4. The linker resolves `file_open`, `vm_reserve`, `time_now`, etc. across archive boundaries.

**Risk — incomplete consumer link:** Linking only `MintCore` without `MintPlatform` succeeds at CMake configure time but fails at link time.

**Risk — archive order (GNU ld):** Observed order is Core → Graphics → Platform. On single-pass linkers, Graphics objects that need Core symbols not already pulled by `main.o` can fail unless `--start-group` / `LINK_INTERFACE_MULTIPLICITY` / explicit `target_link_libraries` cycles are used. Apple `ld64` is more forgiving (verified working on macOS). This is a **portability hazard** for Linux, not a day-to-day macOS break.

**Mitigation that would work:** `target_link_libraries(MintCore PUBLIC MintPlatform)` and `target_link_libraries(MintGraphics PUBLIC MintCore MintPlatform)` (or PRIVATE + `$<LINK_LIBRARY:WHOLE_ARCHIVE,…>` as needed) so CMake encodes the DAG and propagates correct link lines.

**Mitigation that would not work alone:** Reordering INTERFACE list without declaring Core→Platform — still undeclared for IDEs/clangd and easy to regress when adding a second executable.

---

## CMake and build gaps

| Gap | Detail |
|-----|--------|
| **Broken Linux/Windows configure** | `UNIX`/`WIN32` branches list missing or empty sources; configure fails off macOS (PL-1) |
| **No VM on non-Apple branches** | Even with file/time stubs, arena/freelist need `vm_*` (PL-2) |
| **Empty `windows_file.c`** | 0-byte file under `src/foundation/platform/windows/` — not enough to satisfy WIN32 branch (`windows_time.c` still missing) |
| **No inter-lib `target_link_libraries`** | Core/Graphics/Platform deps implicit |
| **OpenGL only on APPLE for Graphics** | No Linux/Windows GL link rules |
| **Cocoa linked but unused** | Platform PRIVATE Cocoa; no source references |
| **Duplicate OpenGL link** | Platform + Graphics both PRIVATE-link OpenGL on macOS |
| **glad include not propagated** | Public headers include glad; `include/internal` is PRIVATE |
| **No shader install/copy** | CWD-relative paths via FC |
| **No `Mint` install/export** | No `install()` / `EXPORT` / FetchContent story |
| **Image pipeline stubs in build** | Empty `.c`/`.h` **and** empty `image.vert`/`.frag` still listed in CMake (IMG-1) |
| **`DEBUG` always on** | Release still defines `DEBUG`; batch debug fields always compiled in |
| **Mutual build-tree wipe** | `dbuild.sh` deletes `build/release`; `build.sh` deletes `build/debug` — trees do **not** coexist when using scripts |
| **No CI** | No `.github/` workflows |

---

## Memory model for containers (recap)

- **Array** / **Hashmap** default macros use `memory_context.persistent_heap` (freelist).
- **Hashmap** owns an **Arena_List** for entry nodes.
- **Scratch arena** exists but is unused by reference `main` / graphics init today.

---

## Related docs

- [build-and-dev.md](./build-and-dev.md) — scripts, CWD, compile flags, runtime dirs
- [tooling.md](./tooling.md) — Python `mint` CLI / debugger maturity
- [platform.md](./platform.md) — macOS implementations, missing OS branches
- [graphics.md](./graphics.md) — pipeline and GPU detail
- [core-systems.md](./core-systems.md) — logger, file, window, memory context
- [roadmap-and-status.md](./roadmap-and-status.md) — defects APP-1, PL-1/PL-2, BUILD-*
