include_guard(GLOBAL)

if(NOT FS_ENABLE_ASAN)
    return()
endif()

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR NOT CMAKE_LINKER_TYPE STREQUAL "LLD")
    message(FATAL_ERROR "Freeside ASan requires clang-cl and LLD. Use ninja-clangcl-asan.")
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
    # Prevent LLD from merging string tails across instrumented global redzones.
    "/OPT:NOLLDTAILMERGE"
)

fs_add_runtime_files(FS_ASAN_Runtime "${CMAKE_BINARY_DIR}/bin/$<CONFIG>" "${FS_ASAN_DLL}")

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
