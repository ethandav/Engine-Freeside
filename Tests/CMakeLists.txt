include(FetchContent)

FetchContent_Declare(
    googletest
    SYSTEM
    URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

if(FS_ENABLE_ASAN)

    foreach(TEST_TARGET IN ITEMS
        gtest
        gtest_main
        gmock
        gmock_main
    )
        if(TARGET ${TEST_TARGET})
            fs_apply_asan(${TEST_TARGET})
        endif()
    endforeach()

endif()

include(Testing)

add_subdirectory(Engine)