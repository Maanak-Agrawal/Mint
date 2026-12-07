cmake_minimum_required(VERSION 3.20)
project(Mint C)
set(CMAKE_C_STANDARD 17)

# -------------------------
# Config 
# -------------------------
add_library(MintConfig INTERFACE)

# i dont actually think this is even used. Maybe in the logger macros? Im not sure, we should move this out into shell builds i think.
# ^^ this is being used in a few spots (hot reload, batch stuff, etc.)
# I need to work through the code, and move this into the actual building portion of Mint as opposed to hard coding it here.
target_compile_definitions(MintConfig INTERFACE
    DEBUG
)

add_subdirectory(include/internal/glfw)

# I need to work through the code, and move this into the actual building portion of Mint as opposed to hard coding it here.
# -------------------------
# Optional: ThreadSanitizer
# run via: TSAN_OPTIONS="log_path=$PWD/tsan.log suppressions=$PWD/tsan.supp" mint debug
# -------------------------
# add_compile_options(-fsanitize=thread -g -O1)
# add_link_options(-fsanitize=thread)

# -------------------------
# Platform
# -------------------------
if (APPLE)
    set(PLATFORM_SRC
        src/foundation/platform/posix/posix_file.c
        src/foundation/platform/posix/posix_time.c
        src/foundation/platform/posix/posix_thread.c
        src/foundation/platform/posix/posix_virtual_memory.c
    )

    find_library(COCOA Cocoa REQUIRED)
    find_library(OPENGL OpenGL REQUIRED)

elseif (WIN32)
    set(PLATFORM_SRC
        src/foundation/platform/windows/windows_file.c
        src/foundation/platform/windows/windows_time.c
        src/foundation/platform/windows/windows_virtual_memory.c
        src/foundation/platform/windows/windows_thread.c
    )

    set(WINDOWS_LIBS
        winmm
    )

elseif (UNIX)
    set(PLATFORM_SRC
        src/foundation/platform/posix/posix_file.c
        src/foundation/platform/posix/posix_time.c
        src/foundation/platform/posix/posix_thread.c
        src/foundation/platform/posix/posix_virtual_memory.c
    )


endif()

add_library(MintPlatform
    ${PLATFORM_SRC}
)

target_include_directories(MintPlatform
    PUBLIC
        include/external/foundation
        include/external
    PRIVATE include/internal
)

if (WIN32)
    target_link_libraries(MintPlatform PRIVATE
        ${WINDOWS_LIBS}
    )

elseif (APPLE)
    target_link_libraries(MintPlatform PRIVATE
        ${COCOA}
        ${OPENGL}
    )
endif()

target_link_libraries(MintPlatform PUBLIC MintConfig)

# -------------------------
# Core (foundation)
# -------------------------

add_library(MintCore
    src/foundation/core/time.c
    src/foundation/core/memory_context.c
    src/foundation/core/hash.c
    src/foundation/allocators/arena.c
    src/foundation/allocators/arena_list.c
    src/foundation/allocators/freelist.c
    src/foundation/allocators/generic_allocator.c
    src/foundation/data_structures/array.c
    src/foundation/data_structures/hashmap.c
    src/foundation/data_structures/string.c
    src/foundation/util/path.c

    # Logger
    src/foundation/core/logger.c

    # FC things
    include/internal/yyjson.c
    src/foundation/file_center/config.c
    src/foundation/file_center/asset_storage.c
    src/foundation/file_center/file_center.c
    src/foundation/file_center/internal/file_center_priv.c
    src/foundation/file_center/hotswap/hotswap.c

    src/foundation/file_center/parsers/fast_obj.c
    src/foundation/file_center/parsers/image.c

    src/foundation/file_center/loaders/file.c
    src/foundation/file_center/loaders/config.c
    src/foundation/file_center/loaders/image.c
    src/foundation/file_center/loaders/shader.c
    src/foundation/file_center/loaders/mesh.c

    # Worker Pool
    src/foundation/job/job.c
    src/foundation/job/worker_pool.c

    # 0 clue why this is here, but it is. Ill put timers here as well, just so it is easy to clean up later and makes sense.
    src/foundation/core/frame.c
    src/utils/timer.c
)

# Disk: include/external/foundation/{core,platform,...} and include/external/graphics/
# Includes skip those roots: #include"core/...", "platform/...", "graphics/..."
target_include_directories(MintCore
    PUBLIC
        include/external/foundation
        include/external
    PRIVATE include/internal
)

target_link_libraries(MintCore PUBLIC MintConfig MintPlatform)

if(UNIX)
    target_link_libraries(MintCore PUBLIC m)
endif()

add_library(MintECS
    src/ECS/entity_pool.c
    src/ECS/entity_registry.c
    src/ECS/view.c
)

target_include_directories(MintECS
    PUBLIC
        include/external/foundation
        include/external
    PRIVATE include/internal
)

target_link_libraries(MintECS PUBLIC MintConfig)

set(GRAPHICS_GPU_SOURCE
    src/graphics/pipeline/internal/normal_gpu_buffer.c
)
if (APPLE)
    set(GRAPHICS_GPU_SOURCE
        src/graphics/pipeline/internal/apple_gpu_buffer.c
    )
endif()

add_library(MintGraphics
    include/internal/glad/glad.c
    src/graphics/gpu/vao.c
    src/graphics/gpu/mut_vbo.c
    src/graphics/gpu/imut_vbo.c
    src/graphics/gpu/ebo.c
    src/graphics/gpu/fbo.c
    src/graphics/gpu/texture.c
    src/graphics/gpu/graphics_program.c

    src/graphics/cpu_storage/thread_storage.c
    src/graphics/cpu_storage/registry.c
    src/graphics/cpu_storage/batch.c

    src/graphics/pipeline/pipeline_spec.c
    ${GRAPHICS_GPU_SOURCE}
    src/graphics/pipeline/image/instance.c
    src/graphics/pipeline/image/pipeline.c
    src/graphics/pipeline/image/uniform.c

    src/graphics/pipeline/shape/instance.c
    src/graphics/pipeline/shape/pipeline.c
    src/graphics/pipeline/shape/uniform.c

    src/graphics/pipeline/line/instance.c
    src/graphics/pipeline/line/pipeline.c
    src/graphics/pipeline/line/uniform.c

    src/graphics/graphics.c
    src/graphics/camera.c

    # ecs specifics
    src/graphics/ecs/rectangle_system.c
    src/graphics/ecs/circle_system.c
)

target_include_directories(MintGraphics
    PUBLIC
        include/external/foundation
        include/external
    PRIVATE include/internal
)

target_link_libraries(MintGraphics PUBLIC 
    glfw
    MintConfig
    MintCore
)

if (APPLE)
    target_link_libraries(MintGraphics PRIVATE ${OPENGL})
endif()

add_library(MintAPI
    src/window/window.c
    src/input/event.c
    src/input/input.c
)

target_include_directories(MintAPI
    PUBLIC
        include/external/foundation
        include/external
    PRIVATE include/internal
)

target_link_libraries(MintAPI PUBLIC glfw)
target_link_libraries(MintAPI PUBLIC MintConfig)

add_library(MintPhysics
    src/physics/ecs/physics.c
    src/physics/ecs/force_system.c
    src/physics/ecs/movement_system.c
    src/physics/ecs/collision_system.c
    src/physics/ecs/collision_resolution_system.c
    src/physics/collision.c
    src/physics/raycast.c
)

target_include_directories(MintPhysics
    PUBLIC
        include/external/foundation
        include/external
    PRIVATE include/internal
)

target_link_libraries(MintAPI PUBLIC MintConfig)

# -------------------------
# Engine meta target
# -------------------------
add_library(Mint
    src/Mint/mint.c
)

target_include_directories(Mint
    PUBLIC
        include/external/foundation
        include/external
    PRIVATE
        include/internal
)

target_link_libraries(Mint PUBLIC
    MintCore
    MintECS
    MintGraphics
    MintAPI
    MintPhysics
)

# -------------------------
# App
# -------------------------
add_executable(MintApp
    src/client/main.c
)

target_link_libraries(MintApp
    PRIVATE Mint
)

target_include_directories(MintApp
    PRIVATE include/internal
)

# -------------------------
# Unit tests (foundation)
# -------------------------
enable_testing()
add_subdirectory(tests)
