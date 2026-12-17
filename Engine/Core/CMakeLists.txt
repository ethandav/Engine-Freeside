file(GLOB_RECURSE FS_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Public/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.cpp")

add_library(FS_CORE STATIC ${FS_CORE_SOURCES})

target_include_directories(FS_CORE
    PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/Public"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Private")

add_subdirectory(Public/Windows)