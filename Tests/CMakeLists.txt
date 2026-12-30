include(FetchContent)

FetchContent_Declare(
    googletest
    SYSTEM
    EXCLUDE_FROM_ALL
    URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.zip
    URL_HASH SHA256=63b9c77751a5b8f492486005f67533fdc58682b67476fcb91650be5958d5195a
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "Build GoogleMock")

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
