# Tooling (Mint CLI + debugger)

**Last reviewed:** July 18, 2026 (build / integration / tooling architecture analysis)  
**Verified against:** `mint`, `tooling/`, `shell/dbuild.sh`, `shell/run.sh`, `shell/clean.sh`

Python tooling beside the C engine: a small `mint` CLI and a pygame debugger UI. Engine smoke tests should prefer **`mint debug --mintonly`** (builds + runs `MintApp` without the log viewer). Note APP-1: current `MintApp` aborts after the first frame.

---

## Entry point

| Path | Role |
|------|------|
| `mint` (repo root) | Bash wrapper: resolves repo root (follows symlinks), sets `PYTHONPATH`, runs `.venv/bin/python -m tooling "$@"` |
| `tooling/__main__.py` | Module entry → `tooling.main.main(argv[1:])` |
| `tooling/main.py` | Command dispatch (`debug`, `help`) |

Typical invocation (from **repo root**, with `.venv` present):

```bash
./mint help
./mint debug --mintonly          # preferred engine smoke path
./mint debug --mintonly --clean  # clean.sh then debug build + run
./mint debug --debuggeronly      # pygame UI only (exits immediately today)
./mint debug                     # build+run Mint, then start debugger UI (also exits immediately)
```

A symlink of `mint` elsewhere still finds the repo via the wrapper’s symlink resolution.

**Requires:** local `.venv/` with Python deps (at least **pygame** for the debugger UI). `.venv/` is gitignored — create/activate per machine. There is **no** `pyproject.toml`, `requirements.txt`, or locked deps in tree. `--mintonly` only needs the venv to launch the CLI; it shells out to `shell/*.sh` for the C binary.

---

## Layout

```
tooling/
├── __init__.py
├── __main__.py          # python -m tooling
├── main.py              # mint <command> dispatch
├── base/                # shared helpers
│   ├── input.py         # pygame input + config.json key/mouse maps
│   ├── window.py
│   ├── ui.py
│   ├── jsonio.py        # JSON load helpers
│   ├── fio.py           # file open + recurse_search
│   └── vfx/             # particle effects for debugger UI
└── debugger/
    ├── debugger.py      # debug command + Program UI + run_mint()
    ├── config.json      # window fps + input bindings
    └── log.py           # Log file handle wrapper for viewer
```

---

## Commands

### `mint help`

Lists registered commands and `--flag` docs from each command’s flag map.

### `mint debug`

Implemented in `tooling/debugger/debugger.py` → `debug(args)`.

| Flag | Behavior |
|------|----------|
| *(none)* | `run_mint()` then start pygame `Program` (log viewer). |
| `--mintonly` | **Engine only:** optional `--clean`, then `run_mint()`. No pygame UI. |
| `--debuggeronly` | Pygame UI only; does not build/run Mint. |
| `--clean` | **Only honored in the `--mintonly` branch** — runs `shell/clean.sh` before build. Ignored for default / `--debuggeronly` paths. |
| `--logf` | Extra log folders (default always includes `data/logs`). |
| `--logs` | Log file names (relative) to attach in the viewer. |
| `--severity` | Documented in flag map; viewer unfinished — not applied meaningfully. |

`run_mint()`:

1. `subprocess.run(["shell/dbuild.sh"])` — blocking debug build (also **deletes `build/release`**)  
2. `subprocess.Popen(["shell/run.sh"])` — **fire-and-forget**; does not wait for `MintApp` exit or check return code

Same CWD requirements as direct shell use: run from repo root; `mkdir -p data/logs` before logger bootload.

### Debugger UI status (WIP)

Comment in `debugger.py` notes the pygame path is parked. `Program.run()` calls `exit_program()` **immediately**, so default / `--debuggeronly` UI exits at once. **`--mintonly` is the only useful CLI path for engine work.**

Dead code behind the early exit still has defects (will matter when UI is re-enabled):

| Defect | Evidence |
|--------|----------|
| `recurse_search` truthiness bug | `fio.py` returns `Path.rglob(...)` generator; `bool(generator)` is **always True**, so missing logs are treated as found; `Log(...)` then fails on open |
| Missing `import math` | `debugger.py` uses `math.pi` in particle spawn path |
| Hand-rolled flag parse | Values before any `--flag` → `cur_flag is None` → `AttributeError` on `.append` |
| No `pygame.init()` | Display setup may be fragile depending on pygame version |

---

## Relation to `shell/`

| Script | Used by tooling? | Role |
|--------|------------------|------|
| `shell/dbuild.sh` | Yes (`run_mint`) | Debug CMake/Ninja build; wipes release |
| `shell/run.sh` | Yes (`run_mint`) | Prefer `build/debug/MintApp` |
| `shell/clean.sh` | Yes (`--clean` + `--mintonly` only) | Removes one build tree if binary present |
| `shell/build.sh` | No | Release build (manual) |
| `shell/test.sh` | No | CTest — call directly |

Agents may still call `shell/dbuild.sh` + `shell/run.sh` directly; `mint debug --mintonly` is the same pipeline with CLI packaging.

---

## Maturity assessment

| Area | Status | Notes |
|------|--------|-------|
| `mint` wrapper / dispatch | ✅ Usable | `help` + `debug` only |
| `--mintonly` engine path | ⚠️ Usable for build+launch | Subject to APP-1 abort; Popen does not surface exit status |
| Debugger UI | ❌ Non-functional | Immediate `exit_program()` |
| `mint compile` | ❌ Missing | Listed in `plan.txt` Improvements |
| Dep packaging | ❌ Missing | No pyproject / requirements |
| CI integration | ❌ Missing | CLI never exercised in automation |

---

## Gaps / known issues

| ID | Item | Notes |
|----|------|-------|
| CLI-1 | Debugger UI early-exit | `Program.run()` exits immediately |
| CLI-2 | `recurse_search` always “finds” | Generator truthiness; will mis-handle missing logs |
| CLI-3 | `--clean` only with `--mintonly` | Easy to assume it applies to all `debug` modes |
| CLI-4 | `Popen` without wait/check | CLI can return 0 while MintApp crashes (APP-1) |
| CLI-5 | No locked Python deps | pygame expected but undocumented in-repo |
| CLI-6 | Flag parser fragile | No argparse; ordering assumptions |
| CLI-7 | `mint compile` | Planned; not implemented |

---

## Related docs

- [build-and-dev.md](./build-and-dev.md) — CMake, shell scripts, runtime dirs  
- [architecture.md](./architecture.md) — MintApp init order, APP-1  
- [roadmap-and-status.md](./roadmap-and-status.md) — CLI checklist + known issues  
- `plan.txt` — CLI / `mint debug` / `mint compile` intent  
