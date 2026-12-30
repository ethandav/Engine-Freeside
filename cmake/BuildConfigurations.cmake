include_guard(GLOBAL)

if(NOT WIN32 OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64"
   OR NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
   OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(MSVC|Clang)$"
   OR NOT CMAKE_C_COMPILER_ID STREQUAL CMAKE_CXX_COMPILER_ID)
    message(FATAL_ERROR "Use a Windows x64 preset with matching MSVC or clang-cl compilers.")
endif()

set(FS_CONFIGURATIONS Debug Development Profile Shipping)
if(FS_ENABLE_ASAN)
    set(FS_CONFIGURATIONS Development)
endif()

get_property(FS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(FS_MULTI_CONFIG)
    set(CMAKE_CONFIGURATION_TYPES "${FS_CONFIGURATIONS}" CACHE STRING
        "Available Freeside build configurations" FORCE)
elseif(NOT CMAKE_BUILD_TYPE IN_LIST FS_CONFIGURATIONS)
    message(FATAL_ERROR "Expected CMAKE_BUILD_TYPE to be one of: ${FS_CONFIGURATIONS}")
else()
    set(FS_CONFIGURATIONS "${CMAKE_BUILD_TYPE}")
endif()

# An initial configure without the compiler on PATH can leave empty toolchain
# defaults in the cache even after a successful compiler detection on retry.
if(NOT CMAKE_CXX_FLAGS_DEBUG OR NOT CMAKE_EXE_LINKER_FLAGS_DEBUG)
    message(FATAL_ERROR
        "Missing Windows compiler/linker defaults. Set up the x64 developer shell "
        "and reconfigure with cmake --fresh --preset <preset>.")
endif()

# Custom configurations have no built-in CMake defaults. Keep the CRT and
# NDEBUG consistent for all sources, including third-party libraries.
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT ProgramDatabase)
foreach(config IN ITEMS DEVELOPMENT PROFILE SHIPPING)
    foreach(language IN ITEMS C CXX)
        if(NOT CMAKE_${language}_FLAGS_${config})
            set(CMAKE_${language}_FLAGS_${config} "/O2 /Ob2 /DNDEBUG")
        endif()
    endforeach()
endforeach()

if("Profile" IN_LIST FS_CONFIGURATIONS OR "Shipping" IN_LIST FS_CONFIGURATIONS)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT FS_IPO_SUPPORTED OUTPUT FS_IPO_ERROR LANGUAGES CXX)
    if(NOT FS_IPO_SUPPORTED)
        message(FATAL_ERROR "Profile and Shipping require IPO support: ${FS_IPO_ERROR}")
    endif()
endif()

message(STATUS "Freeside: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}, ${CMAKE_GENERATOR}")
message(STATUS "Configurations: ${FS_CONFIGURATIONS}, ASan: ${FS_ENABLE_ASAN}")
