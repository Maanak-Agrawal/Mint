cmake_minimum_required(VERSION 3.20)
project(Mint C)
set(CMAKE_C_STANDARD 17)

# Mint core
add_library(MintCore
    src/core/time.c
    src/core/logger.c
    src/core/memory_context.c
    src/core/window.c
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
)

# Mint platform layer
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
    external/glad/glad.c
)
target_link_libraries(MintPlatform
    PUBLIC glfw
    PRIVATE ${COCOA} ${OPENGL}
)

# Dont expose anything through platform.
target_include_directories(MintPlatform
    PRIVATE headers/external
    PRIVATE headers/internal
    PUBLIC external
)

# In the future, renderer, physics, etc. would have their own library.
#   ${COCOA}
#   ${OPENGL}

# Mint API libraries will go in here
#[[
target_link_libraries(Mint
    PUBLIC
    MintCore
)
#]]

# Mint internals will go in here
#[[
target_link_libraries(Mint
    PRIVATE
    MintPlatform
)
#]]

# Client code goes in here
#[[
add_library(MintGame
)
#]]

add_executable(MintApp
    src/client/main.c
)

target_link_libraries(MintApp
#    Mint
    MintPlatform
    MintCore
#   MintGame
)
