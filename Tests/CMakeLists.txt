include(FetchContent)

FetchContent_Declare(
    googletest
    SYSTEM
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}/Tests/bin")

include(GoogleTest)

add_subdirectory(Engine)