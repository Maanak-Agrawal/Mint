# Mint

**A lightweight, foundational game development library written in C.**
**Links to previous iterations:**
- https://github.com/Maanak-Agrawal/Alydrin
- https://github.com/Maanak-Agrawal/Engine-python

## What is Mint?

Mint is a collection of foundational systems and utilities designed to simplify game development without imposing a rigid engine architecture.

Rather than providing a monolithic framework, Mint offers independent, composable subsystems that developers can use together or individually. Its focus is on explicit memory management, predictable behavior, and giving developers control over the underlying systems.

Mint aims to provide the infrastructure needed to build games while keeping implementation details accessible and abstractions minimal.

## Features

### Platform Support
- Cross-platform support for Windows, Linux, and macOS (macOS support has been untested in recent months).
- Unified interfaces for platform-specific functionality.
- File operations and filesystem interaction.
- High-resolution timing utilities.
- Threading and synchronization primitives.

### Logger
- Configurable logging levels: Trace, Debug, Info, Warning, and Error.
- Independent loggers for different subsystems.
- Timestamped log entries.
- Thread-safe logging.
- External JSON configuration for logging levels.

### Graphics
- 2D rendering infrastructure.
- Batched rendering to reduce draw-call overhead.
- Pipeline-based rendering architecture.
- Customizable rendering uniforms.
- Multithreaded CPU-side rendering submission.
- Persistent GPU buffer mapping on Windows and Linux.
- OpenGL backend.

### Input
- Keyboard input.
- Mouse input.
- Input state tracking.

### Custom Memory Management
- Custom allocator interfaces.
- Arena allocators for efficient bulk allocation.
- Freelist allocators for reusable allocations.
- Arena-backed dynamic arrays.
- Virtual memory reservation and commitment.
- Explicit allocation and deallocation.
- Allocation tracking and debugging utilities.

### Worker Pool
- Fixed-size worker pool.
- Asynchronous job submission.
- Priority-based job scheduling.
- Job synchronization and completion tracking.
- Support for distributing independent workloads across multiple threads.

### Entity Component System
- Sparse-set component storage.
- Efficient entity and component lookup.
- Dense component storage for cache-friendly iteration.
- Entity creation and destruction.
- Component registration and management.
- Flexible entity views for iterating over component combinations.

### Physics
- 2D collision detection.
- Collision resolution.
- Spatial hashing for broad-phase collision detection.
- Support for static, dynamic, and kinematic bodies.
- Rectangle and circle collision geometry.

---

## Project Status

Mint is actively developed, and its APIs and architecture are subject to change.

The library is currently a personal development project, with an emphasis on building and refining foundational game development systems.

## Attribution

If you use Mint in your project, attribution is appreciated!

Consider including a reference to Mint:
https://github.com/Maanak-Agrawal/Mint

## Usage

To use, create a git submodule:
`git submodule add https://Maanak-Agrawal/Mint <directory>`
Then, compile with `DMINT_BUILD_ENGINE=OFF` to disable the `main.c` that ships with Mint.

## Demonstrations

### Overview

![Mint Overview](docs/images/overview.png)

### Graphics

https://github.com/user-attachments/assets/edec701e-9a91-4f15-9b0b-6cde21fb5a44

### Physics

https://github.com/user-attachments/assets/f4366cd9-e29b-4e06-9d3a-8e92eb7fe698

https://github.com/user-attachments/assets/5b896315-f6dc-4af7-9ac5-2397a777b480
