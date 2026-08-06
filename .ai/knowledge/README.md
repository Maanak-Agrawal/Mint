# Mint — Repository Knowledge Base

Living map of the Mint C17 game/engine foundation for AI agents and human contributors. Docs here are **orientation, not ground truth** — verify claims against `CMakeLists.txt`, headers, and implementations before acting.

**Last reviewed:** July 22, 2026 (hotswap bare-name reload fix + `config_reload`)

**Workflow source of truth:** [../AGENTS.md](../AGENTS.md) (repo-root [AGENTS.md](../../AGENTS.md) is a short pointer; both are gitignored locally).

---

## Agent workflow (required)

| Phase | Action |
|-------|--------|
| **Before work** | Read this index → open every doc in [Task routing](#task-routing-which-doc-for-x) that applies → verify against source → check `plan.txt` and recent git history for drift. |
| **After work** | Update affected domain doc(s) and **`roadmap-and-status.md`** (feature checklist, known bugs, **Last reviewed** date). Update this index if files are added, renamed, or removed. |
| **New subsystem** | Create `.ai/knowledge/<topic>.md`, add a Contents row here, add a routing row in `../AGENTS.md`. Touch `overview.md` / `architecture.md` if the repo map changes. |
| **When in doubt** | Update knowledge. Skip only for purely cosmetic changes with no behavior/API/build impact, or when the user explicitly opts out. |

Updating `.ai/knowledge/` is **mandatory** after substantive code changes — it overrides general rules against writing markdown elsewhere. Cursor enforces this via `.cursor/rules/mint-knowledge-base.mdc`.

### Completion checklist (before marking a task done)

- [ ] Identified which knowledge file(s) apply
- [ ] Updated factual content (APIs, modules, targets, behavior, bugs)
- [ ] Updated `roadmap-and-status.md` — checklist, known issues, **Last reviewed**
- [ ] Updated this README if the file set changed
- [ ] Did not create markdown outside `.ai/knowledge/` unless the user asked

---

## Task routing (which doc for X)

| If you are working on… | Read / update |
|------------------------|---------------|
| Project vision, repo layout, high-level capabilities | [overview.md](./overview.md) |
| CMake targets, layer diagram, header layout, global state, link order | [architecture.md](./architecture.md) |
| Build scripts, compiler/toolchain, runtime setup, debug flags, agent gitignored paths | [build-and-dev.md](./build-and-dev.md) |
| Python `mint` CLI, debugger UI, `tooling/` | [tooling.md](./tooling.md) |
| Types, logger, time, file I/O, path helpers (`util/path`), virtual memory, window (GLFW), hash, memory context, init order | [core-systems.md](./core-systems.md) |
| File Center / asset loading (`Asset_Storage`, loaders, config registry, hot-reload stubs) | [file-center.md](./file-center.md) |
| Arena, freelist, arena list, generic allocator, memory-context wiring | [allocators.md](./allocators.md) |
| Array, hashmap, string, Robin Hood / ownership bugs, graphics/FC container usage | [data-structures.md](./data-structures.md) |
| Vec2, Mat3, projection math, known math bugs | [math.md](./math.md) |
| OpenGL/GLAD, GPU objects, rectangle/image pipelines, `mint_render` | [graphics.md](./graphics.md) |
| Per-API macOS file/time/VM, error semantics, CMake branches, port checklist | [platform.md](./platform.md) |
| Naming, includes, error handling, logging/CMake/graphics patterns | [conventions.md](./conventions.md) |
| Feature status, known bugs, next steps, test surface, `plan.txt` sync | [roadmap-and-status.md](./roadmap-and-status.md) — **touch on every substantive task** |
| Informal roadmap intent (not verified checklist) | `plan.txt` at repo root |
| June 2026 point-in-time analysis (may be stale) | `refactor/*.md` — verify before trusting |

---

## Contents

| Document | One-line summary |
|----------|------------------|
| [overview.md](./overview.md) | What Mint is (C17 engine foundation), repo tree, design goals, CMake target roles, and current July 2026 capabilities from core through graphics. |
| [architecture.md](./architecture.md) | Layer diagram, CMake graph, implicit Core↔Platform↔Graphics links, MintApp init (incl. FC + APP-1), link-order risks. |
| [build-and-dev.md](./build-and-dev.md) | Toolchain, `shell/*.sh` hazards (mutual tree wipe), `data/logs` (no auto-mkdir), DEBUG/CFG-1, platform matrix. |
| [tooling.md](./tooling.md) | `mint` CLI, `--mintonly`, debugger UI dead (CLI-1…7), relation to `shell/`. |
| [core-systems.md](./core-systems.md) | Portable core APIs; L-3/4/5, APP-1, W-1/W-3 Fixed; Config API + FC pointer. |
| [file-center.md](./file-center.md) | File Center: caches, search roots (bare-name + `asset_storage_resolve` for any relative), `loaders/*`; FC-1/2/6/8 Fixed; FC-3 `hotswap.c` DEBUG in-place reload (bare-name reopen Fixed) + `dirty`. |
| [allocators.md](./allocators.md) | VM-backed arena/freelist/arena_list/generic; architecture P0 Fixed (F-4/A-5/AL-2…); F-10/AL-5/MC-1 remain. |
| [data-structures.md](./data-structures.md) | Array/hashmap/string; DS P0 Fixed; DS-8/9 open; graphics/FC consumers |
| [math.md](./math.md) | Header-only `Vec2` / `Mat3`; MATH-5 + `mat3_ortho` + GFX-MATH-5/6/7 Fixed. |
| [graphics.md](./graphics.md) | MintGraphics: GLAD, rectangle batching, GPU wrappers; G-12+ / G-24 / R-4 Fixed; empty image stubs. |
| [platform.md](./platform.md) | Per-API macOS file/time/VM; PF-T1/F1–F3 Fixed; Win/Linux blockers; port checklist. |
| [conventions.md](./conventions.md) | Naming (`snake_case`, `Mint_` prefixes), `#include"core/..."` style, error-handling patterns, memory/logging/CMake/graphics conventions, agent maintenance notes. |
| [roadmap-and-status.md](./roadmap-and-status.md) | Feature checklist, known bugs (P0 Fixed July 18), next steps, test commands. |

---

## Quick facts

| Topic | Detail |
|-------|--------|
| **Language** | C17 |
| **Build** | CMake 3.20+, Ninja, GCC (hard-coded in shell scripts), **glfw3** (`find_package` REQUIRED) |
| **Primary platform** | macOS — only platform with complete sources |
| **Static libraries** | `MintCore`, `MintPlatform`, `MintGraphics` |
| **Aggregate target** | `Mint` (INTERFACE — Core + Graphics + Platform) |
| **Executable** | `MintApp` — GLFW window + OpenGL render loop smoke test |
| **Config target** | `MintConfig` — `DEBUG` on; optional `MEMORY_DEBUG`, `DATA_STRUCTURE_DEBUG`, `GRAPHICS_DEBUG` |
| **Public headers** | `include/external/foundation/` + `include/external/graphics/` (CMake skips those roots in `#include` paths) |
| **Private headers** | `include/internal/` (GLAD, stb_image, yyjson, fast_obj — no Mint-authored headers) |
| **Runtime** | Logger mkdir `data/logs` (**L-4** Fixed); run from repo root; shaders via `shader_paths` (`src/graphics/pipelines/`); prefer `./mint debug --mintonly` (no abort) or `shell/test.sh` for foundation |
| **Global memory** | 1 GiB persistent arena, 15 MiB scratch arena, 2 GiB freelist heap (`memory_context`) |
| **Graphics** | OpenGL 3.3 core via GLAD; rectangle pipeline live; image pipeline compiled but not wired in init |
| **Containers** | Array + Hashmap in MintCore; default heap = `memory_context.persistent_heap` |
| **Tests / CI** | Foundation CTest suites in `tests/` (`shell/test.sh`); graphics/window not covered; no CI |
| **Agent files** | `.ai/`, root `AGENTS.md`, `.cursor/rules/` — gitignored, local only |

---

## Source tree (at a glance)

```
Mint/
├── CMakeLists.txt              # MintConfig, MintCore, MintPlatform, MintGraphics, Mint, MintApp
├── plan.txt                    # Informal roadmap (intent; verify against roadmap-and-status.md)
├── include/
│   ├── external/
│   │   ├── foundation/         # PUBLIC include dir → #include"core/...", "platform/...", …
│   │   │   ├── core/           # types, memory, memory_context, logger, window, hash
│   │   │   ├── platform/       # file, time, virtual_memory
│   │   │   ├── allocators/     # arena, arena_list, freelist, generic_allocator
│   │   │   ├── math/           # vec2, mat3 (header-only)
│   │   │   ├── data_structures/# array, hashmap, string
│   │   │   ├── util/           # to_string.h (header), path.h
│   │   │   └── file_center/    # config.h, asset_storage.h, file_center.h, log.h (WIP)
│   │   └── graphics/           # PUBLIC via include/external → #include"graphics/..."
│   └── internal/               # PRIVATE — glad, stb_image, yyjson
├── src/
│   ├── foundation/             # not a subsystem
│   │   ├── core/               # logger, time, window, hash, memory_context
│   │   ├── allocators/         # arena, arena_list, freelist, generic_allocator
│   │   ├── data_structures/    # array, hashmap, string
│   │   ├── util/               # path.c
│   │   ├── file_center/        # config, asset_storage, file_center, loaders/, parsers/
│   │   └── platform/mac/       # mac_file, mac_time, mac_virtual_memory
│   ├── graphics/               # engine subsystem — gpu/, pipeline/, graphics.c
│   └── client/main.c           # MintApp entry
├── mint                        # CLI wrapper → .venv/bin/python -m tooling
├── tooling/                    # Python mint CLI + debugger (see tooling.md)
├── shell/                      # build.sh (release), dbuild.sh (debug), run.sh, clean.sh, test.sh
├── tests/                      # Homemade unit tests + fixtures
├── data/logs/                  # Runtime log dir — create before run
└── refactor/                   # June 2026 analysis snapshots (verify before use)
```

### `.ai/` layout (gitignored)

```
.ai/
├── AGENTS.md                   # Full mandatory agent workflow + file routing table
├── subagents/                  # Custom Cursor subagents (architecture/algorithm analysis)
└── knowledge/                  # ← you are here
    └── *.md                    # Living domain docs indexed by this file
```

---

## CMake targets (summary)

| Target | Type | Role |
|--------|------|------|
| `MintConfig` | INTERFACE | Shared compile definitions (`DEBUG`, optional subsystem debug flags) |
| `MintCore` | STATIC | Core, allocators, containers, window (GLFW), file_center config + yyjson |
| `MintPlatform` | STATIC | OS file, time, virtual memory (macOS only today) |
| `MintGraphics` | STATIC | GLAD, GPU objects, rectangle + image pipeline sources, `graphics.c` |
| `Mint` | INTERFACE | Links Core + Graphics + Platform for consumers |
| `MintApp` | EXE | Client harness in `src/client/main.c` |

**Link note:** `MintCore` does not CMake-link `MintPlatform`; platform symbols resolve at the `MintApp` / `Mint` link step.

---

## Related docs (in repo)

| Path | Role | Trust level |
|------|------|-------------|
| [../AGENTS.md](../AGENTS.md) | Mandatory read/update workflow, routing table for code changes | **Authoritative** for agent process |
| `plan.txt` | Informal implemented/todo/roadmap lists | Good for intent; cross-check with [roadmap-and-status.md](./roadmap-and-status.md) |
| `refactor/README.md` | Index of June 2026 refactor reports | Point-in-time; verify against source |
| `refactor/summary.md` | High-level refactor snapshot | May be stale post–July 2026 fixes |
| `refactor/allocators.md` | Arena/freelist analysis | Bump/`arallocate_n` fixes landed; commit/MAP_FAILED may remain |
| `refactor/core-systems.md` | Core module analysis | Cross-check with [core-systems.md](./core-systems.md) |
| `refactor/platform.md` | Platform gap analysis | Aligns with [platform.md](./platform.md) |
| `refactor/build-and-integration.md` | Build/integration notes | Cross-check with [build-and-dev.md](./build-and-dev.md) |

**Do not duplicate** `refactor/` content here — knowledge docs are the living map; `refactor/` is historical analysis.

---

## Cross-doc index (quick lookup)

| Symbol / topic | Primary doc |
|----------------|-------------|
| `memory_context`, init order | [core-systems.md](./core-systems.md), [allocators.md](./allocators.md) |
| `mint_log`, `%c` vs future `%s` | [core-systems.md](./core-systems.md), [roadmap-and-status.md](./roadmap-and-status.md) |
| File Center / `fc_*_load` / `Asset_Storage` | [file-center.md](./file-center.md) |
| `arena_alloc` / freelist bugs | [allocators.md](./allocators.md), [roadmap-and-status.md](./roadmap-and-status.md) — **F-4**, **A-5**, **AL-2/3** Fixed |
| `vec2_sub`, `mat3_identity` | [math.md](./math.md) — fixed; covered by `test_math` |
| Unit tests / CTest | [build-and-dev.md](./build-and-dev.md), [conventions.md](./conventions.md) |
| Rectangle batching, shader paths | [graphics.md](./graphics.md), [conventions.md](./conventions.md) |
| Missing / empty `linux_*.c` / `windows_*.c`; PF-* bugs | [platform.md](./platform.md), [build-and-dev.md](./build-and-dev.md) |
| Naming / `#include"..."` style | [conventions.md](./conventions.md) |
