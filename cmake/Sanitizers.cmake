include_guard(GLOBAL)

if(NOT FS_ENABLE_ASAN)
    return()
endif()

if(NOT WIN32)
    message(FATAL_ERROR
        "Freeside ASan currently requires Windows."
    )
endif()

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
   OR NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")

    message(FATAL_ERROR
        "Freeside ASan currently requires clang-cl."
    )
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR
        "Freeside ASan currently requires a 64-bit target."
    )
endif()

execute_process(
    COMMAND "${CMAKE_CXX_COMPILER}"
        /clang:-print-resource-dir

    OUTPUT_VARIABLE FS_CLANG_RESOURCE_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE

    COMMAND_ERROR_IS_FATAL ANY
)

file(TO_CMAKE_PATH
    "${FS_CLANG_RESOURCE_DIR}"
    FS_CLANG_RESOURCE_DIR
)

set(FS_ASAN_RUNTIME_DIR
    "${FS_CLANG_RESOURCE_DIR}/lib/windows"
)

set(FS_ASAN_LIBRARY
    "${FS_ASAN_RUNTIME_DIR}/clang_rt.asan_dynamic-x86_64.lib"
)

set(FS_ASAN_THUNK
    "${FS_ASAN_RUNTIME_DIR}/clang_rt.asan_dynamic_runtime_thunk-x86_64.lib"
)

set(FS_ASAN_DLL
    "${FS_ASAN_RUNTIME_DIR}/clang_rt.asan_dynamic-x86_64.dll"
)

if(NOT EXISTS "${FS_ASAN_DLL}")

    get_filename_component(
        FS_CLANG_BIN_DIR
        "${CMAKE_CXX_COMPILER}"
        DIRECTORY
    )

    set(FS_ASAN_DLL
        "${FS_CLANG_BIN_DIR}/clang_rt.asan_dynamic-x86_64.dll"
    )

endif()

foreach(FILE_PATH IN ITEMS
    "${FS_ASAN_LIBRARY}"
    "${FS_ASAN_THUNK}"
    "${FS_ASAN_DLL}"
)
    if(NOT EXISTS "${FILE_PATH}")
        message(FATAL_ERROR
            "Missing AddressSanitizer dependency: ${FILE_PATH}"
        )
    endif()
endforeach()

message(STATUS "Clang resource directory: ${FS_CLANG_RESOURCE_DIR}")
message(STATUS "ASan runtime directory: ${FS_ASAN_RUNTIME_DIR}")
message(STATUS "ASan runtime DLL: ${FS_ASAN_DLL}")

add_library(FS_ASAN INTERFACE)

target_compile_options(FS_ASAN INTERFACE
    -fsanitize=address
    /clang:-fno-omit-frame-pointer
)

target_link_libraries(FS_ASAN INTERFACE
    "${FS_ASAN_LIBRARY}"
    "${FS_ASAN_THUNK}"
)

target_link_options(FS_ASAN INTERFACE
    "/WHOLEARCHIVE:${FS_ASAN_THUNK}"
    "/INCREMENTAL:NO"
)

add_custom_target(FS_ASAN_Runtime

    COMMAND ${CMAKE_COMMAND} -E make_directory
        "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FS_ASAN_DLL}"
        "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"

    COMMENT "Deploying AddressSanitizer runtime"

    VERBATIM
)

target_compile_definitions(FS_ASAN INTERFACE
    FS_ASAN_REQUESTED=1
)

function(fs_apply_asan target)

    target_link_libraries(${target} PRIVATE
        FS_ASAN
    )

    get_target_property(TARGET_TYPE ${target} TYPE)

    if(TARGET_TYPE STREQUAL "EXECUTABLE")

        add_dependencies(${target}
            FS_ASAN_Runtime
        )

    endif()

endfunction()