include_guard(GLOBAL)

function(fs_apply_compiler_options target)

    if(NOT TARGET ${target})
        message(FATAL_ERROR
            "Cannot apply compiler options to unknown target: ${target}"
        )
    endif()

    if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")

        target_compile_options(${target} PRIVATE
            /W4
            /utf-8
        )

    endif()

    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")

        target_compile_options(${target} PRIVATE
            /permissive-
            /Zc:__cplusplus
            /Zc:preprocessor
        )

    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")

        # Additional Clang-specific diagnostics will go here.

    endif()

    set_target_properties(${target} PROPERTIES
        COMPILE_WARNING_AS_ERROR ON
        INTERPROCEDURAL_OPTIMIZATION_DEBUG       OFF
        INTERPROCEDURAL_OPTIMIZATION_DEVELOPMENT OFF
        INTERPROCEDURAL_OPTIMIZATION_PROFILE     ON
        INTERPROCEDURAL_OPTIMIZATION_SHIPPING    ON
    )

    if(FS_ENABLE_ASAN)
        fs_apply_asan(${target})
    endif()

endfunction()