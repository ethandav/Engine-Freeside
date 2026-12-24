file(GLOB_RECURSE FS_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Public/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.cpp")

add_library(FS_CORE STATIC ${FS_CORE_SOURCES})

fs_apply_compiler_options(FS_CORE)

target_compile_definitions(FS_CORE PUBLIC
    FS_BUILD_DEBUG=$<CONFIG:Debug>
    FS_BUILD_DEVELOPMENT=$<CONFIG:Development>
    FS_BUILD_PROFILE=$<CONFIG:Profile>
    FS_BUILD_SHIPPING=$<CONFIG:Shipping>
)

target_include_directories(FS_CORE
    PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/Public"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Private")

if(WIN32)
    target_compile_definitions(FS_CORE PUBLIC
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
endif()