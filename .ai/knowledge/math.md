# Math

Header-only 2D linear algebra in `include/external/foundation/math/`. No `.c` files and no dedicated CMake target — types are pulled in via `MintCore`'s PUBLIC include path (`include/external/foundation`).

**Last reviewed:** July 18, 2026 (header API comments on `vec2.h` / `mat3.h`)

## Scope and design

| Property | Detail |
|----------|--------|
| Dimensions | 2D only (`Vec2`, `Mat3` for 2D affine / projection) |
| Implementation | `static inline` functions in headers |
| Dependencies | `core/types.h` (`f32`); `vec2.h` includes `<math.h>` for `sqrtf` |
| `mat3.h` include | Pulls in `vec2.h` (unused by Mat3 APIs — MATH-6); type + APIs documented in-header |
| Build | Nothing to add to CMake — consumers `#include"math/vec2.h"` or `mat3.h` |
| Tests | `tests/math/test_math.c` → CTest target `test_math` (`tests/CMakeLists.txt`) |
| Header docs | Public types and every `static inline` API have Mint-style block / one-line comments (July 18, 2026) |

There is no `Vec3`, `Mat4`, quaternion, or camera module yet. Color on `Rectangle` is a raw `f32 color[3]` with an inline TODO for `Vec3`.

**Layer role:** Foundation utility used by MintGraphics (and potentially clients). Fits under Core-facing headers; no Platform dependency. Allocators/ownership do not apply — value types only.

---

## Vec2 (`include/external/foundation/math/vec2.h`)

### Type

```c
typedef struct { f32 x; f32 y; } Vec2;
```

Plain POD; safe to `memcpy`, serialize, and pass to OpenGL as two consecutive `f32` values. Documented in-header as a pass-by-value POD.

### Function reference

| Function | Signature | Returns | Behavior |
|----------|-----------|---------|----------|
| `vec2` | `(f32 x, f32 y)` | `Vec2` | Literal constructor |
| `vec2_add` | `(Vec2 a, Vec2 b)` | `Vec2` | Component-wise sum |
| `vec2_sub` | `(Vec2 a, Vec2 b)` | `Vec2` | Component-wise difference (`a.x - b.x`, `a.y - b.y`) — **fixed** |
| `vec2_mul` | `(Vec2 a, Vec2 b)` | `Vec2` | Component-wise product (Hadamard), **not** dot product |
| `vec2_scale` | `(Vec2 a, f32 s)` | `Vec2` | Scalar multiply both components |
| `vec2_dot` | `(Vec2 a, Vec2 b)` | `f32` | `a.x*b.x + a.y*b.y` |
| `vec2_lensq` | `(Vec2 a)` | `f32` | Squared length via `vec2_dot(a, a)` |
| `vec2_len` | `(Vec2 a)` | `f32` | Euclidean length; uses `sqrtf` from `<math.h>` |
| `vec2_norm` | `(Vec2 v)` | `Vec2` | Unit vector; returns `(0, 0)` if length is **exactly** `0` (no epsilon) |

**Not implemented:** `vec2_neg`, `vec2_div`, `vec2_lerp`, `vec2_cross` (scalar z), `vec2_rotate`, `vec2_dist`, comparisons, or operators.

### Edge cases (observed)

| Case | Behavior |
|------|----------|
| `vec2_norm(0,0)` | Returns `(0,0)` — tested |
| Subnormal / near-zero length | No epsilon; can produce very large components |
| NaN / Inf inputs | Propagate; `len == 0` check does not catch NaN |

### Usage in repo

| Call site | Uses `Vec2` for |
|-----------|-----------------|
| `Rectangle` (`instance.h`) | `pos`, `size` instance attributes |
| `rectangle_create` / `rectangle_serialize` | Construction and GPU instance buffer layout |
| `pipeline.c` | Instance stride / VAO attribute offsets; `cam_pos` on pipeline |
| `graphics.c` | `Graphics.cam_pos` — default `{0,0}`; copied to pipeline each `mint_render` |
| `graphics_program_set_uniform2f` | Uploads `cam_pos` from `rectangle_pipeline_render` |

`mesh.h` unit quad uses raw `f32` pairs (does **not** include `vec2.h`).

---

## Mat3 (`include/external/foundation/math/mat3.h`)

### Type

```c
typedef struct { f32 data[9]; } Mat3;
```

Nine `f32` values in a flat array. **In-header contract:** OpenGL **column-major** — `data[0..2]` / `[3..5]` / `[6..8]` are columns 0 / 1 / 2. Upload with `glUniformMatrix3fv(..., GL_FALSE, data)`. Intended for 2D affine / projection (GLSL column-vector multiply).

### Function reference

| Function | Signature | Returns | Behavior |
|----------|-----------|---------|----------|
| `mat3_from_values` | `(f32 a…i)` | `Mat3` | Packs nine scalars into `data[0..8]` in call order = columns `(a,b,c)`, `(d,e,f)`, `(g,h,i)` |
| `mat3_identity` | `()` | `Mat3` | Diagonal identity (`1` on `data[0,4,8]`) — layout-agnostic |
| `mat3_ortho` | `(f32 width, f32 height)` | `Mat3` | Maps world `[0,w]×[0,h]` → NDC `[-1,1]²`; column-major for `GL_FALSE`; **no** zero-size guard |

**Not implemented:** `mat3_mul`, `mat3_transpose`, `mat3_inverse`, `mat3_translate`, `mat3_rotate`, `mat3_scale`, determinant.

### Layout contract (critical)

`mat3_from_values(a,b,c, d,e,f, g,h,i)` stores `{a,b,c,d,e,f,g,h,i}` as **column-major** (documented on the type and on `mat3_from_values`).

| Consumer | Interpretation |
|----------|----------------|
| Header / OpenGL upload | `glUniformMatrix3fv(..., GL_FALSE, data)` — memory is column-major |
| GLSL `mat3 * vec3` | Column-vector multiply |
| Paper “row picture” `|a b c; d e f; g h i|` | **Wrong** for this API — that would be the transpose of the stored matrix |

**Consequence:** Do not fill `mat3_from_values` from a row-major paper matrix unless you also upload with `GL_TRUE` (not the Mint convention).

---

## Projection and coordinate conventions

### Where projection is built

`mint_graphics_init` / resize path in `src/graphics/graphics.c` use `mat3_ortho(width, height)` (same column-major packing formerly written inline via `mat3_from_values`).

With `GL_FALSE`, GLSL sees the orthographic matrix for world `[0,w]×[0,h]` → NDC `[-1,1]²`:

```
| 2/w   0   -1 |     x' = 2x/w - 1
|  0   2/h  -1 |     y' = 2y/h - 1
|  0    0    1 |
```

Identity is layout-agnostic. Any future `mat3_mul` / CPU-side camera composition **must** stay column-major and match `GL_FALSE`.

Window size: `mint_window_get_size` is called correctly for both width and height; zero size aborts graphics init (`valid = false`). `mat3_ortho` itself does not guard zeros.

### Vertex shader transform (`rectangle.vert`)

1. **Local:** `local = rot_mat * (vertex * size)`
2. **World:** `world = local + pos` (`pos` = rectangle center)
3. **Camera:** `camera = (world - cam_pos) * cam_zoom`
4. **Clip:** `clip = projection * vec3(camera, 1.0)`
5. **Output:** `gl_Position = vec4(clip.xy, float(instance_depth), 1.0)`

### Camera uniforms — wired

| Uniform | Set from C? | Evidence |
|---------|-------------|----------|
| `projection` | Yes | `rectangle_pipeline_render` → `graphics_program_set_uniform_mat3` |
| `cam_pos` | Yes | Defaults `{0,0}`; copied `graphics` → pipeline each frame; `set_uniform2f` |
| `cam_zoom` | Yes | Defaults `1.0`; same path via `set_uniformf` |

No public camera API yet — only internal `Graphics` fields. Comment in `graphics.c` notes future camera abstraction.

### Rotation sign (shader, not math header)

GLSL `mat2` constructors are **column-major**. Current code:

```glsl
mat2 rot_mat = mat2(
    rotation_cos, -rotation_sin,
    rotation_sin,  rotation_cos
);
```

Author-intent (row picture) is standard CCW `|cos -sin; sin cos|`, but GLSL builds:

```
| cos   sin |
|-sin   cos |   ≡ rotation by −θ (CW if +θ meant CCW)
```

**GFX-MATH-7 Fixed:** `rectangle.vert` uses CCW column-major `mat2(cos, sin, -sin, cos)`.

### Projection / viewport refresh

| Item | Status |
|------|--------|
| Projection via `mat3_ortho` at init | **Done** |
| Resize rebuilds projection + `glViewport` | **Fixed** (GFX-MATH-5/6) |
| Window size updates live | `window.c` framebuffer callback + `glfwGetFramebufferSize` |

---

## Graphics consumer table

| File | Math types / APIs | Role |
|------|-------------------|------|
| `math/vec2.h`, `math/mat3.h` | Definitions | Header-only |
| `pipeline/rectangle/instance.h` | `Vec2` | Public instance struct |
| `pipeline/rectangle/pipeline.h` | `Mat3`, `Vec2` | Projection + camera on pipeline |
| `pipeline/rectangle/pipeline.c` | `sizeof(Vec2)`, uniforms | Layout + upload |
| `graphics.c` | Builds `Mat3`, owns `cam_*` | Init + per-frame camera copy |
| `gpu/graphics_program.*` | `Vec2` / `Mat3` setters | `glUniform2f` / `glUniformMatrix3fv` |

**Outside graphics:** Only `tests/math/test_math.c` also includes `math/*` (July 18, 2026).

### Instance buffer layout

`RECTANGLE_INSTANCE_STRIDE` = `sizeof(i32) + 2*sizeof(Vec2) + 4*sizeof(f32)`:

| Offset | Field | GL location |
|--------|-------|-------------|
| 0 | `depth` (`i32`) | 1 |
| 4 | `pos` (`Vec2`) | 2 |
| 12 | `size` (`Vec2`) | 3 |
| 20 | `color[3]` (`f32×3`) | 4 |
| 32 | `rotation` (`f32`) | 5 |

---

## Tests (`tests/math/test_math.c`)

| Covered | Not covered |
|---------|-------------|
| `vec2_add/sub/mul/scale/dot/lensq/len/norm` (happy path) | NaN / Inf / near-zero norm |
| `vec2_norm` exact zero | `vec2_mul` naming confusion vs dot |
| Full `mat3_identity` diagonal | Projection / OpenGL layout contract |
| `mat3_from_values` only `data[0]` and `data[8]` | Middle elements; transpose semantics |
| — | Shader rotation sign; resize projection |

Historical regressions **MATH-1** (`vec2_sub`) and **MATH-2** (`mat3_identity`) are covered.

---

## Known bugs and gaps (with evidence)

### Math library

| ID | Severity | Status | Issue | Evidence |
|----|----------|--------|-------|----------|
| MATH-1 | — | **Fixed** | `vec2_sub` used wrong Y formula | `vec2.h`; `test_math` |
| MATH-2 | — | **Fixed** | `mat3_identity` wrong | `mat3.h`; `test_math` |
| MATH-5 | — | **Fixed** | Column-major docs + `mat3_ortho` helper in `mat3.h` | Full type/API comments + `mat3_ortho` |
| MATH-3 | Gap | Open | No multiply / inverse / transpose yet | Ortho helper done; mul still missing |
| MATH-4 | Gap | Open | `<math.h>` dependency via `sqrtf` | `vec2_len` / `vec2_norm` |
| MATH-6 | Low | Open | `mat3.h` includes unused `vec2.h` | `mat3.h` |
| MATH-7 | Low | Open | `vec2_norm` exact-zero only; no epsilon / NaN policy | `vec2.h` |
| MATH-8 | Gap | Open | Test gaps hide layout / edge bugs | `test_math.c` — no layout or NaN cases |

### Graphics consumers (math behavior)

| ID | Severity | Status | Issue | Evidence |
|----|----------|--------|-------|----------|
| GFX-MATH-1 | — | **Fixed** | Window height out-param | `graphics.c` |
| GFX-MATH-2 | — | **Fixed** | `win_height == 0` → inf projection | Zero-size guard |
| GFX-MATH-3 | — | **Fixed** | `cam_pos` / `cam_zoom` never uploaded | pipeline + defaults |
| GFX-MATH-4 | — | **Fixed** | `set_uniform2f` unused | Called for `cam_pos` |
| GFX-MATH-5 | — | **Fixed** | Projection rebuilt on resize via `mat3_ortho` | `graphics.c` |
| GFX-MATH-6 | — | **Fixed** | Default-FB `glViewport` on init/resize | `graphics.c` |
| GFX-MATH-7 | — | **Fixed** | Shader `mat2` CCW column order | `rectangle.vert` |
| GFX-MATH-8 | Low | Open | No public camera / projection update API | Internal `Graphics` fields only |

---

## Invariants

| Invariant | Documented? | Observed |
|-----------|-------------|----------|
| `Vec2` / `Mat3` are POD value types | Implicit | Yes — pass by value |
| `mat3_identity` has 1s on diagonal | Via tests | Yes |
| Ortho maps `(0,0)→(-1,-1)`, `(w,h)→(1,1)` after upload | Knowledge / intent | Yes **if** literals stay column-major packing + `GL_FALSE` |
| `cam_zoom` default 1 | Code | Yes — collapse-to-origin bug fixed |
| Positive rectangle `rotation` is CCW | Shader (GFX-MATH-7 Fixed) | Yes — column-major `mat2(cos, sin, -sin, cos)` |

---

## Roadmap gaps

| Item | Status | Notes |
|------|--------|-------|
| `Vec3` / color type | Todo | `instance.h` — `f32 color[3]` temporary |
| `mat3` multiply, translate, rotate | Todo | Convention fixed (column-major); ortho helper done |
| Fix `vec2_sub`, `mat3_identity` | **Done** | `test_math` |
| Document / enforce Mat3 layout | **Done** | MATH-5 — type + API comments in `mat3.h` |
| Fix shader rotation column order | **Done** | GFX-MATH-7 |
| Camera abstraction | Todo | `graphics.c` comment |
| Window resize → projection + viewport | **Done** | GFX-MATH-5/6 |
| Remove or isolate `<math.h>` | Optional | Engine purity |
| Expand `test_math` (layout, edges) | Todo | MATH-8 |

---

## Related docs

- [graphics.md](./graphics.md) — pipeline, init flow, GPU layer
- [roadmap-and-status.md](./roadmap-and-status.md) — feature checklist, cross-cutting bugs
- [architecture.md](./architecture.md) — header layout, MintCore includes
