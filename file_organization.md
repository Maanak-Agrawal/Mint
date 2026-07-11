
---

# Mint Project Structure

## Headers & Source

`headers/` contains declarations only.

`src/` contains implementations only.

The directory hierarchy should mirror between `headers/` and `src` whenever practical.

---

## Public vs Internal

`headers/external/` contains the public API exposed by Mint.

`headers/internal/` contains implementation details that are not intended to be used outside their owning subsystem.

Move files into `internal` when hiding them improves encapsulation without hurting development. Do not force encapsulation early.

---

## Foundation

`foundation/` is not a subsystem.

It contains code that exists to support every other part of the engine (core utilities, platform abstraction, allocators, containers, math, etc.).

Foundation should never depend on engine subsystems, and nothing in Foundation should require hot reloading.

---

## Engine Subsystems

Directories directly under `src/` (outside Foundation) represent engine subsystems.

Examples:

```text
graphics/
ecs/
physics/
input/
audio/
networking/
file_center/
```

Each subsystem owns a single responsibility and should remain as self-contained as possible.

---

## Large Subsystems

Subsystems may be partitioned internally when it improves organization.

There is no required layout—organize around the problem domain rather than forcing every subsystem into the same structure.

If a subsystem naturally develops smaller systems, split it. If it doesn't, don't.

---

## Navigation

Optimize the directory structure for development.

A developer should generally be able to reach any implementation file within 2–3 folder jumps.

Avoid deep hierarchies unless they provide clear organizational value.

---

## Includes

Foundation headers should be short to include.

```cpp
#include <core/logger.h>
#include <memory/arena.h>
#include <math/vec2.h>
```

Subsystems should live under their own namespace.

```cpp
#include <graphics/graphics.h>
#include <file_center/path.h>
#include <ecs/entity.h>
```

Avoid introducing unnecessary include prefixes solely for organizational purposes.

---

## Growth

Prefer creating new subsystems over creating new architectural layers.

When a feature becomes large, organize *inside* that subsystem instead of introducing additional top-level abstractions.

Architecture should emerge naturally from the engine, not be designed years in advance.

---

> **Organize code by where a developer would instinctively look for it, not by creating the most theoretically correct hierarchy.**
