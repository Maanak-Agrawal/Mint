cmake_minimum_required(VERSION 3.20)
project(Mint C)
set(CMAKE_C_STANDARD 17)

# -------------------------
# Core
# -------------------------
add_library(MintCore
    src/core/time.c
    src/core/logger.c
    src/core/memory_context.c
    src/core/window.c
    src/core/hash.c
    src/allocators/arena.c
    src/allocators/arena_list.c
    src/allocators/freelist.c
    src/allocators/generic_allocator.c
    src/data_structures/array.c
    src/data_structures/hashmap.c
)

target_include_directories(MintCore
    PUBLIC headers/external
    PRIVATE headers/internal
)

find_package(glfw3 CONFIG REQUIRED)
target_link_libraries(MintCore PUBLIC glfw)

#[[
    The idea with this is to have a list of all of the 'debug types'
    Say we need to debug the ECS.
    We add 'MINT_DEBUG_ECS'
    Say we need to debug the renderer
    We add 'MINT_DEBUG_RENDERER'
    etc.
    Now, this is going here for now. Once we expand beyond just core, itd go in the final linkage of Mint.
    Keep a list of flags in the list at all times. If it is not being used, comment it out.
    This keeps it low maintenance while still being efficient and useful.
]]
target_compile_definitions(MintCore PRIVATE
    # DEBUG
    # MEMORY_DEBUG
    DATA_STRUCTURE_DEBUG
    RENDER_DEBUG
)

# -------------------------
# Platform
# -------------------------
if (APPLE)
    set(PLATFORM_SRC
        src/platform/mac/mac_file.c
        src/platform/mac/mac_time.c
        src/platform/mac/mac_virtual_memory.c
    )

    find_library(COCOA Cocoa REQUIRED)
    find_library(OPENGL OpenGL REQUIRED)

elseif (WIN32)
    set(PLATFORM_SRC
        src/platform/windows/windows_file.c
        src/platform/windows/windows_time.c
    )

elseif (UNIX)
    set(PLATFORM_SRC
        src/platform/linux/linux_file.c
        src/platform/linux/linux_time.c
    )

endif()

add_library(MintPlatform
    ${PLATFORM_SRC}
)

if (APPLE)
    target_link_libraries(MintPlatform PRIVATE
        ${COCOA}
        ${OPENGL}
    )
endif()

target_include_directories(MintPlatform
    PUBLIC headers/external
    PRIVATE headers/internal
)

add_library(MintRenderer
    headers/internal/glad/glad.c
    src/renderer/vao.c
    src/renderer/vbo.c
    src/renderer/fbo.c
    src/renderer/texture.c
    src/renderer/graphics_program.c
    src/renderer/stb_image.c
)

target_include_directories(MintRenderer
    PUBLIC headers/external
    PRIVATE headers/internal
)

if (APPLE)
    target_link_libraries(MintRenderer PRIVATE ${OPENGL})
endif()

# -------------------------
# Engine meta target
# -------------------------
add_library(Mint INTERFACE)

target_link_libraries(Mint INTERFACE
    MintCore
    MintRenderer
    MintPlatform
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
