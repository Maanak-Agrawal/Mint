# Allocators

VM-backed allocation in `include/external/foundation/allocators/` and `src/foundation/allocators/`. All four allocators sit on the platform virtual-memory API (`vm_reserve` / `vm_commit` / `vm_release`); macOS implements that via `mmap` + `mprotect` in `src/foundation/platform/mac/mac_virtual_memory.c`.

**Last reviewed:** July 18, 2026 (public header API comments added on arena / arena_list / freelist / generic_allocator).

---

## Public header documentation

Block comments on the four public allocator headers document contracts verified against `src/foundation/allocators/*.c`:

| Header | Documented |
|--------|------------|
| `arena.h` | Struct fields, `ARENA_*` / `arallocate*`, create/destroy ownership, bump alloc + alignment, pop/popto/clear (no decommit), `arena_generic_alloc` only |
| `arena_list.h` | Value-type list + `Node`, create failure (`head`/`cur` NULL), chain alloc/grow, pop vs popto vs clear, `arlallocate*` (return `u8*`, no `T*` cast) |
| `freelist.h` | Opaque heap, create/destroy, first-fit alloc (size rounded to alignment; user ptr = header+size), realloc relocate+`MIN` copy, free/reset, generic adapters |
| `generic_allocator.h` | Vtable brace-init, NULL-safe `generic_allocate` / `realloc` / `free`, `allocate` / `allocate_n` |

Comments describe observed API behavior (including freelist pointer-alignment caveat); they do not claim intended fixes for open bugs (**F-10**, **AL-5**).

---

## Layer stack

```
Container / subsystem (Array, Hashmap, Graphics_Program, …)
        ↓ macros (arr_create, hmap_create, arallocate, flallocate, …)
Allocator API (arena, freelist, arena_list, generic)
        ↓ vm_reserve / vm_commit / vm_release
Platform VM (mac_virtual_memory.c: mmap, mprotect, munmap)
```

Shared types and helpers live in `include/external/foundation/core/memory.h`:

| Symbol | Role |
|--------|------|
| `KB` / `MB` / `GB` | Size literals |
| `ALIGN_UP` / `ALIGN_DOWN` | Power-of-two alignment (assumes `a` is Po2) |
| `Mint_Allocation_Flags` | `MINT_ALLOCATION_NONE`, `MINT_ALLOCATION_ZERO` |

---

## Virtual memory interaction

| Function | macOS behavior | Allocator usage |
|----------|----------------|-----------------|
| `vm_reserve(size)` | `mmap(..., PROT_NONE, MAP_PRIVATE\|MAP_ANON)` | Returns `{ data, size }`. Arena/Freelist struct is placed at `data`. **`MAP_FAILED` → `{NULL, 0}`.** |
| `vm_commit(ptr, size)` | `mprotect(ptr, size, PROT_READ\|PROT_WRITE)` | Makes reserved bytes usable. Size should be page-aligned for reliable `mprotect`. |
| `vm_decommit(ptr, size)` | `mprotect(..., PROT_NONE)` | **Not used** by allocators today. |
| `vm_release(ptr, size)` | `munmap(ptr, size)` | `arena_destroy` / `freelist_destroy` / `arena_list_destroy` (per arena). |
| `vm_page_size()` | `getpagesize()` | Initial commit granularity for `memory_context` and hashmap arena_list. |

**Reserve vs commit model:** A large virtual range is reserved up front (`reserved` / `reserve_size`). Only a prefix is committed (`commit_pos`). Allocators grow `commit_pos` by calling `vm_commit` on new ranges when the bump or freelist exhausts committed memory.

---

## Arena (bump allocator)

**Files:** `arena.h`, `arena.c`  
**CMake:** `MintCore`

### Struct layout

```c
typedef struct {
    u64 reserved;      // total VM mapping size (aligned to ARENA_ALIGN)
    u64 commit_size;   // granularity for incremental commits (typically page size)
    u64 pos;           // bump cursor: byte offset from arena base (absolute)
    u64 commit_pos;    // high-water committed byte offset from arena base
} Arena;
```

| Constant | Value | Meaning |
|----------|-------|---------|
| `ARENA_ALIGN` | `sizeof(void*)` (8) | Reserve/commit alignment |
| `ARENA_BASE_POS` | `sizeof(Arena)` (32) | First allocatable byte; struct lives at base |

**Memory map (ascending addresses):**

```
[0 .. ARENA_BASE_POS)     Arena metadata (inline at mapping base)
[ARENA_BASE_POS .. pos)    Live allocations (bump region)
[pos .. commit_pos)        Committed but unused slack
[commit_pos .. reserved)   Reserved, not yet committed (PROT_NONE on macOS)
```

### Algorithm: `arena_alloc`

1. `pos_aligned = ALIGN_UP(arena->pos, alignment)`
2. `new_pos = pos_aligned + size` — **correct** in current source (was wrong in June 2026 refactor report).
3. If `new_pos > arena->reserved` → return `NULL`.
4. If `new_pos > arena->commit_pos` → incremental commit (see bugs below).
5. `arena->pos = new_pos`; return `(u8*)arena + pos_aligned`.
6. If `MINT_ALLOCATION_ZERO`, `memset` the user region.

### Algorithm: pop / clear

| API | Semantics |
|-----|-----------|
| `arena_pop(arena, nbytes)` | Subtract `MIN(nbytes, pos - ARENA_BASE_POS)` from `pos`. Parameter is **bytes to pop**, not a target offset. |
| `arena_popto(arena, target_pos)` | Clamps `target_pos` to `≥ ARENA_BASE_POS`, then pops until `pos == target_pos`. |
| `arena_clear` | `arena_popto(arena, ARENA_BASE_POS)`. |

**Scoped temp pattern** (used in `graphics_program_compile`):

```c
u64 mark = program->allocator->pos;
// … arallocate / arallocate_n …
arena_popto(program->allocator, mark);
```

### Macros

| Macro | Expansion |
|-------|-----------|
| `arallocate(arena, T, flags)` | `(T*)arena_alloc(arena, sizeof(T), alignof(T), flags)` |
| `arallocate_n(arena, T, n, flags)` | `(T*)arena_alloc(arena, sizeof(T)*(n), alignof(T), flags)` — **fixed** (was `generic_allocate` in June 2026). |

`arena_generic_alloc` (static in header): adapts `Arena*` to `Generic_Allocator.alloc` signature. **No** `arena_generic_free` / realloc adapters.

### Complexity

| Operation | Time | Notes |
|-----------|------|-------|
| `arena_alloc` | O(1) amortized | Occasional `vm_commit` syscall |
| `arena_pop` / `popto` / `clear` | O(1) | No decommit |
| `arena_create` / `destroy` | O(1) | One `mmap` / `munmap` |

### Invariants (intended)

- `ARENA_BASE_POS <= pos <= reserved`
- `commit_pos <= reserved` — **violated by A-5** when `commit_size > reserve_size` at create
- `pos <= commit_pos` after successful alloc (when commit logic is correct and A-5 does not apply)
- Allocations do not overlap; bump only moves forward until pop/clear

### Create notes

`arena_create` aligns sizes to `ARENA_ALIGN` (pointer size), **not** page size. Initial `vm_commit(arena, commit_size)` is not clamped to `reserve_size` (**A-5**). NULL on reserve/commit failure; releases mapping on commit fail.
### Consumers

| Consumer | Arena | Pattern |
|----------|-------|---------|
| `memory_context.persistent_arena` | 1 GiB reserve, page commit | **Created but unused** — no reads in codebase except init/shutdown |
| `memory_context.scratch_arena` | 15 MiB reserve, page commit | `graphics_program_create` / compile temp shader buffers; mark/popto |
| `arena_list` | Nested arenas | Each node owns an `Arena*` |
| `graphics_program.c` | Scratch arena | `arallocate_n` for shader source; `arena_popto` after compile |

---

## Freelist (intrusive first-fit heap)

**Files:** `freelist.h`, `freelist.c`  
**CMake:** `MintCore`

### Struct layout

**`Freelist`** (opaque in header; defined in `.c`):

```c
struct Freelist {
    u64 reserve_size;
    u64 commit_size;
    u64 commit_pos;
    Free_Block* head;
};
```

**`Free_Block`** (internal):

```c
typedef struct Free_Block {
    struct Free_Block* next;
    u64 size;          // user bytes in this block (not including header)
} Free_Block;
```

| Constant | Value |
|----------|-------|
| `FREELIST_ALIGN` | `sizeof(void*)` |
| `FREELIST_BASE_POS` | `sizeof(Freelist)` (32 on 64-bit: 3×u64 + pointer) |
| `FREE_BLOCK_SIZE` | `sizeof(Free_Block)` (16) |

**Committed layout at create:**

```
[0 .. FREELIST_BASE_POS)           Freelist metadata
[FREELIST_BASE_POS .. +FREE_BLOCK) Free_Block header (head)
[header+16 .. commit_pos)          Initial free user bytes (head->size)
```

User pointer returned from `freelist_alloc` = `(u8*)block + FREE_BLOCK_SIZE`.

### Algorithm: `freelist_alloc`

1. `size = ALIGN_UP(size, alignment)` — **size** is rounded; the **returned pointer** is not re-aligned (user ptr = block + 16).
2. First-fit walk from `head`. If `head == NULL`, growth commits remaining reserve then retries (**F-4** Fixed).
3. Block fits if `block->size >= size + FREE_BLOCK_SIZE` (requires an extra header even when consuming whole — see **F-5**).
4. **Split** if `remaining = block->size - size - FREE_BLOCK_SIZE > FREE_BLOCK_SIZE`; else consume whole node. Split sets `new_block->size = remaining - FREE_BLOCK_SIZE` (under-counts — see **F-6**).
5. On exhaustion at **non-null** tail only: if `commit_pos + commit_size <= reserve_size`, `vm_commit` next full `commit_size` chunk (no partial tail commit — **F-7**), append new `Free_Block`, try merge with predecessor if adjacent.
6. Zero-fill on `MINT_ALLOCATION_ZERO`. No NULL-check on `freelist` itself (**F-8**).

### Algorithm: `freelist_free`

1. Recover header: `block = (Free_Block*)(mem - FREE_BLOCK_SIZE)` — **UB if `mem` or `freelist` is NULL** (**F-8**).
2. Insert into singly linked list **sorted by address** (linear scan).
3. Coalesce forward and backward with adjacent free blocks.
4. Public signature takes `b8*` (API footgun; callers cast).

### Algorithm: `freelist_realloc`

Always **alloc + `memcpy(new, old, old_size)` + free** — no in-place growth. Copy length is **always `old_size`**, not `MIN(old,new)` — shrink overruns the new buffer (**F-9**). `old == NULL` → UB on memcpy/free.

### Algorithm: `freelist_reset`

Replaces list with a single free block at `FREELIST_BASE_POS`:

```c
head->size = freelist->commit_pos - FREELIST_BASE_POS - FREE_BLOCK_SIZE;
head->next = NULL;
freelist->head = head;
```

Does not decommit; assumes no live pointers into old allocations.

### Macros

| Macro | Role |
|-------|------|
| `flallocate(freelist, T, flags)` | Single element |
| `flallocate_n(freelist, T, n, flags)` | Array |
| `flrealloc(freelist, old, T, old_len, new_len, flags)` | Typed realloc |

Generic adapters: `freelist_generic_alloc`, `freelist_generic_realloc`, `freelist_generic_free` (static in header).

### Complexity

| Operation | Time |
|-----------|------|
| `freelist_alloc` | O(n) blocks scanned; occasional commit |
| `freelist_free` | O(n) insert position + O(1) coalesce |
| `freelist_realloc` | O(n) + copy |
| `freelist_reset` | O(1) |

### Consumers

| Consumer | Heap | Usage |
|----------|------|-------|
| `memory_context.persistent_heap` | 2 GiB freelist | Default for `arr_create`, `hmap_create` |
| `Array` | Per-array `heap` field | Header + data buffer; realloc on grow |
| `Hashmap` | `hashmap.heap` | `Entry` table; grow on load |
| `Rectangle_Pipeline` | `pipeline.heap` | Pipeline struct, batches, uniform storage |
| `graphics.c` | `persistent_heap` | Passes heap into `rectangle_pipeline_create` |

---

## Arena list (chained bump allocators)

**Files:** `arena_list.h`, `arena_list.c`  
**CMake:** `MintCore`

### Struct layout

```c
typedef struct Node {
    Arena* arena;
    struct Node* next;
} Node;   // NODE_POS = sizeof(Node) = 16

typedef struct {
    u64 initial_reserve;
    u64 commit_size;
    Node* head;
    Node* cur;           // active arena for alloc
} Arena_List;
```

`Arena_List` is a **value type** (embedded in `Hashmap`); not heap-allocated itself.

### Algorithm: `arena_list_create`

1. Store sizing params.
2. `arena_create(initial_reserve, commit_size)` — **no NULL check** (**AL-2**).
3. First `Node` allocated **inside** head arena via `arallocate(head_arena, Node, …)`.
4. `head = cur = that node` — dereferences NULL node if create/alloc failed.

**Hashmap_Owned** calls this with `initial_reserve = sizeof(Entry) * 8` (320) and `commit_size = vm_page_size()` (16384 on Apple Silicon) — triggers **A-5**.

### Algorithm: `arena_list_alloc`

1. Walk from `cur` while `cur->arena->reserved - cur->arena->pos < ALIGN_UP(size, alignment)` (does **not** model bump alignment padding — **AL-5**).
2. If next node exists, advances `cur_node` **but does not update `cur` / `arena_list->cur`** → infinite loop when a later arena has space (**AL-3**). Latent today because pop/clear are unused and growth always appends while `cur` stays at the tail.
3. Else grow: `arena_create(cur->reserved * 2, commit_size)` — **no NULL check** (**AL-2**); link new `Node` inside new arena; set `cur`.
4. Delegate to `arena_alloc` on (possibly stale) `cur`.

**Growth:** Doubling reserve per new arena; commit size stays `arena_list.commit_size`.

### Algorithm: pop / clear

| API | Behavior |
|-----|----------|
| `arena_list_pop(list, ptr)` | Find arena containing `ptr`; `arena_popto` to that offset. |
| `arena_list_popto(list, ptr)` | Pop target arena to `ptr`; subsequent arenas cleared to `NODE_POS` (retain node headers). |
| `arena_list_clear` | Every arena `arena_popto(NODE_POS)`; `cur = head`. |

`arena_list_pop` / `popto` / `clear` are **implemented but unused** in current codebase.

### Macros

`arlallocate`, `arlallocate_n` — mirror arena typed helpers.

### Consumers

| Consumer | Mode | Usage |
|----------|------|-------|
| `Hashmap` (`Hashmap_Owned`) | Owned keys/values | `arena_list_create(entry_size * capacity, vm_page_size())`; `arena_list_alloc` copies key/value bytes |

Referenced mode (`Hashmap_Referenced`): `arena` field zeroed; no arena_list traffic.

---

## Generic allocator

**Files:** `generic_allocator.h`, `generic_allocator.c`  
**CMake:** `MintCore`

### Struct

```c
typedef struct {
    void* ctx;
    allocate_fn alloc;
    free_fn free;
    realloc_fn realloc;
} Generic_Allocator;
```

Thin vtable wrapper. **No `generic_allocator_create` factory** — callers brace-initialize:

```c
Generic_Allocator ga = {
    .ctx = arena,
    .alloc = arena_generic_alloc,
    .free = NULL,      // arena has no generic free
    .realloc = NULL
};
```

### API

| Function | Behavior |
|----------|----------|
| `generic_allocate` | NULL-safe; calls `allocator->alloc(...)`. Impl returns `b8*` while header declares `u8*` (**G-1**). |
| `generic_realloc` | NULL-safe if `allocator` / `realloc` fn NULL |
| `generic_free` | NULL-safe if `allocator` / `free` / `mem` NULL |

Macros: `allocate(ga, T, flags)`, `allocate_n(ga, T, n, flags)`.

### Usage today

**In-tree consumers:** `fc_config_load` / `image_load` use `memory_context.persistent_heap_generic`. Freelist/arena generic adapters remain the wiring for those views.

---

## Memory context wiring

**Files:** `memory_context.h`, `memory_context.c`

```c
typedef struct {
    Arena* persistent_arena;   // 1 GiB — unused after init
    Arena* scratch_arena;      // 15 MiB — graphics shader scratch
    Freelist* persistent_heap; // 2 GiB — default container heap
    Generic_Allocator persistent_arena_generic; // alloc only
    Generic_Allocator persistent_heap_generic;  // alloc/free/realloc
} Memory_Context;
```

`mint_memory_context_init()` creates all three with `vm_page_size()` commit granularity and wires both `*_generic` views. **NULL-checks** create results and destroys any partial success. `mint_memory_context_shutdown()` destroys all three and zeroes the context.

Container convenience macros hard-wire `memory_context.persistent_heap`:

- `arr_create` / `arr_create_reserve` → `array_create(memory_context.persistent_heap, …)`
- `hmap_create` → `hashmap_create(memory_context.persistent_heap, …)`

Override heap: `arr_create_custom`, `hmap_create_heap`.

---

## CMake

All four sources in `MintCore` (`CMakeLists.txt`):

- `src/foundation/allocators/arena.c`
- `src/foundation/allocators/arena_list.c`
- `src/foundation/allocators/freelist.c`
- `src/foundation/allocators/generic_allocator.c`

---

## Known bugs and risks (source-verified)

**Last reviewed:** July 18, 2026 — architecture P0 fix sweep. All 7 CTest suites passed after the fix sweep.

### Open — remaining

| ID | Sev | Issue | Notes |
|----|-----|-------|-------|
| **F-10** | **Low** | Returned pointer not aligned to `alignment` | Only `size` is `ALIGN_UP`'d; user ptr = `block + 16`. |
| **AL-5** | **Low** | Space check ignores bump alignment padding | May call `arena_alloc` that returns NULL without growing. |
| **MC-1** | **Info** | `persistent_arena` allocated but unused | 1 GiB reserved mapping overhead. |
| **P-decommit** | **Info** | `vm_decommit` unused | Arena clear keeps committed pages. |

### Fixed July 18, 2026 (architecture P0 + earlier same-day sweep)

| ID | Fix |
|----|-----|
| **F-4** | **Fixed** — empty freelist (`head == NULL`) grows remaining reserve then retries |
| **A-5** | **Fixed** — create clamps `commit_size ≤ reserve_size`; Hashmap_Owned page-sized reserve |
| **AL-2** | **Fixed** — NULL-check after `arena_create` on create/grow |
| **AL-3** | **Fixed** — advancing to `next` also updates `cur` |
| **F-5 / F-6** | **Fixed** — fit allows whole-block consume; split free-size accounting corrected |
| **F-7** | **Fixed** — partial tail commit via `MIN(commit_size, remaining)` |
| **F-8** | **Fixed** — NULL guards on freelist alloc/free/realloc |
| **F-9** | **Fixed** — realloc `memcpy` uses `MIN(old_size, new_size)` |
| **AL-4** | **Fixed** — `arena_list_clear` NULL-safe when `head` missing |
| **G-1** | **Fixed** — `generic_allocate` returns `u8*` matching header |
| **A-1** | Commit: `MIN(ALIGN_UP(new_pos, commit_size), reserved)` |
| **A-2 / P-1** | `vm_reserve` returns NULL on `MAP_FAILED`; create paths check + release |
| **A-3** | `memory_context_init` NULL-checks and cleans up partial init |
| **A-4** | `arena_popto` clamps to `ARENA_BASE_POS` |
| **A-6 / A-7** | NULL destroy; zero-size alloc does not advance bump |
| **AL-1** | `arena_list_pop` → `arena_popto` |
| **F-1** | Reset size = `commit_pos - FREELIST_BASE_POS - FREE_BLOCK_SIZE` |
| **F-2 / F-3** | Removed unused `Freelist.size` and `TOLERANCE` |
| **G-generic** | `generic_allocate` / realloc / free NULL-safe |

### Fixed since June 2026 `refactor/allocators.md`

| Issue | Status |
|-------|--------|
| Bump end `new_pos = pos_aligned + size` | **Fixed** |
| `MIN` macro returning maximum | **Fixed** |
| `commit_pos` never updated after commit | **Fixed** (and growth math fixed per A-1) |
| `arallocate_n` → `generic_allocate` on `Arena*` | **Fixed** |
| Freelist unimplemented / not in CMake | **Obsolete** |

---

## Consumer summary table

| Subsystem | Allocator(s) | Entry point |
|-----------|--------------|-------------|
| Global init | arena ×2, freelist ×1 | `mint_memory_context_init` |
| `Array` | Freelist | `array_create` / `flallocate` / `freelist_realloc` on grow |
| `Hashmap` entries | Freelist | `freelist_alloc` on `heap` |
| `Hashmap` owned KV | Arena list | `arena_list_create` + `arena_list_alloc` (page reserve; **A-5** Fixed) |
| `String` / `path` | Freelist | `freelist_alloc` / `freelist_realloc` |
| `Graphics_Program` | Scratch arena + owned hashmap | `arallocate_n`, `arena_popto`; uniforms map |
| `Rectangle_Pipeline` | Freelist + owned hashmap | `flallocate`, `hmap_create_heap` |
| `Generic_Allocator` | — | `persistent_*_generic` on memory_context; FC config/image |

---

## Suggested hardening (remaining)

1. ~~P0 allocator correctness~~ — **Fixed** July 18, 2026 (F-4/A-5/AL-2/3/F-5…F-9/AL-4/G-1).
2. Use or drop unused `persistent_arena` (**MC-1**).
3. Optionally decommit on arena clear/pop for RSS (**P-decommit**).
4. Align user pointers to requested `alignment` (**F-10**); fix arena_list space check (**AL-5**).
5. Extend `test_allocators` for empty-list growth, commit clamp, arena_list pop+reuse, realloc shrink.

---

## Related docs

- VM layer detail: `core-systems.md`
- Container coupling: `data-structures.md`
- Status checklist: `roadmap-and-status.md`
- June 2026 point-in-time report: `refactor/allocators.md` — **partially stale**; use this doc + source instead.
