# Homemade unit tests (foundation). Link Core + Platform only — no graphics/window.

function(mint_add_unit_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE MintCore MintPlatform)
    target_include_directories(${name}
        PRIVATE
            ${CMAKE_SOURCE_DIR}/tests
            ${CMAKE_SOURCE_DIR}/include/internal
    )
    add_test(
        NAME ${name}
        COMMAND ${name}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    )
endfunction()

mint_add_unit_test(test_allocators      memory/test_allocators.c)
mint_add_unit_test(test_containers      data_structures/test_containers.c)
mint_add_unit_test(test_math            math/test_math.c)
mint_add_unit_test(test_platform        platform/test_platform.c)
mint_add_unit_test(test_path            util/test_path.c)
mint_add_unit_test(test_core            core/test_core.c)
mint_add_unit_test(test_file_center     file_center/test_file_center.c)
