# Build and Development

**Last reviewed:** July 18, 2026 — build / integration / tooling architecture analysis.

## Quick start (macOS)

```bash
# 1. Install dependencies
brew install cmake ninja glfw

# 2. Runtime directories (still required — logger does NOT mkdir)
mkdir -p data/logs

# 3. Build and run (from repo root):
./mint debug --mintonly   # preferred CLI: dbuild + run (no pygame UI)
# or:
bash shell/dbuild.sh      # debug → build/debug/MintApp (also deletes build/release)
bash shell/run.sh         # prefers debug binary, else release

# Unit tests:
bash shell/test.sh
```

Always run `MintApp` from the **repository root** so relative shader paths resolve. For the Python CLI (`.venv`), see [tooling.md](./tooling.md).

**Harness caveat:** Current `src/client/main.c` calls `abort()` after the first frame — smoke runs exit abnormally until that development shortcut is removed (APP-1).

---

## Requirements

### Toolchain

| Tool | Minimum | Notes |
|------|---------|-------|
| **CMake** | 3.20+ | `cmake_minimum_required(VERSION 3.20)` |
| **Ninja** | any recent | Required by `shell/*.sh` (`-G Ninja`); no Makefile fallback |
| **C compiler** | C17 | Scripts force `-DCMAKE_C_COMPILER=gcc` |
| **GCC name on PATH** | — | On macOS `/usr/bin/gcc` is typically an **Apple Clang shim**. No auto-detect or `clang` fallback. |

### External libraries

| Dependency | CMake | Linked into | Purpose |
|------------|-------|-------------|---------|
| **glfw3** | `find_package(glfw3 CONFIG REQUIRED)` | `MintCore` (`PUBLIC glfw`) | Window + OpenGL 3.3 core context |
| **OpenGL** | `find_library(OPENGL OpenGL REQUIRED)` (Apple only) | `MintPlatform`, `MintGraphics` | GL via GLAD + draw calls |
| **Cocoa** | `find_library(COCOA Cocoa REQUIRED)` (Apple only) | `MintPlatform` | Linked; **unused** by platform `.c` sources |

GLFW is **not** vendored. CMake must locate a config-package install (`glfw3Config.cmake`).

#### Installing glfw3 (macOS)

```bash
brew install glfw
# Apple Silicon: /opt/homebrew/lib/cmake/glfw3
# Intel Homebrew: /usr/local/lib/cmake/glfw3
```

If configure fails:

```bash
cmake -B build/debug -G Ninja \
  -DCMAKE_C_COMPILER=gcc \
  -DCMAKE_BUILD_TYPE=Debug \
  -Dglfw3_DIR="$(brew --prefix glfw)/lib/cmake/glfw3"
```

### Bundled (not fetched by CMake)

| Path | Role |
|------|------|
| `include/internal/glad/` | OpenGL loader (`glad.c` → `MintGraphics`) |
| `include/internal/stb_image.h` | Image decode (MintCore `parsers/image.c`; also texture) |
| `include/internal/yyjson.h` / `yyjson.c` | JSON (MintCore config) |
| `include/internal/fast_obj.h` | Wavefront OBJ (MintCore parser TU) |

No FetchContent, submodules, or package lockfile. Root `.gitattributes` marks `include/internal/**` as `linguist-vendored`.

---

## CMake targets and outputs

| Target | Type | Output (typical) |
|--------|------|------------------|
| `MintConfig` | INTERFACE | compile definitions only |
| `MintCore` | STATIC | `build/<cfg>/libMintCore.a` |
| `MintPlatform` | STATIC | `build/<cfg>/libMintPlatform.a` |
| `MintGraphics` | STATIC | `build/<cfg>/libMintGraphics.a` |
| `Mint` | INTERFACE | aggregates Core + Graphics + Platform |
| `MintApp` | EXECUTABLE | `build/<cfg>/MintApp` |
| `test_*` | EXECUTABLE + CTest | `build/<cfg>/tests/test_*` |

`<cfg>` is `debug` or `release` when using shell scripts — **but scripts wipe the other tree** (see below).

### Unit tests

Homemade harness under `tests/` (no third-party framework). Root CMake: `enable_testing()` + `add_subdirectory(tests)`. Each suite links **MintCore + MintPlatform** (no graphics/window).

| Suite | Path | Covers |
|-------|------|--------|
| `test_allocators` | `tests/memory/` | arena, freelist, arena_list, generic_allocator |
| `test_containers` | `tests/data_structures/` | array, hashmap, string |
| `test_math` | `tests/math/` | vec2, mat3 |
| `test_platform` | `tests/platform/` | file, time, virtual_memory |
| `test_path` | `tests/util/` | util/path |
| `test_core` | `tests/core/` | hash, logger policy, memory_context |
| `test_file_center` | `tests/file_center/` | config + FC loaders |

```bash
bash shell/test.sh
# or after a debug build:
ctest --test-dir build/debug --output-on-failure
```

Checks use `ENGINE_ASSERT` / channel asserts (log + abort). CTest `WORKING_DIRECTORY` = repo root. Graphics/window tests deferred.

**Link note:** `MintCore` does not CMake-link `MintPlatform`. Platform symbols resolve at the final link — see [architecture.md](./architecture.md).

There is no `install()` target and no checked-in `CMakePresets.json` (`CMakeUserPresets.json` is gitignored).

---

## Shell scripts

All scripts assume the **current working directory is the repo root** (except `test.sh`, which `cd`s to repo root from `shell/`).

| Script | Build dir | Binary | Build type | Extra / hazards |
|--------|-----------|--------|------------|-----------------|
| `shell/dbuild.sh` | `build/debug` | `build/debug/MintApp` | Debug | **`rm -rf build/release`** — destroys release tree |
| `shell/build.sh` | `build/release` | `build/release/MintApp` | Release | **`rm -rf build/debug`** — destroys debug tree + tests |
| `shell/run.sh` | — | first existing: debug, then release | — | Does **not** build; does **not** create `data/logs/`; no `set -e` |
| `shell/test.sh` | `build/debug` | CTest | Debug | `set -euo pipefail`; `mkdir -p data/logs data/test`; does **not** wipe release |
| `shell/clean.sh` | — | removes **one** tree | — | Prefers debug if `MintApp` exists there; else release; else “No executable found” (leaves orphan dirs without binary) |

Both build scripts:

1. `rm compile_commands.json` (no `-f`) — noisy error on first/clean runs; **no `set -e`**, so build continues.
2. Configure with Ninja, hard-coded `gcc`, `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`.
3. `ninja -C build/<cfg>`
4. `ln -s build/<cfg>/compile_commands.json compile_commands.json` (no `-f`; usually OK because of prior `rm`).

`shell/run.sh` logic:

```bash
if [ -f build/debug/MintApp ]; then ./build/debug/MintApp
elif [ -f build/release/MintApp ]; then ./build/release/MintApp
else echo "No executable found."
fi
```

### Exact commands (equivalent to scripts, without wiping the other tree)

**Debug:**

```bash
rm -f compile_commands.json
cmake -B build/debug -G Ninja \
    -DCMAKE_C_COMPILER=gcc \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
ninja -C build/debug
ln -sf build/debug/compile_commands.json compile_commands.json
```

**Release:** same with `build/release` / `Release`.

**Run:**

```bash
mkdir -p data/logs
./build/debug/MintApp
```

### Reconfigure / clean

| Goal | Command |
|------|---------|
| Incremental rebuild | `ninja -C build/debug` |
| Reconfigure from scratch | `rm -rf build/debug && bash shell/dbuild.sh` (note: also deletes release) |
| Keep both trees | Use manual cmake/ninja above — **do not** use `dbuild.sh`/`build.sh` |

---

## Compile definitions and logging verbosity

`MintConfig` (INTERFACE) applies to Core, Platform, and Graphics:

```cmake
target_compile_definitions(MintConfig INTERFACE
    DEBUG
    # MEMORY_DEBUG
    # DATA_STRUCTURE_DEBUG
    # GRAPHICS_DEBUG
)
```

**Important:** `DEBUG` is **always** defined for both Debug and Release.

### What `DEBUG` actually gates today

| Mechanism | Behavior |
|-----------|----------|
| Channel logger (`ENGINE_*`, `MEMORY_*`, …) | **Runtime** levels (default `MINT_LOG_INFO`) — not `#ifdef DEBUG` |
| `batch.c` / `batch.h` | `#if defined(GRAPHICS_DEBUG) \|\| defined(DEBUG)` — `highest_instance_count` always compiled in while `DEBUG` is on |
| Optional `MEMORY_DEBUG` / `DATA_STRUCTURE_DEBUG` / `GRAPHICS_DEBUG` in CMake | Commented out; redundant with unconditional `DEBUG` for batch fields |

Release builds still carry `DEBUG` and thus batch debug tracking. Log volume is primarily controlled by channel thresholds, not by stripping `DEBUG`.

---

## Runtime setup

### Working directory

Run `MintApp` from the **repo root**. Graphics loads shaders via `shader_paths`-relative names in `mint_graphics_init()` → `shader_load(...)` (boot config `data/configs/file_center.json`):

| File | Call / resolved path |
|------|----------------------|
| Rectangle vertex / fragment | `shader_load("rectangle/rectangle.vert", …)` → `src/graphics/pipelines/rectangle/…` |

Image pipeline shaders exist on disk under `src/graphics/pipeline/image/` but are not loaded. Wrong CWD → FC/`file_open` fails → graphics init marks invalid and returns (void); `main` does not check.

### `data/logs/` (logger)

`mint_logger_bootload()` opens `data/logs/mint.log` with `FILE_READ_WRITE` (`O_RDWR | O_CREAT`).

| Behavior | Detail |
|----------|--------|
| Parent dirs | **Not** created — **no `mkdir` anywhere in `src/`** (verified July 18 2026) |
| Failed open | `handle.valid = false`; writes no-op / guarded |
| User-visible failure | **None** — app continues; logs silently dropped |
| Who creates dirs | Operator / `shell/test.sh` (`mkdir -p data/logs`); **not** `run.sh`, `dbuild.sh`, or bootload |

**Required before engine smoke runs:**

```bash
mkdir -p data/logs
```

### Init order (`src/client/main.c`)

```
mint_logger_bootload()         → file_open data/logs/mint.log
mint_time_init()
mint_memory_context_init()     → checked (persistent_heap)
file_center_init()
mint_logger_init()             → enables register-file API flag
mint_window_init()             → checked
mint_window_set_vsync(true)
mint_graphics_init()           → void; failures only clear graphics.valid
  loop: poll → mint_render → ENGINE_INFO + abort()   ← APP-1
# intended teardown unreachable:
mint_graphics_shutdown / window / file_center / memory / logger
```

**Ordering constraints:**

- Bootload before code that logs during init.
- Window before graphics (`glfwMakeContextCurrent` before `gladLoadGL()`).
- File Center before graphics shader load.
- `main` does **not** check `mint_graphics_init` success (API is void).

### Memory at startup

`mint_memory_context_init()` reserves 1 GiB + 15 MiB + 2 GiB via VM. `main` checks `persistent_heap == NULL` after init.

### OpenGL / GLFW expectations

- GLFW OpenGL **3.3**, **core profile**
- VSync via `glfwSwapInterval(1)` when enabled in `main`

---

## Platform matrix

| OS | Configure | Build | Run `MintApp` | Blocker |
|----|-----------|-------|---------------|---------|
| **macOS** | ✅ | ✅ | ⚠️ aborts first frame (APP-1) | Primary dev platform |
| **Linux** | ❌ | — | — | Missing `linux_*.c`; no VM; no OpenGL link on Graphics |
| **Windows** | ❌ | — | — | `windows_file.c` is **empty**; `windows_time.c` missing; no VM |

Only `src/foundation/platform/mac/` is complete. `src/foundation/platform/windows/windows_file.c` is a 0-byte placeholder and does **not** make the WIN32 CMake branch viable.

---

## Troubleshooting

| Symptom | Likely cause | Fix |
|---------|--------------|-----|
| `Could not find glfw3` | GLFW not installed / config package | `brew install glfw`; `-Dglfw3_DIR=...` |
| `Cannot find source file: …/linux/…` or `…/windows_time.c` | Configuring off macOS | macOS only today; or implement platform sources |
| `rm: compile_commands.json: No such file…` | First run of build script | Harmless; use `rm -f` |
| Debug tree vanished after release build | `build.sh` deletes `build/debug` | Expected script behavior; use manual cmake to keep both |
| No log output / empty `mint.log` | `data/logs/` missing | `mkdir -p data/logs`; run from repo root |
| MintApp aborts immediately | APP-1 in `main.c` | Remove development `abort()` for a real smoke loop |
| Window opens but blank / no GL | `gladLoadGL` / shader load failed | Repo-root CWD; check log; ensure FC + window init |
| `No executable found` from `run.sh` | Never built | `bash shell/dbuild.sh` |
| Link errors for `file_open` / `vm_*` | Linked only `MintCore` | Link `Mint` or Core+Platform |
| Configure fails: no `gcc` | CI without GCC | Install gcc or override compiler manually |

### IDE / `compile_commands.json`

1. Run a build script once.
2. Confirm symlink at repo root.
3. File is gitignored; regenerate after clean/clone.

---

## Known tooling gaps

| Gap | Detail |
|-----|--------|
| No CI | No `.github/` workflows |
| Graphics/window not in CTest | Foundation suites only |
| No `install()` / shader bundling | CWD-relative assets |
| Hard-coded `gcc` | No compiler discovery |
| `CMAKE_EXPORT_COMPILE_COMMANDS` only via scripts | Not in `CMakeLists.txt` |
| Mutual tree wipe | `dbuild` ↔ `build` destroy each other |
| Logger no auto-mkdir | Docs previously claimed otherwise — **false** |
| Python CLI maturity | See [tooling.md](./tooling.md) |

---

## Agent workspace (gitignored)

| Path | Purpose |
|------|---------|
| `.ai/knowledge/` | Living knowledge base |
| `.ai/AGENTS.md` | Mandatory agent workflow |
| `AGENTS.md` (repo root) | Pointer → `.ai/AGENTS.md` |
| `.cursor/rules/` | Cursor rules |
| `build/` | CMake/Ninja output |
| `compile_commands.json` | IDE symlink |
| `*.log` | Runtime logs |

**Clone caveat:** Fresh clones lack `.ai/` until created locally. Build/run instructions above are self-contained from tracked sources.

### Agent checklist for build/run tasks

1. Read this doc + `architecture.md` + `platform.md`.
2. Verify against `CMakeLists.txt` and scripts (they drift).
3. On macOS: glfw3 + Ninja + CMake; `mkdir -p data/logs`.
4. Prefer `shell/test.sh` for foundation; note APP-1 for GUI smoke.
5. After changing scripts/CMake/runtime paths — update this file and `roadmap-and-status.md`.

---

## Related docs

| Doc | Topics |
|-----|--------|
| [architecture.md](./architecture.md) | Target graph, link order, header layout |
| [tooling.md](./tooling.md) | `mint` CLI, debugger |
| [platform.md](./platform.md) | macOS file/time/VM; missing Linux/Windows |
| [graphics.md](./graphics.md) | Pipelines, GPU layer, shader layout |
| [roadmap-and-status.md](./roadmap-and-status.md) | Feature status, known bugs |
| `refactor/build-and-integration.md` | June 2026 snapshot — **stale** (casing bug fixed; freelist now in CMake; logger API changed) |
