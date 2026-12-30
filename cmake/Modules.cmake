include_guard(GLOBAL)

function(fs_add_module target)

    add_library(${target} STATIC)

    target_compile_features(${target} PUBLIC
        cxx_std_20
    )

    target_include_directories(${target}
        PUBLIC
            "${CMAKE_CURRENT_SOURCE_DIR}/Public"
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/Private"
    )

    fs_apply_compiler_options(${target})
    # Engine libraries follow the exception-free policy. Test runners use the
    # toolchain's normal exception handling for GoogleTest.
    target_compile_options(${target} PRIVATE /EHs-c-)
    fs_apply_output_directories(${target})

endfunction()

function(fs_group_sources target)

    get_target_property(SOURCES ${target} SOURCES)

    if(SOURCES)
        source_group(
            TREE "${CMAKE_CURRENT_SOURCE_DIR}"
            FILES ${SOURCES}
        )
    endif()

endfunction()

function(fs_apply_output_directories target)

    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY
            "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"

        ARCHIVE_OUTPUT_DIRECTORY
            "${CMAKE_BINARY_DIR}/lib/$<CONFIG>"

        LIBRARY_OUTPUT_DIRECTORY
            "${CMAKE_BINARY_DIR}/lib/$<CONFIG>"

        PDB_OUTPUT_DIRECTORY
            "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
    )

endfunction()

function(fs_add_executable target)

    add_executable(${target} ${ARGN})

    target_compile_features(${target} PRIVATE
        cxx_std_20
    )

    fs_apply_compiler_options(${target})
    fs_apply_linker_options(${target})
    fs_apply_output_directories(${target})

endfunction()
