# Core Systems — Refactor Analysis

Analysis of `src/core/logger.c`, `src/core/time.c`, and headers `core/logger.h`, `core/time.h`, `core/types.h`, `core/memory.h`. Cross-checked against `src/platform/mac/mac_time.c`, `src/client/main.c`, `src/allocators/arena.c`, and `.ai/knowledge/core-systems.md`. **No source was modified.**

---

## Summary

The core logger and time modules are small and functional for the current macOS test client, but the custom `mint_log` formatter has several **confirmed undefined-behavior bugs** (most critically an infinite loop in `float_str`, uninitialized `length` on unknown/trailing `%`, and `va_arg` type mismatches at call sites). Buffer sizes are unchecked end-to-end. `time.c` and `logger.c` form a **compile-time module cycle** (`time.c` → `logger.h`, `logger.c` → `time.h`) that is safe today only because init order is manually correct in `main.c`.

Three time APIs are **declared in `time.h` but have no implementation** anywhere in the tree (`time_frequency`, `time_from_seconds`, `time_from_ms`). Header comments in `time.h` contradict actual clock semantics and will mislead callers.

Priority fixes: `float_str` loop, harden `mint_log` format parsing (default branch, bounds checks, `%%`), fix `%p` call sites / `va_arg` types, implement or remove stub time APIs, break the logger↔time coupling for init logging.

---

## Confirmed bugs (severity, evidence)

### Critical — `float_str` infinite loop (`u8` underflow)

**Severity:** Critical (hang on any `%f` log line)

**Evidence:** `src/core/logger.c` lines 84–88:

```c
for (u8 i = 5; i >= 0; i--)
{
    temp[i] = (char)('0'+(decimal%10));
    decimal /= 10;
}
```

`i` is `u8`. When `i` reaches `0`, `i--` wraps to `255`. The condition `i >= 0` is **always true** for unsigned types, so the loop never terminates. Any `mint_log` call with `%f` (or `MEMORY_LOG` with `%f` when `DEBUG`/`MEMORY_DEBUG` is enabled) hangs the process.

**Note:** No current call site uses `%f`, but the specifier is documented and implemented in the switch — the bug is latent until first float log.

---

### High — `mint_log` uses uninitialized `length` on unknown or trailing `%`

**Severity:** High (undefined behavior)

**Evidence:** `src/core/logger.c` lines 212–237. The `switch (*format)` has cases only for `i`, `u`, `f`, `p`, `h`. There is **no `default`**. The local `length` is declared at line 196 but only assigned inside matching cases.

Triggers:

| Format pattern | What happens |
|----------------|--------------|
| Trailing `%` (e.g. `"error%"`) | After `format++`, `*format == '\0'` — no case matches; `length` unread |
| `%%` | Second `%` — no case matches |
| Unsupported specifiers (`%s`, `%x`, `%d`, etc.) | No case matches |

After a non-matching case, lines 233–237 copy `length` bytes from `temp` using an **uninitialized** `length` — classic UB.

Additionally, for a **trailing `%`**: after the failed switch, line 251 executes `format++`, advancing the pointer **past the terminating `'\0'`**. The next `while (*format)` iteration reads beyond the string — also UB.

---

### High — `va_arg` type mismatch for `%p` at call sites

**Severity:** High (undefined behavior per C variadic rules, even when it “appears to work” on LP64)

**Evidence:** `mint_log` requires `va_arg(args, u64)` for `%p`/`%h` (`logger.c` lines 226–228). `arena.c` passes **pointer-typed** expressions:

```c
MEMORY_LOG("Arena %p\n\tReserved %u bytes\n\tCommitting %u bytes", arena, reserve_size, commit_size);
MEMORY_LOG("Arena %p allocating %u bytes with flags %u", arena, size, flags);
MEMORY_LOG("... %p bytes when only %p bytes are reserved", arena, new_pos, arena->reserved);
MEMORY_LOG("Arena %p returned memory from %p - %p", arena, pos_aligned, arena->pos);
```

C requires the type in `va_arg` to match the argument type (after default promotions). Pointers are not promoted to integers; `va_arg(args, u64)` when the argument is `Arena*`, `u8*`, or `u64` used with `%p` is UB. On 64-bit macOS this may accidentally produce plausible hex output, but it is not reliable or portable.

**Semantic bug (same call sites):** `%p` is used for `new_pos` and `arena->reserved` (byte counts, `u64`) and for `pos_aligned` (offset, not an address). Output will be 16-digit hex, not a human-readable byte count.

---

### Medium — `mint_log` output buffer has no overflow protection

**Severity:** Medium (stack buffer overflow on long format strings or many expansions)

**Evidence:** `logger.c` line 193: `char buffer[4096<<2]` (16 KiB). `cur` accumulates with no upper-bound check before writes (lines 199–255). Literal characters, 6-tab `\t` expansion, and formatted fields all increment `cur` blindly. A long user format string or many wide fields (`hex_str` = 18 chars, `float_str` up to ~28 chars, `int_str` up to 21) can exceed 16384 bytes.

The internal `temp[32]` is adequate for individual numeric conversions (max `u64` decimal ≈ 20 digits + sign), but `date_str` writes into the main buffer with no size parameter and no cap.

---

### Medium — `date_str` has no output bounds; pathological `Mint_Date_Time` can overflow caller buffer

**Severity:** Medium (when fed bad data)

**Evidence:** `date_str` (`logger.c` lines 138–187) accepts `Mint_Date_Time` with `i32` fields but casts them to `u64` for `uint_str`. Negative components (e.g. `year = -1`) become huge unsigned values and produce very long decimal strings. `time_to_date` on macOS returns sane `tm` values today, but `date_str` itself is unsafe as a general API.

---

### Medium — Logger init failure is silent

**Severity:** Medium (logs lost with no indication)

**Evidence:** `mint_logger_init` (`logger.c` lines 10–14) calls `file_open("data/logs/mint.log", FILE_READ_WRITE)` but never checks `g_mint_log.valid`. On failure (missing `data/logs/` parent directory, permissions, etc.), `file_truncate` no-ops (`mac_file.c` lines 85–89) and `file_write` returns 0 (`mac_file.c` lines 69–73). `mint_log` still builds the full line in memory and appears to succeed.

---

### Low — `float_str` mishandles NaN/Inf and very large magnitudes

**Severity:** Low (latent until `%f` is used)

**Evidence:** `float_str` (`logger.c` lines 62–96):

- `(u64)(val)` on NaN/Inf is undefined behavior in C.
- Values ≥ 2⁶⁴ truncate the whole part silently.
- `-0.0` does not print a leading `-` (`val < 0.0` is false for negative zero).

---

### Low — `mint_now()` before `mint_time_init()` returns wrong baseline

**Severity:** Low

**Evidence:** `g_start_time` is statically zero-initialized (`time.c` line 4). If `mint_now()` is called before `mint_time_init()`, it returns `time_now() - 0` (full monotonic clock value), not elapsed time since program start. No guard or assertion exists.

---

## Likely bugs / risks

### Init order coupling (logger ↔ time)

**Risk:** `time.c` includes `logger.h` and calls `mint_log("Initialized Time")` in `mint_time_init()`. `logger.c` includes `time.h` and calls `time_to_date(time_now_wall())` on every log line. This creates a **bidirectional module dependency** at the `.c` level.

Current `main.c` order is correct:

```c
mint_logger_init();  // must be first — opens log file
mint_time_init();    // logs via mint_log
```

If a future client reverses the order or calls `mint_time_init` first, logs are silently dropped (uninitialized/zero `g_mint_log`). If `mint_log` is called before `mint_logger_init`, same silent drop.

`mint_logger_init` itself calls `mint_log` (line 14) — this works only because `g_mint_log` was just assigned; it does not depend on `mint_time_init`.

---

### Circular include graph (headers are clean; objects are not)

| Unit | Includes |
|------|----------|
| `logger.c` | `time.h`, `file.h`, `logger.h` |
| `time.c` | `time.h`, `logger.h` |
| `file.h` | `time.h` (for `Mint_Time` in `File_Info`) |

No header cycle exists (`logger.h` does not include `time.h`), but **MintCore links both `.o` files** with mutual knowledge. Refactors that add static constructors or init sections could surface ordering issues.

---

### `time.h` documentation contradicts implementation

| Claim in header | Actual behavior |
|-----------------|-----------------|
| “Mint_Time represents nanoseconds since Unix epoch” (`time.h` lines 4–8) | Only true for `time_now_wall()` and wall-derived values. `time_now()` is `CLOCK_MONOTONIC`; `mint_now()` is elapsed monotonic ns. |
| `time_now()` comment: “real world time (monotonic)” (`time.h` line 24) | Self-contradictory — monotonic is not wall/real-world time. |
| `time_from_ms` comment: “milliseconds (Mint_Time)” (`time.h` line 64) | Parameter is `f64 ms` (milliseconds as input); return is `Mint_Time` (nanoseconds). Comment is garbled. |

Misleading docs increase the chance of passing monotonic values to `time_to_date` (used in `mint_log` with wall clock — correct today).

---

### `time_to_date` platform assumptions

**Evidence:** `mac_time.c` lines 25–38 casts `wall_time / 1e9` to `time_t`. On platforms where `time_t` is 32-bit, times beyond 2038 overflow. macOS 64-bit is fine. No validation that input is actually wall-clock nanoseconds.

---

### `hex_str` output case mismatch with knowledge doc

**Evidence:** `logger.c` digit table uses `'A'–'F'` (uppercase). `.ai/knowledge/core-systems.md` documents lowercase hex. Not a functional bug, but call sites and tests may assume wrong casing.

---

### `MEMORY_LOG` / `mint_log` format coverage vs allocator needs

Arena logging uses `\n` and `\t` in format strings. `\t` expands to 6 spaces (by design). `\n` is copied as a literal character (single newline) — works. No `%s` for names/paths. Any future `%s` or `%%` hits the uninitialized-`length` bug.

---

### Unused include

`logger.c` line 2: `#include <string.h>` — not referenced in the file.

---

### Non-macOS build references missing platform files

`CMakeLists.txt` lists `windows_time.c` / `linux_time.c` that do not exist in the repo. Out of scope for this file’s logic, but time APIs are macOS-only in practice.

---

## Improvements

### `mint_log` hardening

1. Add `default` branch: log literal `%` + char, or skip and assert in debug; never read uninitialized `length`.
2. Support `%%` → single `%` without touching `va_list`.
3. Track `cur` against `sizeof(buffer) - 1`; truncate or assert on overflow.
4. Consider `%s` with `const char*` (high value for file paths, allocator tags).
5. Validate `g_mint_log.valid` before `file_write`; optional stderr fallback or debug break.
6. Document supported specifiers in `logger.h` (currently only in knowledge doc).

### String helpers

1. **Fix `float_str` loop** — use `i32`/`int` for index, or unroll 6 iterations, or `for (u8 i = 0; i < 6; i++)` with computed digit index.
2. Pass `buffer_size` into `uint_str` / `int_str` / `float_str` / `hex_str` / `date_str`, or centralize into one bounded formatter.
3. `date_str`: zero-pad month/day/hour/minute/second to 2 digits for stable, sortable timestamps (`[2025/06/05 09:03:02]`).
4. `hex_str`: consider `uintptr_t` / `void*` overload at call boundary instead of forcing `u64` for pointers.
5. Either export helpers in a private header for testing, or keep static and test via `mint_log` integration.

### Time API

1. Implement `time_frequency()` — on POSIX, return `1000000000` (1 ns resolution).
2. Implement `time_from_seconds` / `time_from_ms` — e.g. `(Mint_Time)(s * 1e9)` with documented `f64` precision limits.
3. Add `time_from_ns` / `time_elapsed` helpers if the API grows.
4. Fix `time.h` comments to distinguish **monotonic**, **wall**, and **elapsed** clocks.
5. `mint_time_init`: consider logging via a “raw” path that does not depend on logger, or invert dependency (logger init last).
6. Assert or document that `time_to_date` requires wall nanoseconds from `time_now_wall()`.

### Init and dependencies

1. Single `mint_core_init()` that enforces order: platform → logger → time (or time baseline before logger if init messages must not use `mint_log`).
2. Break `time.c` → `logger.h` edge: remove `mint_log` from `mint_time_init`, or use a function pointer / weak hook registered by logger.
3. Ensure `data/logs/` exists before `file_open` (mkdir in init or build step).

### Types and memory headers

1. `types.h` is minimal and correct; no bugs found.
2. `memory.h` requires prior `types.h` include — document in a one-line comment at top (already partially stated).
3. Consider `static_assert` for `sizeof(u64) == 8` in a central compile-time check module.

---

## API gaps (declared but unimplemented)

Verified with repo-wide search — symbols appear **only** in `headers/external/core/time.h`, with **no** `.c` definition:

| Function | Declared | Intended role (from header/knowledge) | Impact if called |
|----------|----------|--------------------------------------|------------------|
| `time_frequency()` | `time.h:41` | Ticks per second / timer resolution | **Linker error** |
| `time_from_seconds(f64 s)` | `time.h:61` | Seconds → nanoseconds | **Linker error** |
| `time_from_ms(f64 ms)` | `time.h:67` | Milliseconds → nanoseconds | **Linker error** |

All other declared time APIs are implemented:

| API | Location |
|-----|----------|
| `mint_time_init`, `mint_now`, `time_to_s`, `time_to_ms` | `src/core/time.c` |
| `time_now`, `time_now_wall`, `time_to_date` | `src/platform/mac/mac_time.c` |

Logger API in `logger.h` is fully implemented in `logger.c`. No missing logger symbols.

Internal string helpers (`uint_str`, `int_str`, `float_str`, `hex_str`, `date_str`) are **not declared in any header** — they are private to `logger.c` but lack `static`, so they currently have **external linkage** and could collide with future symbols. Marking them `static` would be an improvement.

---

## Suggested refactor tasks

Ordered by impact and dependency. Each task is independently shippable where noted.

| # | Task | Priority | Notes |
|---|------|----------|-------|
| 1 | Fix `float_str` decimal loop (`u8` → signed index or fixed 6-iteration unroll) | P0 | Unblocks any `%f` usage |
| 2 | Add `default` case in `mint_log` switch; handle `%%`; do not advance past `'\0'` on bare `%` | P0 | Eliminates UB on format parse |
| 3 | Add buffer bounds checking in `mint_log` and `date_str` | P0 | Prevents stack corruption |
| 4 | Fix arena `MEMORY_LOG` call sites: cast pointers to `(u64)(uintptr_t)` **and** change `mint_log` to `va_arg(args, uintptr_t)` or add `%z` for integers vs `%p` for pointers | P0 | Fixes UB + misleading byte-count output |
| 5 | Implement or `#if 0` / remove `time_frequency`, `time_from_seconds`, `time_from_ms` | P1 | Align header with linker reality |
| 6 | Correct `time.h` clock semantics comments | P1 | Prevents API misuse |
| 7 | Check `g_mint_log.valid` in `mint_log`; create `data/logs` in `mint_logger_init` | P1 | Operational reliability |
| 8 | Break `time.c` ↔ `logger.c` cycle (remove log from `mint_time_init` or deferred init callback) | P2 | Cleaner layering |
| 9 | Mark string helpers `static`; optionally move to `logger_format.c` | P2 | Encapsulation |
| 10 | `date_str` zero-padding + max buffer size | P2 | Log sortability and safety |
| 11 | Add `mint_core_init()` / `mint_core_shutdown()` wrapping ordered inits | P2 | Single entry point for clients |
| 12 | Document `mint_log` specifiers in `logger.h`; align hex case with docs | P3 | DX |
| 13 | Remove unused `#include <string.h>` from `logger.c` | P3 | Hygiene |

### Suggested test matrix (manual or automated)

1. `mint_log("x=%f", 1.5)` — must not hang; expect `x=1.500000`.
2. `mint_log("trailing%")`, `mint_log("pct%%end")`, `mint_log("bad%s", (char*)0)` — must not crash (after fixes).
3. `mint_log("%p", (u64)(uintptr_t)ptr)` with real pointers from arena — compare to known address.
4. Fill format string > 16 KiB — bounded behavior.
5. `time_from_seconds(1.0)` → `1000000000` once implemented.
6. Init order fuzz: logger-only, time-before-logger — document or assert expected behavior.

---

*Generated by core-systems analysis agent. Verify against current source before implementing fixes.*
