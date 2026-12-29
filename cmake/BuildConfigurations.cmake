include_guard(GLOBAL)

include(CheckIPOSupported)

check_ipo_supported(
    RESULT FS_IPO_SUPPORTED
    OUTPUT FS_IPO_ERROR
    LANGUAGES CXX
)

if(NOT FS_IPO_SUPPORTED)
    message(FATAL_ERROR
        "Freeside requires IPO support: ${FS_IPO_ERROR}"
    )
endif()

set(FS_CONFIGURATIONS
    Debug
    Development
    Profile
    Shipping
)

if(FS_ENABLE_ASAN)
    set(FS_CONFIGURATIONS Development)
endif()

get_property(FS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)

if(FS_MULTI_CONFIG)
    set(CMAKE_CONFIGURATION_TYPES
        "${FS_CONFIGURATIONS}"
        CACHE STRING
        "Available Freeside build configurations"
        FORCE
    )
endif()

foreach(CONFIG IN ITEMS DEVELOPMENT PROFILE SHIPPING)

    set(CMAKE_CXX_FLAGS_${CONFIG}
        "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}"
    )

    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        string(REPLACE "/Ob1" "/Ob2"
            CMAKE_CXX_FLAGS_${CONFIG}
            "${CMAKE_CXX_FLAGS_${CONFIG}}"
        )
    endif()

    set(CMAKE_EXE_LINKER_FLAGS_${CONFIG}
        "${CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO}"
    )

    set(CMAKE_SHARED_LINKER_FLAGS_${CONFIG}
        "${CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO}"
    )

    set(CMAKE_STATIC_LINKER_FLAGS_${CONFIG}
        "${CMAKE_STATIC_LINKER_FLAGS_RELWITHDEBINFO}"
    )

endforeach()

if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")

    foreach(CONFIG IN ITEMS PROFILE SHIPPING)

        set(CMAKE_EXE_LINKER_FLAGS_${CONFIG}
            "/DEBUG:FULL /INCREMENTAL:NO /OPT:REF /OPT:ICF"
        )

        set(CMAKE_SHARED_LINKER_FLAGS_${CONFIG}
            "/DEBUG:FULL /INCREMENTAL:NO /OPT:REF /OPT:ICF"
        )

    endforeach()

endif()

if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT ProgramDatabase)
endif()

message(STATUS "----------------------------------------")
message(STATUS "Freeside build configuration")
message(STATUS "Generator: ${CMAKE_GENERATOR}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "Compiler version: ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Multi-config: ${FS_MULTI_CONFIG}")

if(FS_MULTI_CONFIG)
    message(STATUS "Configurations: ${CMAKE_CONFIGURATION_TYPES}")
else()
    message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
endif()

message(STATUS "Debug flags: ${CMAKE_CXX_FLAGS_DEBUG}")
message(STATUS "Development flags: ${CMAKE_CXX_FLAGS_DEVELOPMENT}")
message(STATUS "Profile flags: ${CMAKE_CXX_FLAGS_PROFILE}")
message(STATUS "Shipping flags: ${CMAKE_CXX_FLAGS_SHIPPING}")
message(STATUS "AddressSanitizer: ${FS_ENABLE_ASAN}")
message(STATUS "----------------------------------------")