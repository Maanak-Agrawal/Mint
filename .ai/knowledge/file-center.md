# File Center / Asset Loading

**Last reviewed:** July 22, 2026 (hotswap bare-name reload fix + `config_reload`)  
**Status:** Partial core — load path + caches work; hot reload gated on `DEBUG` (`hotswap.c`: register + poll; on mtime change **reloads payload in place** then sets `dirty`; relative/bare paths resolve under search dirs for both stat and reopen; no FS watcher); public FS API missing (`plan.txt` File Manager).

Orientation for agents. Verify against `include/external/foundation/file_center/`, `src/foundation/file_center/`, `util/path`, and `tests/file_center/`.

---

## Header API comments

Public headers under `include/external/foundation/file_center/` carry Mint-style `/* … */` block comments (same pattern as `platform/file.h` / `allocators/arena.h`):

| Header | What the comments document |
|--------|----------------------------|
| `file_center.h` | Module purpose; `fc` lifetime; init/shutdown; load APIs; `Asset_Type`; hotswap API decls (`hotswap_register` / `hotswap_register_shader` / `hotswap_check`) |
| `file_center_priv.h` | `File_Center` layout + `g_file_center` — FC TUs only (`file_center.c`, `hotswap.c`) |
| `asset_storage.h` | Registry role; create/get/put/get_or_load/resolve/resolve_under/destroy; put replaces `all` on key update (no double-destroy); search dirs = bare-name join for **get** / **get_or_load**; **resolve** joins any relative (incl. `/`) for FS path + optional cache hit |
| `config.h` | Caller allocator + yyjson libc malloc; root-object + top-level getters / `config_get_keys` / `config_get_string_array`; `config_reload` in-place; `dirty` after hotswap reload |
| `log.h` | Channel macros → `MINT_LOG_FILE_CENTER`; `file_center_init` registers channel at **TRACE** (same as bootload); ASSERT aborts |
| `loaders/*.h` | Declarations only: `fc_make_*` / `fc_*_destroy` (+ `fc_*_reload` for config/image/mesh; `fc_shader_cache_key` / `Shader_Load_Ctx`) |

Comments describe **current** behavior only (stubs called out as stubs). Re-verify against `.c` if loaders or ownership change.

---

## Purpose

Central **path-keyed asset registry** for Mint:

- Open/cache files once under canonical keys
- Load typed assets (config JSON, images, shader pairs, OBJ meshes)
- Own payloads until `file_center_shutdown`
- Provide iteration lists for a future hot-reload walker

**Consumers:** `MintApp` (`file_center_init` before graphics), `MintGraphics` (`shader_load` in `graphics.c`), unit test `test_file_center`.

**Out of scope today:** asset root / pack FS, write-back config, nested JSON, real hot reload (stub warns), non-OBJ meshes, greyscale images, cooked Mint formats (`.mimg` / `.mmesh` — future import step).

**Layer fit:** Lives in **MintCore** (sources + yyjson/stb/fast_obj TUs). Public header pulls in **graphics** types (`Image` / `Shader` / `Mesh`) — compile-time Core→Graphics-header dependency (no CMake link to `MintGraphics`).

---

## Key paths

| Role | Path |
|------|------|
| Public API | `include/external/foundation/file_center/file_center.h` |
| Asset registry | `asset_storage.h` / `asset_storage.c` |
| Config primitive | `config.h` / `config.c` (yyjson) |
| Logging | `file_center/log.h` → `MINT_LOG_FILE_CENTER` |
| Orchestration | `src/foundation/file_center/file_center.c` (init/shutdown, path guards, thin `*_load` wrappers) |
| Hot reload | `src/foundation/file_center/hotswap.c` + decls in `file_center.h` / `file_center_priv.h` |
| Per-type make/destroy | `loaders/{file,config,image,shader,mesh}.{h,c}` |
| Parser TUs only | `parsers/image.c` (`STB_IMAGE_IMPLEMENTATION`), `parsers/fast_obj.c` (`FAST_OBJ_IMPLEMENTATION`) |
| FC boot config | `data/configs/file_center.json` (`config_paths` / `shader_paths` / `mesh_paths` as **JSON string arrays**) |
| Shader GLSL assets | `src/graphics/pipelines/<name>/` (e.g. `rectangle/rectangle.vert`) — not next to pipeline `.c` |
| Canonical keys | `util/path.h` — `path_intern_key` / `path_normalize` |
| Asset structs | `include/external/graphics/{image,shader,mesh}.h` |
| Tests | `tests/file_center/test_file_center.c` + `tests/fixtures/` |

CMake: orchestration + all loaders + parsers compile into **MintCore** (`CMakeLists.txt` FC block).

---

## System shape

```
file_center_init(config_path)
  └─ resources storage (no search dirs)
  └─ boot-load config via fc_file_load + config_load
  └─ intern search-dir strings (outlive boot Config) → configs/images/meshes
  └─ shaders storage with shader_paths (loader resolves; pair key ≠ FS path)
  └─ destroy boot Config; fc_config_load(config_path) to register in cache

fc_*_load / image_load / shader_load / mesh_load   (file_center.c)
  └─ fc_path_key / fc_shader_cache_key
  └─ asset_storage_get_or_load → loaders/fc_make_*
        └─ bare name + search dirs → path_join(root, key) then load
        └─ else load(key) as-is
        └─ decode / parse into typed payload (FC-owned)

file_center_shutdown
  └─ destroy meshes → shaders → images → configs → files
        (destroy_fn from loaders/fc_*_destroy; also destroys search-dir Arrays)
```

Global: `static File_Center file_center` + `extern File_Center* fc` (NULL when shut down).

**Loader split:** `file_center.c` owns registry lifecycle and public load entry points. `hotswap.c` owns register/check + in-place reload. Each `loaders/*.c` owns that type’s `fc_make_*` / `fc_*_destroy` / `fc_*_reload` (and shader pair cache key). Today’s make_* still ingest author formats (PNG/OBJ/GLSL); a future cook step (`.mimg` / `.mmesh`) should shrink runtime loaders to Mint-blob readers.

---

## Public API summary

| API | Cache key | Ownership |
|-----|-----------|-----------|
| `file_center_init` / `shutdown` | — | Creates/destroys five storages; shutdown idempotent if `fc == NULL` |
| `fc_file_load(path, mode)` | `path_intern_key(path)` | FC owns `Mint_File_Handle*` |
| `fc_config_load(path)` | path key; **bare filename** → join each `config_paths` root | FC owns `Config*` (yyjson doc + struct). **Do not** `config_destroy` — shutdown does that (**double-free → UAF**). |
| `image_load(path)` | same; bare name → `image_paths` if configured | FC owns `Image*` + stb pixels |
| `shader_load(vert, frag)` | intern(`norm(vert) + "|" + norm(frag)`) | FC owns `Shader*`; file handles stay in `resources`. Relative paths (incl. with `/`) resolve under `shader_paths` (first existing join); absolute / miss → CWD. Pair keys never joined as bare names in `get_or_load`. |
| `mesh_load(path)` | path key; bare name → `mesh_paths` | FC owns `Mesh*` + vertex/index freelist buffers |
| `hotswap_register(path, type)` | — | Without `DEBUG`: warning + return. With `DEBUG`: `asset_storage_resolve` under the type’s search dirs → `file_info(resolved)`; stores **caller** key in `File_Info.path`; type-load into cache. Shaders: use `hotswap_register_shader(vert, frag)`. |
| `hotswap_register_shader(vert, frag)` | — | DEBUG-only. Resolves vert/frag under `shader_paths`, registers `File_Info` (caller key preserved) under `ASSET_TYPE_SHADER`, then `shader_load`. |
| `hotswap_check()` | — | DEBUG-only poll (`hotswap.c`). On mtime advance: **reopens resolved FS path** (bare caller key stays the cache key) and reloads into the existing primitive (`config_reload` via fresh `file_open` / image·mesh payload swap — same pointer), then leaves `dirty == true`. Shaders: set `dirty` only (graphics recompiles). Does **not** clear `dirty` each frame (consumers clear after apply). Failed reload does not advance stored mtime (retries). No FS watcher. |
| `config_reload` / image·mesh reload helpers | — | In-place reparse/swap; pointer identity preserved; sets `dirty` on success. Config uses a fresh open of the resolved path (atomic editor saves). |
| `asset_storage_resolve` / `resolve_under` | — | Any relative key (incl. `/`) → first existing search-root join (or CWD fallback); `resolve` also returns a joined cache hit when present. Used by shader open + hotswap. |

Typed load wrappers share guards: `fc_ready` / `fc_path_ok` / `fc_path_key` (file-local in `file_center.c`).

**Search directories:** `file_center_init` reads JSON **string arrays** (`config_paths`, `image_paths`, `mesh_paths`, `shader_paths`) and **interns** each entry before destroying the boot Config (avoids dangling yyjson views). `asset_storage_get` and `asset_storage_get_or_load` join roots only for **bare names** (no `/`, `\\`, or `|`): get tries each join as an alternate cache key; get_or_load tries each join as a load path. Keys with separators or `|` use the key as-is. **`asset_storage_resolve` / `resolve_under`:** any relative path (incl. with `/`) — first existing join, else CWD; prefers a joined cache hit when present. **Shaders:** pair cache key is not a filesystem path — `fc_shader_open` uses `asset_storage_resolve_under` then `fc_file_load`. Graphics calls e.g. `shader_load("rectangle/rectangle.vert", …)` with root `src/graphics/pipelines/`. Bare vs full path remain distinct keys (**FC-5**) unless a bare get hits a full-path entry via search-root join.

---

## Ownership and memory flow

| Asset | Allocated from | Destroy |
|-------|----------------|---------|
| `Mint_File_Handle*` | `persistent_heap` | `file_close` + `freelist_free` (`loaders/file.c`) |
| `Config*` | caller `Generic_Allocator` (FC uses `persistent_heap_generic`) | `config_destroy` → `yyjson_doc_free` + `generic_free` (`loaders/config.c`) |
| `Image*` | heap; pixels via **stb** (`stbi_image_free`) | `fc_image_destroy` (`loaders/image.c`) |
| `Shader*` | heap; copies of file handles by value | `fc_shader_destroy` (does **not** close files) |
| `Mesh*` + buffers | heap | `fc_mesh_destroy` (`loaders/mesh.c`) |
| Path keys / search dirs | `string_intern` / `path_intern_key` (process-lifetime) | search-dir Arrays destroyed with storage; intern pool never freed by FC |

**Handle copies:** `Config` / `Image` / `Mesh` / `Shader` store `Mint_File_Handle` **by value**. The authoritative open lives in `resources`. Shutdown order (typed assets before files) avoids use-after-close in destroyers. Graphics may keep `Shader*` and read `shader->vertex` / `fragment` until `file_center_shutdown` — `main.c` correctly shuts graphics down first.

**Shared file entries:** Image/config/mesh/shader loads call `fc_file_load`, so one OS fd can back both `resources` and a typed asset’s copied handle fields.

---

## Dependencies

| Kind | Detail |
|------|--------|
| Compile | `#include"graphics/image.h"` etc. from `file_center.h`; MintCore include roots cover `include/external` |
| Link | MintCore only for FC; MintApp links `Mint` (Core+Graphics+Platform) so symbols resolve |
| Runtime | `memory_context` must be init; paths are **CWD-relative** unless absolute; logger optional (macros no-op without bootload) |
| Logging | `FILE_CENTER_*` → `MINT_LOG_FILE_CENTER`. Bootload + `file_center_init` set channel to **TRACE**. TRACE covers storage create/put/cache hit·miss, path keys, make_* success, config parse/load/destroy, asset destroyers. INFO for loaded assets + init/shutdown banners. |
| Init order (`main.c`) | logger bootload → time → memory → **`file_center_init`** → logger init → window → graphics (`shader_load`) |
| Shutdown | graphics → window → **`file_center_shutdown`** → memory → logger |

---

## Invariants

| Invariant | Documented? | Observed |
|-----------|-------------|----------|
| `fc != NULL` before any load | Yes (errors logged) | `fc_ready` |
| Cache key = normalized + interned path (case preserved) | Yes (`path.h`) | `path_intern_key` |
| One asset pointer per key in a storage | Yes | `get_or_load` + `put` (key update replaces `all` entry; FC-8) |
| Shutdown: meshes→shaders→images→configs→files | Comment/knowledge | `file_center_shutdown` |
| Config root must be JSON object | Yes | `config_parse_into` |
| Mesh: drop fast_obj dummy vertex; 0-based indices; xyz only | Yes (`file_center.h`) | `fc_make_mesh` |
| Search dirs: bare name only in `get` / `get_or_load` (no `/` `\\` `|`); `resolve` / `resolve_under` join any relative; shaders use `resolve_under` | Yes (this doc) | `fc_own_search_dirs` + `get` + `get_or_load` + `asset_storage_resolve*` + `fc_shader_open` |
| `dirty` means “payload changed; consumer should apply” | Yes | Load/register → `false`. `hotswap_check` reloads config/image/mesh in place then leaves `dirty == true`. Consumers clear (e.g. `mint_logger_hotswap`, shader relink). Shaders: dirty only (no CPU payload beyond open handles). |

---

## Config limitations (silent / easy-to-miss)

| Behavior | Effect |
|----------|--------|
| Top-level keys only | Nested objects invisible to getters; top-level string arrays via `config_get_string_array` |
| Missing / wrong type | `false` / `0` / empty `String_View` — **indistinguishable** from real `false`/`0` |
| No write API | Persistence unused; `dirty` is hot-reload signal only |
| yyjson with `alc == NULL` | Doc tree allocated via **libc malloc**, not Mint freelist |

---

## Known bugs and architectural risks

Prioritized for system integrity. IDs for `roadmap-and-status.md`.

### FC-1 — Mode mismatch on cache hit — **Fixed**

Rejects mismatched `File_Mode` on cache hit; mode stored on `Mint_File_Handle`.

### FC-2 — Config open `O_CREAT` — **Fixed**

Config load uses `FILE_READ` (no create-on-miss).

### FC-3 — `hotswap_*` — **In progress** (bare-name reopen Fixed July 22)

Signatures in `file_center.h` / `hotswap.h`: `hotswap_register(String_View* path, Asset_Type type)`, `hotswap_register_shader(vert, frag)`, `hotswap_check()`. Implementation: `hotswap.c` + `file_center_priv.h`. Without `DEBUG`: warning + return. With `DEBUG`: per-type `swappable_files_info[type]`; resolve via `asset_storage_resolve`; on mtime advance reopen **resolved** FS path and **reload in place** into the asset keyed by the **caller** path (`config_reload` / image·mesh swap), then `dirty = true`. Shaders: dirty flag only. Shutdown destroys swappable arrays under `DEBUG`. Still no filesystem watcher.

**Bug Fixed (July 22):** `hotswap_check_generic` passed the bare caller key (e.g. `log.json`) into `fc_make_*`, which opens CWD-relative and skips search dirs → `fc_file_load: failed to open 'log.json'`. Also cleared `dirty` every frame and advanced mtime on failed reload; reload helpers destroyed the cached shell (UAF). Reload now opens the resolved join, mutates `resolved.asset` / caller-key entry, and only advances mtime on success.

### FC-4 — Shader pair cache key `|` collision (Medium)

Key = `norm(vert) + "|" + norm(frag)`. Paths containing `|` can alias distinct pairs (`a|b`+`c` vs `a`+`b|c`).

Evidence: `loaders/shader.c` → `fc_shader_cache_key`.

### FC-5 — Lexical keys ≠ filesystem identity (Medium)

- Case preserved → on case-insensitive APFS/HFS+, `Foo.png` / `foo.png` double-load.
- No realpath / asset root → `./a` vs absolute path to same inode are different keys (normalize helps `.`/`..` only).
- Bare name vs full path: **get** walks search-root joins, so a bare lookup can hit an existing full-path cache entry when `join(root, bare)` matches that key. **put** / first **get_or_load** still keys by the caller string — loading bare then full (or the reverse when get does not join-hit) can still create two entries.
- CWD-relative fallback still used when search misses; graphics prefers `shader_paths`-relative names (also R-2).

### FC-6 — Seek before shader read — **Fixed**

`graphics_program_compile` seeks to `FILE_SEEK_BEGIN` before each read (also G-18).

### FC-7 — yyjson bypasses Mint allocators (Medium vs design goal)

`yyjson_read_opts(..., alc=NULL)` uses malloc. Config destroy uses `yyjson_doc_free` (correct for that), but breaks “malloc-independent” allocator story for config payloads.

### FC-8 — `asset_storage_put` duplicate `all` — **Fixed**

Key update no longer appends a second `all` entry / double-destroy.

### FC-9 — Mesh loader double-opens + strips attributes (Low–Medium)

`fc_file_load` then `fast_obj_read(key->chars)` (libc fopen again). Output is positions + fan triangulation only (no UV/normals/materials). `path_guess_kind` advertises gltf/fbx/etc. but FC only implements OBJ.

### FC-10 — Image channel / format gaps (Low)

Only 3→`IMAGE_FORMAT_RGB` and 4→`IMAGE_FORMAT_RGBA8`. 1/2-channel images error out. No `stbi_set_flip_vertically_on_load` policy documented.

### FC-11 — Layer boundary: Core includes Graphics asset types (Low architectural)

`file_center.h` includes `graphics/*.h`. Keeps loaders convenient but inverts “foundation below graphics.” Header comment already suggests a module above FC.

### FC-12 — Double `file_center_init` without shutdown (Low)

Re-init overwrites storage structs without destroying previous maps → leak / orphaned heap assets.

### Related (graphics, Mesh type — not FC logic bugs)

- ~~`rectangle_mesh` `sizeof(rectangle_mesh.vertices)` pointer-size upload~~ — **Fixed** July 22, 2026: `rectangle_pipeline_create` uses `vertex_count * 2 * sizeof(f32)` / `index_count * sizeof(u32)`.

---

## Tests

`test_file_center` covers:

- `config_parse` getters + `config_get_keys` + `config_get_string_array` (incl. empty array, non-string skip, missing/wrong-type → NULL)
- `fc_file_load` cache hit + **mode mismatch → NULL** (FC-1)
- Full-path `fc_config_load` / `image_load` / `shader_load` / `mesh_load` cache hits
- Bare-name `fc_config_load("file_center.json")` via `config_paths` + cache hit; bare get can resolve to full-path boot entry via search join
- Relative-to-`shader_paths` `shader_load("rectangle/rectangle.vert", …)` + cache hit
- `asset_storage_resolve` / `resolve_under` for relative shader + bare config under search roots
- `hotswap_register(path, type)` — NULL/empty path + invalid `Asset_Type`
- DEBUG `hotswap_register_shader` with relative paths + `hotswap_check` leaves `dirty` false when unchanged
- DEBUG bare-name `hotswap_register("log.json")` + `hotswap_check` (search-dir resolve; no CWD open)
- `config_reload` in-place (pointer preserved, `dirty` set, new getters)
- Shutdown

Still light on: `|` collision (FC-4), case folding, end-to-end mtime touch → dirty for image/mesh, yyjson allocator, bare-name image/mesh roots.

---

## Suggested directions (remaining)

1. ~~FC-1 / FC-2 / FC-6 / FC-8~~ — **Fixed** July 18, 2026. **FC-3** evolving: `hotswap.c` + in-place config/image/mesh reload on mtime; bare-name reopen Fixed July 22; watcher remains.
2. Real hot reload: FS watcher (replace poll); shader fd reopen on atomic save.
3. Shader pair key: length-prefixed or separator impossible in paths / use two-key map (**FC-4**).
4. Optional `realpath` or mandatory asset-root resolve before intern (**FC-5**). ~~Wire `shader_paths`~~ — **Done** (`asset_storage_resolve_under` + loader; hotswap uses same resolve).
5. Pass `yyjson_alc` wired to `Generic_Allocator` (**FC-7**).
6. Move `Image`/`Shader`/`Mesh` structs out of graphics headers, or keep loaders and later cook to `.m*` formats (**FC-11** / import pipeline).

---

## Related docs

| Doc | Role |
|-----|------|
| [core-systems.md](./core-systems.md) | Path helpers; short FC pointer; logger channel; init order |
| [graphics.md](./graphics.md) | `shader_load` consumer; dirty recompile |
| [roadmap-and-status.md](./roadmap-and-status.md) | Checklist + FC-* bugs |
| [platform.md](./platform.md) | `file_open` mode flags |
| `plan.txt` | File Manager + Hot Reloading todos |
