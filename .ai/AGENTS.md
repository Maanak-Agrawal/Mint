# Agent Instructions

This file defines **mandatory** agent workflow for the Mint repository.

## Override: documentation rules

General rule: *do not proactively create or edit markdown files.*

**Exception (required):** Maintaining `.ai/knowledge/` is part of normal task completion in this repo. You **must** read and update files under `.ai/knowledge/` as specified below. This exception applies **only** to `.ai/knowledge/` (and the index in `.ai/knowledge/README.md`). Do not create other `.md` or `README` files unless the user explicitly asks.

---

## Before you work (required)

1. **Read `.ai/knowledge/README.md`** — index of all knowledge docs.
2. **Open every doc relevant to your task** — use the routing table below.
3. **Verify against source** — knowledge docs drift. Treat them as orientation, not ground truth. Confirm claims against `CMakeLists.txt`, headers, and implementations.
4. **Check `plan.txt` and recent git history** — for roadmap and in-flight work not yet in the knowledge base.

Do not start implementation until steps 1–3 are done (skip step 4 only for pure questions with no code changes).

---

## After you work (required — do not skip)

Before you consider a task **done**, update `.ai/knowledge/` if **any** of the following is true:

| Trigger | Required action |
|---------|-----------------|
| Added, removed, or renamed a module, library, CMake target, or public API | Update the relevant domain doc + `roadmap-and-status.md` |
| Changed behavior that is documented (or should be documented) in knowledge | Update the relevant domain doc |
| Fixed or introduced a bug worth tracking | Update domain doc + `roadmap-and-status.md` known-issues section |
| Completed or started a roadmap / `plan.txt` item | Update `roadmap-and-status.md` feature checklist |
| Found stale or wrong information while reading knowledge | Correct it in the relevant file |
| Worked in a subsystem with **no** knowledge doc yet | **Create** a new doc (see [Adding a new knowledge file](#adding-a-new-knowledge-file)) |

### Completion checklist

Run this checklist before finishing. If any item applies and you have not updated the knowledge base, **the task is not complete**.

- [ ] Identified which knowledge file(s) apply to this task
- [ ] Updated factual content (APIs, modules, build targets, behavior, bugs)
- [ ] Updated `roadmap-and-status.md` — feature checklist, known bugs, and **Last reviewed** date
- [ ] Updated `.ai/knowledge/README.md` if a file was added, removed, or renamed
- [ ] Did **not** create markdown outside `.ai/knowledge/` unless the user asked

### When you may skip updates

Skip knowledge updates **only** when **all** of these are true:

- The change is cosmetic (formatting, comments, rename with no behavior/API/build impact)
- No knowledge doc describes the affected behavior
- The user explicitly said not to update the knowledge base

When in doubt, **update**.

---

## Which file to update

| If you changed… | Update |
|-----------------|--------|
| Repo layout, vision, high-level capabilities | `overview.md` |
| CMake targets, layers, dependencies, headers | `architecture.md` |
| Build scripts, runtime setup, CMake/shell | `build-and-dev.md` |
| Python `mint` CLI, debugger UI, `tooling/` | `tooling.md` |
| Types, logger, time, file I/O, path helpers (util/path), virtual memory, window core | `core-systems.md` |
| File Center / asset loading / Asset_Storage / image·shader·mesh·config load paths | `file-center.md` (Config API detail also in `core-systems.md`) |
| Arena, freelist, arena list, generic allocator | `allocators.md` |
| macOS/Linux/Windows platform code | `platform.md` |
| Naming, patterns, error handling | `conventions.md` |
| Feature status, bugs, next steps, active WIP | `roadmap-and-status.md` (always touch this on substantive tasks) |
| Graphics, GPU, pipelines, rendering | `graphics.md` (create if missing) |
| Arrays, hashmap, strings, containers | `data-structures.md` (create if missing) |
| Math types (vec, mat) | `math.md` (create if missing) |

`roadmap-and-status.md` should be updated on **every substantive task**, even if another doc carries the detail.

---

## Adding a new knowledge file

When a new subsystem has no doc yet:

1. Create `.ai/knowledge/<topic>.md` with: purpose, key paths, public API summary, known gaps, and links to related docs.
2. Add a row to the Contents table in `.ai/knowledge/README.md`.
3. Add a row to the routing table in this file (section above).
4. Update `overview.md` and `architecture.md` if the subsystem changes the repo map.

Keep new docs concise. Cite paths; do not paste large code blocks.

---

## Writing guidelines

- Human-readable: headings, tables, short paragraphs
- Accurate and specific — prefer facts over vague summaries
- Document known gaps and bugs when discovered
- Set **Last reviewed: `<Month> <Year>`** in `roadmap-and-status.md` whenever you update it
- Do not duplicate `refactor/` reports; knowledge docs are the living map, `refactor/` is point-in-time analysis

---

## Directory layout

```
.ai/
├── AGENTS.md          ← you are here (full workflow)
├── subagents/         ← custom Cursor subagents (must follow this file)
│   ├── README.md
│   ├── architecture-analysis.md
│   └── algorithm-analysis.md
└── knowledge/
    ├── README.md      ← index — update when files change
    ├── overview.md
    ├── architecture.md
    ├── build-and-dev.md
    ├── core-systems.md
    ├── file-center.md
    ├── allocators.md
    ├── data-structures.md
    ├── math.md
    ├── graphics.md
    ├── platform.md
    ├── tooling.md
    ├── roadmap-and-status.md
    └── conventions.md
```

Cursor also loads `.cursor/rules/mint-knowledge-base.mdc`, which restates the mandatory parts of this workflow.

**Note:** Root `AGENTS.md` and this entire `.ai/` directory are **gitignored**. They exist only on machines where they were created. Enforcement relies on the local Cursor rule + agents reading this file.
