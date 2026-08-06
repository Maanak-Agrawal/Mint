# Data Structures

Generic containers in `include/external/foundation/data_structures/`, implementations in `src/foundation/data_structures/`. Compile into **`MintCore`** (`CMakeLists.txt`: `array.c`, `hashmap.c`, `string.c`; hash helpers in `core/hash.c`).

**Last reviewed:** July 18, 2026 (public header API comments on `array.h` / `hashmap.h` / `string.h`).

**Allocator backing:** Array → **Freelist** only. Hashmap → **Freelist** for `Entry` buckets; **Arena_List** for owned key/value payloads. String mutable buffers → `memory_context.persistent_heap`; intern pool → static **Arena** (16 MiB) + referenced **Hashmap**.

**Public headers:** `include/external/foundation/data_structures/{array,hashmap,string}.h` carry concise `/* … */` API comments (ownership modes, macros, create/destroy lifetime, footguns such as `array_pop` return and `hashmap_clear` arena retain). Verified against `src/foundation/data_structures/*.c`.

See also: [allocators.md](./allocators.md), [core-systems.md](./core-systems.md) (`hash.c`), [graphics.md](./graphics.md).

---

## System purpose

| Container | Problem solved | Out of scope |
|-----------|----------------|--------------|
| **Array** | Freelist-backed growable buffer (value bytes or `void*` slots) | Owning pointed-to objects in reference mode; typed iterators |
| **Hashmap** | Open-addressing map with Robin Hood probe; owned copies or caller pointers | Mixed owned-key / referenced-value; value deep-equality; shrinking |
| **String / String_View** | Mutable heap strings + non-owning views + process-wide interning | Locale; UTF-8 validation; intern pool teardown |

**Consumers:** MintGraphics (batch bytes, rectangle batches, uniform cache), File Center (`Asset_Storage`, path intern keys), util/path, logger (`%s` / `%sv`).

**Layer:** MintCore. Depends on Freelist, Arena / Arena_List, `memory_context`, platform `vm_page_size` (hashmap owned arena, string intern arena).

---

## Array (`array.h` / `array.c`)

Freelist-backed dynamic array. Header (`Array*`) and data buffer are **separate** freelist allocations.

### Layout

| Field | Role |
|-------|------|
| `heap` | Freelist for header, buffer, and `freelist_realloc` |
| `mode` | `Array_Value` or `Array_Reference` |
| `data_size` / `data_alignment` | Element size/align (value mode); reference mode slots are always `sizeof(void*)` via `element_size` |
| `length` / `capacity` | Active count / allocated slots |
| `data` | Value: dense `u8*` blob. Reference: `void**` |

### Modes

| Mode | Storage | Push/set | Search |
|------|---------|----------|--------|
| `Array_Value` | `memcpy` of `data_size` | Copies bytes | `memcmp` |
| `Array_Reference` | Stores `void*` | Stores pointer only | Pointer `==` |

Reference mode does **not** own pointees.

### Growth

- Default capacity: `ARRAY_BASE_RESERVE` (**8**), or macro arg.
- Grow on `push` / `insert` when `length >= capacity`: **×2** once (`capacity_multiplier`).
- `array_reserve` grows only when requested **>** current; `MINT_ALLOCATION_ZERO` on new bytes.
- **`array_push_bytes`:** same single ×2 grow — does **not** loop until `length + size` fits (see DS-2).

### Operations (summary)

| API | Notes |
|-----|-------|
| `array_create` / `array_destroy` | Header + zeroed buffer; destroy → clear, free buffer, free header |
| `array_push` / `array_insert` / `array_set` | NULL array/data → no-op + log |
| `array_push_bytes` | Requires `Array_Value` **and** `data_size == 1`; bumps `length` by `size` |
| `array_clear` | Zeroes used region; keeps capacity |
| `array_pop` | Decrements length always on success path; returns `true` **only if** `out != NULL` |
| `array_remove` / `array_swap_remove` | Ordered vs O(1) unordered |
| `array_get` / `front` / `back` | `back` on empty → `get(UINT64_MAX)` → NULL |

**Macros:** `arr_create` / `arr_create_reserve` / `arr_create_custom` → default heap `memory_context.persistent_heap`.

### Ownership / destroy

```
array_create(heap) → freelist: Array header + data[]
  use…
array_destroy → array_clear → freelist_free(data) → freelist_free(header)
```

Reference mode: caller frees pointees **after** destroy (or before if removing individually). Destroy never frees pointees.

---

## Hashmap (`hashmap.h` / `hashmap.c`)

Open-addressing **Robin Hood** table. User supplies `hashfn` / `equalsfn` (`NULL` equals → `memcmp` of `key_size`).

Internal `Entry`: `hash`, `probe`, `key`, `value`, `occupied`.

### Parameters

| Constant | Default | Meaning |
|----------|---------|---------|
| `HASHMAP_BASE_CAPACITY` | `8` | Initial buckets (power of 2) |
| `HASHMAP_LOAD` | `0.75` | Grow when `length >= capacity * load` |
| Index | `hash & (capacity - 1)` | Requires Po2 capacity |

### Algorithm (intended)

- **Insert:** linear probe; Robin Hood swap when `cur->probe < entry.probe`; update when hash+equals match (`out` ← old value ptr).
- **Lookup / contains_key:** stop on empty or `cur->probe < probe`.
- **Remove:** clear slot, backward-shift chain while `probe > 0`.
- **Rehash:** double capacity, new freelist `Entry` array, re-insert occupied entries, free old array.

### Ownership

| Mode | Key/value | Arena |
|------|-----------|-------|
| `Hashmap_Owned` | `arena_list_alloc` + `memcpy` | Created at `hashmap_create` |
| `Hashmap_Referenced` | Store caller pointers | Unused `{0}` |

No mixed ownership. Owned `get` pointers are into arena memory (stable until destroy; not invalidated by rehash of bucket array).

### `hashmap_destroy` (observed)

1. Owned → `arena_list_destroy` (all payload copies).
2. `freelist_free(entries)` if non-NULL (failed create is safe — DS-11).
3. Does **not** free referenced keys/values; zeroes `length`/`capacity`/`entries` but leaves other fields.

**Header destroy comment:** documents owned arena teardown vs referenced no-free; nested resources in owned value structs remain caller's job (rectangle `Batch`).

**`hashmap_clear`:** marks slots unoccupied, `length = 0`; does **not** reset owned arena (bytes retained until destroy).

### Macros

`hmap_create` / `hmap_create_heap` — `Tkey`/`Tvalue` set **copy width** in owned mode. For C strings: use `char*` + referenced stable pointers, or size owned buffers to `strlen+1` — **not** `sizeof(char)`.

---

## String (`string.h` / `string.c`)

| Type | Ownership |
|------|-----------|
| `String` | Mutable: owns `chars` on persistent freelist unless `interned` |
| `String_View` | Non-owning slice |

**APIs (current names):** `string_create`, `string_from_view`, `string_view_from_cstr`, `string_view`, `string_destroy`, `string_intern`, `string_from_interned_view`, mutators, search, `string_split` / `string_view_split`, `string_join`, `hash_string_view`.

### Interning

Lazy `string_intern_ensure`:

- `g_string_intern_arena` — 16 MiB arena
- `g_string_intern_map` — `Hashmap_Referenced`, key `char*` (arena), value `String_View*` (freelist wrapper)
- Hash/equals: `hashcstr` + local `string_cstr_equals`

Returns stable `String_View*`. **No teardown** for the process-wide pool (wrappers + arena live until process exit). Failure paths still set `g_string_intern_ready = true` without null-checking arena/map (DS-8).

### Split / join

- Split → `Array*` of value-mode `String` — destroy each `String` then `array_destroy`.
- Empty delimiter (`""`) → infinite loop in split (DS-7).

---

## Consumers (brief)

### Graphics

| Site | Usage |
|------|--------|
| `Batch.bytes` | `arr_create_custom(u8, Array_Value, 16)`; `array_push_bytes` per field; `array_clear` per frame |
| `Rectangle_Pipeline` | Owned `Hashmap` `Rectangle_Uniform`→`Batch`; reference `Array` of `Batch*` into arena copies; destroy GPU/bytes **before** `hashmap_destroy` |
| `Graphics_Program.uniforms` | `hmap_create(char, GLuint, Hashmap_Owned, hashcstr, equalscstr)` — **broken key size** (DS-5) |

### File Center / path

| Site | Usage |
|------|--------|
| `Asset_Storage` | Referenced map `String_View*`→`void*`; reference `Array` of assets; keys from `path_intern_key` / `string_intern` |
| `path_intern_key` | Normalize → `string_intern` → destroy temp `String` |
| `asset_storage_put` | Always `array_push` even on key update — duplicate `all` entries / double-destroy risk if called twice (**FC-8**; see [file-center.md](./file-center.md)) |

---

## Dependencies

| Kind | Detail |
|------|--------|
| Compile | `freelist.h`, `arena_list.h`, `arena.h`, `memory_context.h`, `logger.h`, `hash.h`, `virtual_memory.h` (page size) |
| Link | MintCore (no separate target) |
| Runtime | `memory_context` init before macros; VM for owned hashmap arena + intern arena |

---

## Invariants

| Invariant | Documented | Observed |
|-----------|------------|----------|
| Hashmap capacity power of 2 | Implicit (mask index) | Preserved by doubling; base 8 OK |
| Robin Hood: lookup early-exit `probe < expected` | Classic RH | `get` / `contains_key` yes; **`remove` uses wrong `probe==0` exit (DS-4)** |
| Rehash preserves length == occupied count | Implied | **Violated — length not reset (DS-1)** |
| Rehash resets probe distances | Required for RH | **Violated — old `probe` kept (DS-3)** |
| Owned payloads freed only via arena destroy | Yes | Yes; updates/removes leak arena slots until destroy |
| Array grow keeps old buffer if realloc fails | Should | **`array->data = realloc(...)` clobbers ptr on NULL (DS-6)** |
| Interned `String` not mutated/freed | `interned` flag | Mutators no-op; `string_destroy` skips free |
| `array_push_bytes` capacity ≥ length+size after grow | Implied | **Fixed** — loops grow until fit (DS-2) |

---

## Known bugs (July 18, 2026)

IDs shared with [roadmap-and-status.md](./roadmap-and-status.md). Architecture P0 items below marked **Fixed** in the same-day bugfix sweep (all 7 CTest suites passed).

### Fixed (architecture P0)

| ID | Sev | Status | One-line note |
|----|-----|--------|---------------|
| **DS-1 / DS-3** | Critical/High | **Fixed** | Rehash resets `length` and entry `probe` before re-insert |
| **DS-4** | High | **Fixed** | `hashmap_remove` Robin Hood search matches `get` |
| **DS-2 / DS-6** | High | **Fixed** | `array_grow_to` safe realloc + loop grow for `push_bytes` |
| **DS-5** | High | **Fixed** | Graphics uniforms use `char*` `Hashmap_Referenced` (also G-13) |
| **DS-7** | Medium | **Fixed** | Empty delimiter rejected in `string_view_split` |
| **DS-10** | Low | **Fixed** | `contains_value` skips unoccupied entries |
| **DS-11** | Low | **Fixed** | `hashmap_destroy` null-safe for failed create |
| **FC-8** | Medium | **Fixed** | `asset_storage_put` no duplicate `all` on key update — see [file-center.md](./file-center.md) |

### Open

| ID | Sev | Location | Bug |
|----|-----|----------|-----|
| **DS-8** | **Medium** | `string_intern_ensure` | No check that `arena_create` / `hashmap_create` succeeded; still sets `ready`. |
| **DS-9** | **Medium** | owned `put` update | On key hit, new key/value copies orphaned in arena until destroy. |
| **DS-12** | **Low** | `hashmap.h` comment | **Fixed** (docs) — destroy guidance matches owned/referenced semantics. |
| **DS-13** | **Low** | NULL heap | `array_create` / `hashmap_create` do not reject NULL freelist. |

### Footguns (not separate bugs)

| Issue | Detail |
|-------|--------|
| `hashmap_clear` + owned | Arena not reclaimed |
| `array_pop` return | `true` only when `out != NULL` |
| Capacity 0 array | Grow `0×2=0` never progresses |
| Logger `%s` | Wired in logger (roadmap); older notes may say otherwise |
| Intern pool | Process lifetime; no `string_intern_shutdown` |

---

## Test gaps (`tests/data_structures/test_containers.c`)

Covers: small value/ref array, owned u64 map (2 entries — **no rehash**), basic string/intern. **Missing:** rehash (≥6 puts), remove under collision, `array_push_bytes` large size, split empty delim, grow OOM path, graphics-style `char` key map, referenced string keys.

---

## Suggested remaining work

| Change | Notes |
|--------|-------|
| Check intern init failures before `ready` | **DS-8** still open |
| Avoid orphaning owned key/value on update | **DS-9** still open |
| Reject NULL freelist at create | **DS-13** still open; **DS-12** Fixed via header comments |

### Changes that would not work

| Proposal | Why it fails |
|----------|----------------|
| “Traverse entries and free before destroy” for owned maps | Payloads live in arena_list; per-entry free API does not exist — would double-free or no-op wrongly |
| Fix DS-5 by only changing equals to `memcmp` of 1 byte | Still only one character of identity; collisions across names sharing first char |
| Rely on load factor alone to prevent full-table `contains_key` infinite loop | With DS-1, `length` can exceed reality; if table ever fills, `contains_key`'s `while(true)` has no wrap guard |

---

## Quick reference: caller checklist

**Array**

- Mode: values vs pointers; reference pointees outlive array.
- Prefer `array_reserve` before large `push_bytes` when known size (DS-2 Fixed).
- Grow paths keep old `data` on realloc failure (DS-6 Fixed).

**Hashmap**

- Hash/equals must match key representation and ownership width.
- Owned struct values with nested resources: tear down before `hashmap_destroy`.
- `remove` / rehash length+probe Fixed (DS-1/3/4); still prefer stress tests for collision chains.

**String**

- Destroy split parts individually.
- Never pass `""` as delimiter.
- Interned views are immortal for process life; do not free `chars`.
