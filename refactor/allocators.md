# Allocators — Refactor Analysis

Analysis date: June 2026. Scope: `src/allocators/{arena,generic_allocator,freelist}.c`, `headers/external/allocators/*`, and allocator usage in `src/client/main.c`. Cross-checked against `.ai/knowledge/allocators.md`, `core-systems.md`, and `src/platform/mac/mac_virtual_memory.c`.

**Method:** Static review of source, grep for call sites, manual trace of bump/commit math, and a local `MintApp` smoke run (`./build/debug/MintApp` exits 0). No source was modified.

---

## Summary (prioritized bullet list)

1. **Critical — `arena_alloc` bump math is wrong** (`src/allocators/arena.c:62-64,94`). `new_pos` is computed as `arena->pos + pos_aligned` instead of `pos_aligned + size`. This can cause **overlapping allocations**, incorrect bounds checks, and massive internal fragmentation. The simple `main.c` smoke test masks this because it performs only two single-`u64` allocations with a rewind in between.
2. **High — `MIN` macro returns the maximum** (`src/allocators/arena.c:20,111`). Used in `arena_pop` and commit capping; popping more bytes than available can rewind `arena->pos` below `ARENA_BASE_POS`, corrupting arena metadata.
3. **High — `arena->commit_pos` is never updated after incremental `vm_commit`** (`src/allocators/arena.c:73-92`). Commit growth logic re-runs on every allocation past the initial commit window; combined with broken rounding/capping, incremental commit is unreliable.
4. **High — `arallocate_n` passes `Arena*` to `generic_allocate`** (`headers/external/allocators/arena.h:6`). Interprets arena fields as `Generic_Allocator` members → undefined behavior if used.
5. **Medium — `arena_create` does not handle `vm_reserve` failure** (`src/allocators/arena.c:28`). `mac_virtual_memory.c` never checks `MAP_FAILED`; a failed `mmap` leads to writes through an invalid pointer.
6. **Medium — Freelist is entirely unimplemented** (`src/allocators/freelist.c`, not in `CMakeLists.txt`). Header API exists but has no backing code and questionable `b8*` parameters.
7. **Low — API/design gaps:** no `free_fn` on `Generic_Allocator`, duplicated `ALIGN`/`struct` definitions, misleading `MEMORY_LOG` format specifiers, `main.c` magic reserve size and missing error checks.
8. **Improvement —** Consolidate alignment helpers, fix commit algorithm to round with `ALIGN_UP` against `commit_size`, add mark/pop helpers, wire freelist into CMake when implemented, and add focused allocator tests (currently none).

---

## Confirmed bugs (with file:line evidence, severity: critical/high/medium/low)

### 1. Incorrect bump end calculation in `arena_alloc` — **critical**

**Evidence** (`src/allocators/arena.c`):

```62:64:src/allocators/arena.c
    u64 pos_aligned = ALIGN_UP(arena->pos, alignment);
    u64 new_pos = arena->pos + pos_aligned;
```

```94:96:src/allocators/arena.c
    arena->pos = new_pos;

    u8* memory = (u8*)(arena) + pos_aligned;
```

**Fact:** `pos_aligned` is already the absolute offset of the allocation start (aligned bump cursor). The allocation end must be `pos_aligned + size`. The code adds `arena->pos` again and never adds `size`.

**Concrete overlap example (inference, follows directly from the code):**

| Step | `arena->pos` | `size` | `pos_aligned` | Returned range | `new_pos` (buggy) |
|------|-------------|--------|---------------|----------------|-------------------|
| Alloc A | 10 | 100 | 16 | bytes 16–115 | 26 |
| Alloc B | 26 | 50 | 32 | bytes 32–81 | 58 |

Alloc B overlaps Alloc A on bytes 32–81. **Confirmed logic bug**; overlap is a **deduced consequence**, not runtime-observed in CI (no tests).

**Why a fix works:** Setting `new_pos = pos_aligned + size` and `arena->pos = new_pos` is the standard bump-allocator invariant: cursor always points past the last allocated byte. Bounds check `new_pos > arena->reserved` then correctly guards exhaustion.

**Why smoke test passes:** `main.c` allocates one 8-byte `u64` twice around `arena_clear`. With `ARENA_BASE_POS = 32`, both allocations land at offset 32; the buggy advance `32 → 64` still fits in the initial commit; no second live allocation overlaps the first.

---

### 2. `MIN` macro computes maximum — **high**

**Evidence** (`src/allocators/arena.c`):

```20:20:src/allocators/arena.c
#define MIN(x, y) ((x) > (y) ? (x) : (y))
```

```111:112:src/allocators/arena.c
    u64 size = MIN(pos, arena->pos - ARENA_BASE_POS);
    arena->pos -= size;
```

**Fact:** When `pos > (arena->pos - ARENA_BASE_POS)`, `size` becomes `pos` (the larger value). `arena->pos` is decremented by more than the used bump region, potentially dropping below `ARENA_BASE_POS` (where the `Arena` struct lives).

**Example:** `arena->pos = 80`, `ARENA_BASE_POS = 32`, available = 48. `arena_pop(arena, 100)` → `size = 100` → `arena->pos = 80 - 100` → unsigned wrap or metadata corruption.

**Why a fix works:** `MIN` should return the smaller operand, or replace with a named helper / `((x) < (y) ? (x) : (y))`. Capping pop to available bytes preserves the invariant `arena->pos >= ARENA_BASE_POS`.

---

### 3. `commit_pos` never updated after incremental commit — **high**

**Evidence** (`src/allocators/arena.c`):

```73:92:src/allocators/arena.c
    if (new_pos > arena->commit_pos)
    {
        u64 new_commit_pos = new_pos + arena->commit_pos + 1;
        new_commit_pos -= (new_commit_pos % arena->commit_size);

        // cap:
        new_commit_pos = MIN(new_commit_pos, arena->commit_size);

        u8* page = (u8*)(arena) + arena->commit_pos;
        u64 commit_size = new_commit_pos - arena->commit_pos;

        // Commit failed
        if (!vm_commit(page, commit_size))
        {
            ...
            return NULL;
        }

        MEMORY_LOG("Arena %p committed a new page:...");
    }
```

**Facts:**

- `arena->commit_pos` is set only in `arena_create` (`src/allocators/arena.c:44`). No assignment after successful `vm_commit` in `arena_alloc`.
- Every allocation with `new_pos > commit_pos` re-enters this block with the same stale `commit_pos`.
- `new_commit_pos = MIN(..., arena->commit_size)` caps to the **commit granularity** (e.g. 4096), not `arena->reserved`, and uses the broken `MIN` (max) macro.

**Platform constraint** (`src/platform/mac/mac_virtual_memory.c:22-28`): `vm_commit` wraps `mprotect`, which requires page-aligned address and size. Incremental commits depend on correct size arithmetic; stale `commit_pos` makes repeated `mprotect` calls at the same offset likely (may succeed idempotently on macOS but is logically wrong).

**Why a fix works:** After successful `vm_commit`, assign `arena->commit_pos = new_commit_pos` where `new_commit_pos = ALIGN_UP(need_end, arena->commit_size)` and `need_end = pos_aligned + size`. Tracking the high-water committed byte offset matches the intended reserve/commit design documented in `.ai/knowledge/allocators.md`.

---

### 4. `arallocate_n` type mismatch — **high**

**Evidence** (`headers/external/allocators/arena.h`):

```5:6:headers/external/allocators/arena.h
#define arallocate(arena, T, flags) ((T*)arena_alloc(arena, sizeof(T), alignof(T), (flags)))
#define arallocate_n(arena, T, n, flags) ((T*)generic_allocate(arena, sizeof(T) * (n), alignof(T), (flags)))
```

**Evidence** (`src/allocators/generic_allocator.c`):

```8:10:src/allocators/generic_allocator.c
void* generic_allocate(Generic_Allocator* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    return allocator->alloc(allocator->ctx, size, alignment, flags);
}
```

**Fact:** `generic_allocate` expects `Generic_Allocator*` (`ctx` + `alloc` fn). `Arena*` layout is `{ reserved, commit_size, pos, commit_pos }` (`src/allocators/arena.c:8-15`). Passing `Arena*` treats `reserved` as `ctx` and `commit_size` as a function pointer.

**Status:** Macro is **broken if invoked**; currently **unused** in the repo (grep shows no call sites). Still a public API footgun.

**Why a fix works:** Mirror `arallocate`: `((T*)arena_alloc(arena, sizeof(T) * (n), alignof(T), (flags)))`.

---

### 5. `arena_create` missing `vm_reserve` failure handling — **medium**

**Evidence** (`src/allocators/arena.c:28-44`):

```28:44:src/allocators/arena.c
    Arena* arena = vm_reserve(reserve_size).data;
    ...
    if (!vm_commit(arena, commit_size))
    {
        ...
        return NULL;
    }
    ...
    arena->commit_size = commit_size;
```

**Evidence** (`src/platform/mac/mac_virtual_memory.c:6-19`): `vm_reserve` returns `{ data = mmap(...), size }` with **no `MAP_FAILED` check**.

**Fact:** On failure, `arena` may be `(void*)-1`. Subsequent `vm_commit` and field writes are invalid.

**Why a fix works:** Check `block.data == MAP_FAILED` (or equivalent) in `vm_reserve` or `arena_create`, release if needed, return `NULL`. Matches documented convention that `arena_create` returns `NULL` on failure (`.ai/knowledge/conventions.md`).

---

### 6. `arena_popto` allows rewinding above `ARENA_BASE_POS` — **medium**

**Evidence** (`src/allocators/arena.c:116-120`):

```116:120:src/allocators/arena.c
void arena_popto(Arena* arena, u64 pos)
{
    u64 size = pos < arena->pos ? arena->pos - pos: 0;
    arena_pop(arena, size);
}
```

**Fact:** No guard that `pos >= ARENA_BASE_POS`. Calling `arena_popto(arena, 0)` pops the entire used region including the `Arena` header bytes.

**Interaction:** Compounded by the broken `MIN` macro in `arena_pop`.

**Why a fix works:** Clamp `pos` to at least `ARENA_BASE_POS` before computing pop size.

---

### 7. Misleading / incorrect `MEMORY_LOG` format specifiers — **low**

**Evidence** (`src/allocators/arena.c:68,104`):

```68:68:src/allocators/arena.c
        MEMORY_LOG("Arena %p attempted to allocate to: %p bytes when only %p bytes are reserved", arena, new_pos, arena->reserved);
```

```104:104:src/allocators/arena.c
    MEMORY_LOG("Arena %p returned memory from %p - %p", arena, pos_aligned, arena->pos);
```

**Fact:** `%p` is used for `u64` byte offsets/counts. `mint_log` supports `%u` for integers (`.ai/knowledge/core-systems.md`). Debug output is misleading when `MEMORY_DEBUG` is enabled.

---

### 8. Zero-size allocation still advances bump pointer — **low**

**Evidence:** With `size == 0`, the code still computes `new_pos` and assigns `arena->pos = new_pos` (`src/allocators/arena.c:94`). For the buggy formula, a zero-size alloc can advance `pos` by `pos_aligned` (which may be `> arena->pos` when alignment padding is needed).

**Inference:** Violates common allocator expectation that `size == 0` is a no-op or returns a sentinel. No call sites use zero size today.

---

## Likely bugs / risks

| Risk | Evidence | Severity |
|------|----------|----------|
| **`mprotect` size/alignment requirements** | macOS `vm_commit` uses `mprotect(ptr, size, ...)` (`mac_virtual_memory.c:24-27`). Incremental commit size `new_commit_pos - commit_pos` may not be a page multiple due to broken rounding (`arena.c:75-76`). | Medium — commit failures return `NULL` from `arena_alloc`, but logic is fragile |
| **Integer overflow on `pos_aligned + size`** | No overflow check before comparing to `arena->reserved` | Low — requires huge `size` / `pos` |
| **Non-power-of-two `alignment`** | `ALIGN_UP` assumes power-of-two; `arena_alloc` does not validate `alignment` | Low — callers using `alignof(T)` are safe |
| **`arena_destroy(NULL)`** | No null guard (`arena.c:48-56`) | Low |
| **`generic_allocate(NULL, ...)`** | No null guard (`generic_allocator.c:8-10`) | Low |
| **`arena_generic_alloc` in header** | `static` function in `arena.h` (`arena.h:41-44`) — one copy per TU; safe for fn pointer use in same TU as `Generic_Allocator` init, but confusing if linker visibility expected | Low |
| **Duplicate `struct Generic_Allocator`** | Defined in header (`generic_allocator.h:16-19`) and `.c` (`generic_allocator.c:3-6`) | Low — layouts match today; drift risk |
| **`main.c` missing `arena_create` null check** | `src/client/main.c:15-21` — dereference on failure | Medium in production; Low in current smoke test |
| **Reserve size typo `1048` vs `1024`** | `main.c:15`: `1048 * 1048 * 1048` (~1.02 GiB) vs conventional `1024`/`GB(1)` | Low — intentional or typo; reserve still succeeds on dev machine |
| **Stale pointer after `arena_clear`** | `main.c:23-24` clears then reallocates into `idk` — pattern is OK because pointer is reassigned; using old `idk` after clear would be UB | Documentation risk for future callers |
| **No `vm_decommit` on clear** | `arena_clear` only rewinds bump pointer; committed pages stay resident | Not a bug — performance/memory tradeoff |

---

## Improvements (performance, clarity, API design)

### Performance

1. **Fix bump + commit tracking first** — correct `new_pos` and `commit_pos` updates avoid redundant `mprotect` calls and wasted address-space gaps from the current `arena->pos + pos_aligned` advance.
2. **Optional decommit on `arena_clear`** — expose a flag or `arena_clear_decommit` using `vm_decommit` (`virtual_memory.h:23`) to return physical pages to the OS for long-lived arenas with bursty allocation.
3. **Remove duplicate `ALIGN` macro** (`arena.c:17`) — use `ALIGN_UP` from `core/memory.h` to avoid divergent rounding behavior.

### Clarity

1. **Rename or delete `MIN` macro** — if a max helper is needed, name it `MAX`; otherwise use standard pattern or `<stdint.h>`-style helpers from `memory.h`.
2. **Document bump invariants in `arena.h`** — `pos >= ARENA_BASE_POS`, allocation range `[pos_aligned, pos_aligned + size)`, commit covers `[0, commit_pos)`.
3. **Unify include spacing** — mix of `#include"..."` and `#include "..."` across allocator files (noted in `.ai/knowledge/conventions.md`).
4. **Fix `MEMORY_LOG` formats** — use `%u` / `%llu` for `u64` counts per logger capabilities.

### API design

1. **`Generic_Allocator` lacks deallocation** — `free_fn` is commented out (`generic_allocator.h:11`). Arenas use pop/clear; freelist will need free. Consider a vtable-style pair `{ alloc, free }` or separate allocator kinds.
2. **Add `arena_get_pos` / `arena_push` / temporary allocation macros** — common arena pattern for scoped scratch:
   - `u64 mark = arena_get_pos(a);` … `arena_popto(a, mark);`
3. **Add `freelist_generic_alloc` bridge** — parallel to `arena_generic_alloc` when freelist is implemented.
4. **`freelist_free` / `freelist_clear` use `b8*`** (`freelist.h:13-15`) — almost certainly placeholder; should be `u8*` (or `void*`) for memory blocks. `freelist_clear(freelist, mem)` is ambiguous (per-block vs whole-allocator reset).
5. **Typed macros for freelist** — `frallocate` / `frallocate_n` matching arena/generic style.
6. **`allocate` macros assume non-null** — consider documenting that callers must check `generic_allocate` / `arena_alloc` for `NULL` (especially after commit failure).
7. **Use `GB(1)` in `main.c`** — replaces magic `1048 * 1048 * 1048` with documented size helpers.

---

## Missing implementations / stubs

| Item | Location | Status |
|------|----------|--------|
| `freelist_create` | `freelist.h:7`, no `.c` body | **Missing** |
| `freelist_destroy` | `freelist.h:9` | **Missing** |
| `freelist_alloc` | `freelist.h:11` — signature updated (uncommitted) to `(size, alignment, flags)` | **Missing** |
| `freelist_free` | `freelist.h:13` | **Missing** |
| `freelist_clear` | `freelist.h:15` | **Missing** |
| `Freelist` struct definition | opaque typedef only | **Missing** (should live in `freelist.c`) |
| `src/allocators/freelist.c` | includes only (`freelist.c:1-2`) | **Stub** |
| CMake `MintCore` source list | `CMakeLists.txt:9-10` lists `arena.c`, `generic_allocator.c` only | Freelist **not built** |
| `free_fn` / deallocate path | `generic_allocator.h:11` commented | **Not implemented** |
| Allocator unit / integration tests | none in repo | **Missing** — only `MintApp` manual smoke (`main.c`) |
| `vm_reserve` error propagation | `mac_virtual_memory.c` | **Missing** `MAP_FAILED` handling (affects arena) |

**Uncommitted WIP (git):** `freelist.h` adds `#include "core/memory.h"` and changes `freelist_alloc` from `(size, b8 zerod)` to `(size, u64 alignment, Mint_Allocation_Flags flags)` — API alignment with arena, still no implementation.

---

## Suggested refactor tasks (ordered, with rationale)

### Phase 1 — Correctness (blocking)

1. **Fix `arena_alloc` bump math** — `new_pos = pos_aligned + size`; bounds check uses `new_pos`. *Rationale:* Eliminates overlap and incorrect exhaustion detection; foundation for all other arena work. **Evidence:** `arena.c:62-64`.

2. **Fix `MIN` macro or replace usages** — correct `arena_pop` cap; remove from commit path or replace with `MAX` where intended. *Rationale:* Prevents metadata corruption on over-pop. **Evidence:** `arena.c:20,111`.

3. **Rewrite incremental commit block** — compute `need_end = pos_aligned + size`; if `need_end > commit_pos`, set `new_commit_pos = ALIGN_UP(need_end, commit_size)`, cap at `reserved`, `vm_commit` the delta, then `commit_pos = new_commit_pos`. *Rationale:* Matches documented design; satisfies page-granular commits. **Evidence:** `arena.c:73-92`, knowledge doc §Commit strategy.

4. **Fix `arallocate_n` macro** — call `arena_alloc`, not `generic_allocate`. *Rationale:* One-line fix removes latent UB from public header. **Evidence:** `arena.h:6`.

5. **Guard `arena_popto` at `ARENA_BASE_POS`** — clamp target position. *Rationale:* Protects inline `Arena` struct. **Evidence:** `arena.c:116-120`.

### Phase 2 — Robustness

6. **Handle `vm_reserve` / `MAP_FAILED` in platform or `arena_create`** — return `NULL` and avoid touching invalid memory. *Rationale:* Documented failure contract for `arena_create`. **Evidence:** `arena.c:28`, `mac_virtual_memory.c:9-18`.

7. **Add null checks** — `arena_destroy`, `generic_allocate`, and client code (`main.c`). *Rationale:* Fail fast with clear behavior.

8. **Validate `alignment` is power of two (debug assert or early return)** — *Rationale:* `ALIGN_UP` precondition.

### Phase 3 — Freelist + generic allocator

9. **Design `Freelist` struct and implement `freelist.c`** — likely VM-backed region + intrusive free list or segregated size classes; mirror arena’s commit strategy. *Rationale:* Roadmap item (`plan.txt`, `.ai/knowledge/roadmap-and-status.md`).

10. **Resolve `freelist_clear` / `freelist_free` signatures** — use `u8*`; decide whether `freelist_clear` resets entire allocator or is renamed to `freelist_reset`. *Rationale:* Current `b8*` and `(freelist, mem)` on clear look like placeholders.

11. **Add `freelist_generic_alloc` and optional `free_fn` to `Generic_Allocator`** — *Rationale:* Enables polymorphic containers/ECS noted in `generic_allocator.h` comments.

12. **Add `freelist.c` to `CMakeLists.txt` `MintCore` sources** — *Rationale:* Build integration once implementations exist.

### Phase 4 — Ergonomics and verification

13. **Remove duplicate `struct Generic_Allocator` from `.c`** — include header only. *Rationale:* Single definition; avoids drift.

14. **Consolidate `ALIGN` into `ALIGN_UP` from `memory.h`** in `arena.c`. *Rationale:* One alignment story.

15. **Add `arena_get_pos` + documented temp-alloc pattern** — *Rationale:* Common arena usage without raw offset math.

16. **Add allocator tests** (even a small C file or extended `MintApp` scenarios): multiple aligned allocs, overlap detection, pop/clear invariants, commit growth past first page, `arallocate_n`, failed reserve. *Rationale:* No automated coverage today; smoke test does not exercise bug paths.

17. **Update `.ai/knowledge/allocators.md` after fixes** — mark resolved issues, document freelist when landed. *Rationale:* Per `AGENTS.md` workflow.

---

## Client usage notes (`src/client/main.c`)

Current pattern (verified):

```15:27:src/client/main.c
    Arena* arena = arena_create(1048 * 1048 * 1048, vm_page_size()); 
    Generic_Allocator allocator = (Generic_Allocator){
        .ctx = (void*)(arena),
        .alloc = arena_generic_alloc
    };

    u64* idk = allocate(&allocator, u64, MINT_ALLOCATION_ZERO);
    *idk = 0b111111111111111111111111111111;
    arena_clear(arena);
    idk = allocate(&allocator, u64, MINT_ALLOCATION_NONE);
    mint_log("%u", *idk);
```

**Facts:**

- Correct use of `Generic_Allocator` + `arena_generic_alloc` + `allocate` macro.
- Does **not** use `arallocate`, `arallocate_n`, `arena_pop`, or direct `arena_alloc`.
- Demonstrates zero-fill flag, `arena_clear` reuse, and non-zeroed second alloc (reads prior contents if same slot — expected demo behavior).
- `arena_destroy` / `mint_logger_shutdown` cleanup is present.

**Gaps for a real client:**

- No error handling if `arena_create` or `allocate` returns `NULL`.
- Reserve size expression is non-idiomatic (`1048`³ vs `GB(1)`).
- No demonstration of bump pop, nested temp scopes, or multi-allocation stress that would expose arena bugs.

---

## Facts vs inferences

| Claim | Kind |
|-------|------|
| `new_pos = arena->pos + pos_aligned` omits `size` and double-counts cursor | **Fact** (source lines cited) |
| Overlapping allocations possible | **Inference** (arithmetically derived; not CI-tested) |
| `MIN` macro returns max | **Fact** |
| `commit_pos` stale after commit | **Fact** |
| `arallocate_n` UB if used | **Fact** (ABI/layout); **Inference** that it crashes (depends on `commit_size` bit pattern as fn ptr) |
| Smoke test passes | **Fact** (local run, exit 0) |
| Smoke test passes *because* single small allocs mask bump bug | **Inference** (consistent with trace) |
| `mprotect` may fail on non-page-aligned sizes | **Inference** (OS docs + commit math bugs) |
| `1048` is a typo for `1024` | **Inference** (not confirmed with author) |
| Freelist `b8*` is placeholder | **Inference** (inconsistent with `u8*` alloc return) |

---

## Related files (quick index)

| Path | Role |
|------|------|
| `src/allocators/arena.c` | Bump allocator implementation |
| `headers/external/allocators/arena.h` | Arena API, `arallocate*` macros, `arena_generic_alloc` |
| `src/allocators/generic_allocator.c` | `generic_allocate` dispatch |
| `headers/external/allocators/generic_allocator.h` | `Generic_Allocator`, `allocate*` macros |
| `src/allocators/freelist.c` | Empty stub |
| `headers/external/allocators/freelist.h` | Freelist API (WIP) |
| `src/client/main.c` | Only in-tree allocator consumer |
| `headers/external/core/memory.h` | `ALIGN_UP`, `Mint_Allocation_Flags`, `GB` |
| `headers/external/core/virtual_memory.h` | VM API used by arena |
| `src/platform/mac/mac_virtual_memory.c` | `mmap` / `mprotect` backend |
| `CMakeLists.txt` | `MintCore` allocator sources |
| `.ai/knowledge/allocators.md` | Prior documented issues (aligned with this report) |
