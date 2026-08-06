# Graphics

OpenGL **3.3 core** rendering via **GLAD 0.1.36**, packaged as the **MintGraphics** static library. The live client path is: GLFW window → GL context → `mint_graphics_init` → per-frame `mint_render` (rectangle pipeline only).

**Last reviewed:** July 22, 2026 (G-25 hot-reload detach Fixed; G-24 mesh upload Fixed).

---

## Public header documentation

All public graphics headers under `include/external/graphics/` carry Mint-style `/* … */` block comments on types, macros, and functions (lifecycle, bind semantics, pipeline add/render contracts). Verified against `src/graphics/` implementations:

| Area | Notes in headers |
|------|------------------|
| `graphics.h` | Init requires GL context; draw queues until `mint_render`; shutdown does not free FC shaders |
| `log.h` | Channel macros + `GRAPHICS_ASSERT` abort contract |
| `shader.h` / `image.h` / `mesh.h` | CPU asset layouts; FC ownership for Shader/Image; `rectangle_mesh` unit quad |
| `gpu/*` | Thin GL wrappers; FBO/texture unused by live path; `texture_bind` expects `GL_TEXTURE0+n` |
| `pipeline/rectangle/*` | Create/add/render; batches reset after draw; `rectangle_uniform_set` no-op |
| `pipeline/internal/batch.h` | Serializer / uniform / VAO_Link hooks; VBO orphan-on-grow |
| `pipeline/image/*` | Explicit empty stubs (IMG-1) — not wired into init/render |

---

## Build and layout

| Item | Detail |
|------|--------|
| CMake target | `MintGraphics` — `glad.c`, all `src/graphics/**.c` |
| Link | `MintConfig` (PUBLIC); `${OPENGL}` PRIVATE on Apple |
| Includes | PUBLIC `include/external/foundation` + `include/external`; PRIVATE `include/internal` |
| GL loader | `include/internal/glad/glad.c`, `glad.h` — profile **core 3.3** |
| stb | `include/internal/stb_image.h`; `STB_IMAGE_IMPLEMENTATION` in `src/foundation/file_center/parsers/image.c` (MintCore) |
| Shaders on disk | `src/graphics/pipeline/rectangle/*.vert|frag` (loaded at runtime via File Center; not installed) |

MintGraphics does **not** link MintCore in CMake; symbols resolve when the app links `Mint` (INTERFACE: Core + Graphics + Platform).

### Source tree

```
include/external/graphics/
├── graphics.h                          # public entry API
├── mesh.h                              # unit quad mesh (static inline)
├── image.h, shader.h                   # CPU resource types (also used by File Center)
├── gpu/                                # VAO, VBO, EBO, FBO, texture, graphics_program
└── pipeline/
    ├── internal/batch.h                # generic instanced batch
    ├── rectangle/                      # live pipeline
    └── image/                          # WIP stubs (all empty files)

src/graphics/
├── graphics.c                          # init/shutdown/render facade
├── gpu/                                # GL wrapper implementations
└── pipeline/
    ├── internal/batch.c
    ├── rectangle/                      # pipeline.c, instance.c, uniform.c, shaders
    └── image/                          # empty .c + empty .vert/.frag
```

---

## Public entry API (`include/external/graphics/graphics.h`)

Header comments document contracts in place; summary:

| Function | Behavior |
|----------|----------|
| `mint_graphics_init()` | GLAD load, orthographic projection, `shader_load` rectangle pair, create rectangle pipeline |
| `mint_graphics_shutdown()` | Destroy rectangle pipeline; zero module state; does not free FC-owned shaders |
| `mint_draw_rectangle_u(instance, uniform)` | Queue one rectangle into the batching pipeline |
| `mint_draw_rectangle(r)` | Macro → `mint_draw_rectangle_u(r, (Rectangle_Uniform){0})` |
| `mint_render()` | Clear color buffer, rebuild projection on resize, render rectangle batches, swap buffers |

No draw calls happen until the client invokes `mint_draw_rectangle*` before `mint_render()`. `main.c` queues a centered spinning gray rectangle each frame before `mint_render()` (**R-4** exercised).

---

## Module state (`src/graphics/graphics.c`)

Static `Graphics` struct:

| Field | Purpose |
|-------|---------|
| `valid` | Set `true` after `gladLoadGL()`; cleared on window-size or shader-load failure; draw/render/shutdown no-op if false |
| `win_width`, `win_height` | Captured once at init via `mint_window_get_size` (live framebuffer) |
| `cam_pos`, `cam_zoom` | Camera (defaults `{0,0}` / `1.0`); copied onto pipeline each frame |
| `projection_mat` | Orthographic screen-space matrix — **not** updated on resize |
| `rectangle_pipeline` | Active draw pipeline (`cam_*` fields also on pipeline) |

Memory: pipeline batches and uniform keys use `memory_context.persistent_heap` (freelist). Shader compile scratch uses `memory_context.scratch_arena`. Shader asset owned by File Center (`shader_load`).

---

## Init flow (`mint_graphics_init`)

1. Zero `graphics`.
2. **`gladLoadGL()`** — requires active GL context from `mint_window_init`. On failure: log + early return (`valid` stays false).
3. Set `valid = true`, default camera.
4. **`mint_window_get_size`** — reject 0×0.
5. Build projection via `mat3_from_values` (scale `2/width`, `2/height`; translate `-1`, `-1`).
6. **`shader_load("rectangle/rectangle.vert", "rectangle/rectangle.frag")`** via File Center (`shader_paths` → `src/graphics/pipelines/`).
7. **`rectangle_pipeline_create`**; sync `cam_*`.
8. Register graphics log channel.

**Gap:** compile failure inside `graphics_program_compile` only logs — `valid` stays true and the broken program is used (G-19).

---

## Shutdown flow (`mint_graphics_shutdown`)

1. No-op if `!graphics.valid`.
2. `rectangle_pipeline_destroy` — destroys batches (VAO/VBO + freelist uniform keys), hashmap, mesh VBO/EBO, `glDeleteProgram`. Does **not** freelist_free the pipeline struct (it is embedded in static `graphics`). Does **not** free the FC-owned `Shader*`.
3. Zero entire `graphics` struct.

**Teardown order (intended):** graphics → window → file_center → memory → logger. Harness follows this after the window loop (G-16 Fixed).

---

## Frame flow

### Client loop (`src/client/main.c`)

```
mint_logger_bootload → mint_time_init → mint_memory_context_init
→ file_center_init → mint_logger_init
→ mint_window_init(800, 800, "Mint") → mint_window_set_vsync(true)
→ mint_graphics_init
loop until mint_window_should_close:
    mint_window_poll_events()
    mint_render()
→ mint_graphics_shutdown → …
```

### Per-frame render (`mint_render`)

1. No-op if `!graphics.valid`.
2. `glClearColor` + `glClear(GL_COLOR_BUFFER_BIT)` — no depth clear / depth test.
3. Sync pipeline `cam_*` from graphics; `rectangle_pipeline_render`.
4. `mint_window_swap_buffers()`.

### Window / GL context (`src/foundation/core/window.c`)

- GLFW hints: OpenGL **3.3 core**.
- `mint_window_get_size` uses `glfwGetFramebufferSize` + framebuffer callback cache.
- Callback does **not** call `glViewport` or notify graphics (G-17).
- Vsync via `glfwSwapInterval`.

---

## Rectangle pipeline

**Header:** `include/external/graphics/pipeline/rectangle/pipeline.h`

### `Rectangle_Pipeline` fields

| Field | Role |
|-------|------|
| `program` | Compiled rectangle shader program (holds `Shader*` from FC) |
| `mesh_vbo`, `mesh_ebo` | Shared unit quad (−0.5…0.5) for all batches |
| `projection` | Copied at create; uploaded each frame as `"projection"` |
| `cam_zoom`, `cam_pos` | Uploaded each frame |
| `batches` | `Hashmap` keyed by `Rectangle_Uniform` (Owned: key+value copied into arena_list) |
| `batch_list` | `Array*` of `Batch*` — stable iteration order for render |
| `heap` | Freelist for batch uniforms and hashmap/array backing |

### Instance (`instance.h` / `instance.c`)

```c
typedef struct {
    i32 depth;       // written to gl_Position.z
    Vec2 pos;
    Vec2 size;
    f32 color[3];
    f32 rotation;    // radians
} Rectangle;
```

- `rectangle_serialize` — stride **36 bytes**: `i32 + Vec2 + Vec2 + f32[3] + f32`.

### Uniform / batch key (`uniform.h` / `uniform.c`)

```c
typedef struct { u8 random; } Rectangle_Uniform;
```

- Default uniform is all-zero → single batch for typical `mint_draw_rectangle` usage.
- `rectangle_uniform_set` — **no-op** (no per-batch GL uniforms today).

### Mesh (`mesh.h`)

Static unit quad: 4 vertices, 6 indices (two triangles). Linked as VAO attrib **0**, divisor **0**.

### VAO layout (`rectangle_batch_link`)

| Location | Instance attribute | Divisor | Link API used |
|----------|-------------------|---------|---------------|
| 0 | mesh `vec2` vertex | 0 | `glVertexAttribPointer` |
| 1 | `int` depth | 1 | **`glVertexAttribPointer` (wrong for `in int` — G-15)** |
| 2 | `vec2` pos | 1 | `glVertexAttribPointer` |
| 3 | `vec2` size | 1 | `glVertexAttribPointer` |
| 4 | `vec3` color | 1 | `glVertexAttribPointer` |
| 5 | `float` rotation | 1 | `glVertexAttribPointer` |

Each batch gets its own VAO/VBO pair; mesh VBO/EBO are shared from the pipeline. **EBO is never recorded into batch VAOs** (G-14).

### Create / add / render

1. Create: program + mesh buffers + hashmap + `batch_list`; `graphics_program_compile`.
2. Add: lookup/create batch by uniform; `batch_add` serializes instance.
3. Render: bind program; set projection/cam uniforms; **`ebo_bind` once**; per non-empty batch: `batch_upload` (binds batch VAO) → `glDrawElementsInstanced` → `batch_reset`.

Batches do **not** retain instances across frames (`batch_reset` after draw).

---

## Generic batching (`pipeline/internal/batch.c`)

| API | Behavior |
|-----|----------|
| `batch_create` | Byte array, VAO, VBO (`size=1`, `GL_DYNAMIC_READ`, **no initial `glBufferData`** — G-20), run linker |
| `batch_add` | Serializer appends; increment count |
| `batch_upload` | Orphan if needed; `glBufferSubData`; call uniform setter |
| `batch_reset` | Clear array + instance count after draw |
| `batch_destroy` | Destroy VAO, VBO, byte array |

---

## Shaders (rectangle)

**Paths (runtime, CWD-relative via File Center):**

| File | Role |
|------|------|
| `src/graphics/pipeline/rectangle/rectangle.vert` | Instanced transform + projection + camera |
| `src/graphics/pipeline/rectangle/rectangle.frag` | Pass-through `v_color` → `FragColor` |

| Uniform | Set from C? |
|---------|-------------|
| `mat3 projection` | Yes — every frame |
| `float cam_zoom` | Yes — default `1.0` |
| `vec2 cam_pos` | Yes — default `{0,0}` |

Vertex: rotate/scale/translate unit quad, apply camera, multiply by projection, `gl_Position.z = float(instance_depth)`. Fragment: opaque RGB.

---

## GPU module APIs

### `graphics_program`

| API | Notes |
|-----|-------|
| `graphics_program_create(arena, shader)` | `glCreateProgram`; uniform hashmap |
| `graphics_program_compile` | Detach/delete any prior attached shaders (hot-reload safe), then read vert/frag via seek + `file_size`/`file_read` into scratch (NUL-padded); compile/link/validate (**G-12/G-18/G-25** Fixed) |
| `graphics_program_find_uniform` | Cached lookup — **cache broken (G-13)** |
| `graphics_program_destroy` | Clears map, `glDeleteProgram` |

Uniform map created as `hmap_create(char, GLuint, Hashmap_Owned, hashcstr, equalscstr)` → `key_size = sizeof(char) = 1`.

### `vao` / `vbo` / `ebo`

Standard wrappers. `vao_link_attrib` always uses `glVertexAttribPointer` (no integer path). EBO bind is context/`VAO`-state dependent (core profile).

### `fbo` — unused by live path

| API | Notes |
|-----|-------|
| `fbo_create` | Gen framebuffer only — incomplete until attach |
| `fbo_attach` | `GL_COLOR_ATTACHMENT0` + `glDrawBuffers`; **no `glCheckFramebufferStatus`** |

### `texture` — unused by live path

| API | Notes |
|-----|-------|
| `texture_create_img(Image*, …)` | Uploads RGB/RGBA from FC `Image`; binds `GL_TEXTURE31`; no null checks; no mipmap gen |
| `texture_create_with_dim` | `GL_RGBA8` internal + `GL_RGBA` format (correct) |
| `texture_bind(texture, slot)` | Passes `slot` to `glActiveTexture` — caller must pass `GL_TEXTURE0+n` |

---

## Image pipeline — WIP status

CMake compiles placeholder translation units; **no working implementation**. All of the following are **0-byte empty files**:

| Path | Status |
|------|--------|
| `include/external/graphics/pipeline/image/{pipeline,instance,uniform}.h` | Empty |
| `src/graphics/pipeline/image/{pipeline,instance,uniform}.c` | Empty |
| `src/graphics/pipeline/image/image.vert` | Empty |
| `src/graphics/pipeline/image/image.frag` | Empty |

Not referenced from `graphics.c`. GPU helpers (`texture`, `fbo`) exist but are not wired. Treat as **scaffold only**.

---

## Debug logging

`GRAPHICS_TRACE/DEBUG/INFO/WARNING/ERROR` in `include/external/graphics/log.h` → default `mint.log`. Filtered by GRAPHICS channel (bootload default `INFO`). With default `MintConfig`, `DEBUG` is on so verbose graphics macros compile in.

---

## Known issues (architecture analysis July 18, 2026)

Prior July 18 sweep fixed: window size out-param, double `file_close`, `glDeleteProgram`, `vao_destroy`, FBO attachment index, pipeline freelist_free UB, camera uniforms, batch max counter, texture arg order. Same-day architecture P0 fix sweep closed G-12+ items below (all 7 CTest suites passed).

### Fixed (architecture P0)

| ID | Status | One-line note |
|----|--------|---------------|
| **G-12** | **Fixed** | Passes length to `glShaderSource` (no NUL reliance) |
| **G-13** / **DS-5** | **Fixed** | Uniform map is `char*` `Hashmap_Referenced` |
| **G-14** | **Fixed** | EBO bound per batch VAO |
| **G-15** | **Fixed** | `vao_link_attrib_i` → `glVertexAttribIPointer` for depth |
| **G-16** / **APP-1** | **Fixed** | Harness `abort()` removed; clean loop + shutdown |
| **G-17** / **GFX-MATH-5/6** | **Fixed** | Resize rebuilds projection + `glViewport` via `mat3_ortho` |
| **G-18** / **FC-6** | **Fixed** | `file_seek(..., BEGIN)` before shader read |
| **G-19** | **Fixed** | `valid` only after success; compile returns `b8` |
| **GFX-MATH-7** | **Fixed** | CCW `mat2` column order in `rectangle.vert` |

### Open / remaining

| ID | Severity | Location | Description |
|----|----------|----------|-------------|
| **G-20** | **Low** | `batch.c` | Instance VBO: `GL_DYNAMIC_READ` (should be `DRAW`); initial size 1 with no `glBufferData` until first orphan. |
| **G-21** | **Low** | render path | Depth test disabled; raw int depth as clip `.z`. Paint order = batch submission order only. |
| **R-2** | **Low** | `graphics.c` paths | Hardcoded `src/graphics/pipeline/...` — must run from repo root. |
| **R-4** | — | **Fixed** | `main.c` | Centered spinning gray rectangle via `mint_draw_rectangle` each frame. |
| **G-24** | — | **Fixed** | `rectangle/pipeline.c` | Mesh VBO/EBO used `sizeof(pointer)` after Mesh refactor; now `vertex_count`/`index_count` byte sizes. |
| **G-25** | — | **Fixed** | `graphics_program_compile` | Hot-reload re-attached shaders without detach → link `duplicate definition of main`; now queries `GL_ATTACHED_SHADERS`, detaches/deletes before recompile. |

### Placeholder / API footguns (not on live path)

| ID | Severity | Detail |
|----|----------|--------|
| **G-22** | Low | FBO create without attachment is incomplete; `fbo_attach` skips completeness check. |
| **G-23** | Low | `texture_create_img` — no null/`bytes` checks; leaves unit 31 bound; mipmap filters without `glGenerateMipmap` incomplete. |
| **IMG-1** | Info | Entire image pipeline + shaders are empty stubs still listed in CMake. |

---

## Dependencies

| Module | Used for |
|--------|----------|
| MintCore | `file`, `window`, `logger`, `memory_context`, `math`, hashmap, array |
| File Center | `shader_load` (and future image/mesh) |
| OpenGL | Linked on Apple (also via Platform for Cocoa) |
| GLFW | Context creation via MintCore window |
| Freelist (`persistent_heap`) | Pipeline batches, uniform keys, arrays, program uniform map |
| Arena (`scratch_arena`) | Shader source buffers during compile |

---

## Related docs

- [architecture.md](./architecture.md) — CMake targets, layer diagram
- [roadmap-and-status.md](./roadmap-and-status.md) — feature checklist, cross-cutting bugs
- [core-systems.md](./core-systems.md) — window, file I/O, memory context
- [data-structures.md](./data-structures.md) — hashmap Owned key_size pitfalls (G-13)
