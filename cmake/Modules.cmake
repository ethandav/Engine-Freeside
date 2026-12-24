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