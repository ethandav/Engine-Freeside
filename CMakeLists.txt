cmake_minimum_required(VERSION 3.28)

project(Freeside LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake"
)

include(BuildConfigurations)
include(CompilerOptions)
include(Modules)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(Dependencies)
add_subdirectory(Engine)

include(CTest)

if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()