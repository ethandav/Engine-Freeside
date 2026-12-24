include_guard(GLOBAL)

function(fs_apply_compiler_options target)

    if(NOT TARGET ${target})
        message(FATAL_ERROR
            "Cannot apply compiler options to unknown target: ${target}"
        )
    endif()

    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")

        target_compile_options(${target} PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /Zc:preprocessor
            /utf-8
        )

        set_target_properties(${target} PROPERTIES
            COMPILE_WARNING_AS_ERROR ON
        )

    endif()

    set_target_properties(${target} PROPERTIES
        INTERPROCEDURAL_OPTIMIZATION_DEBUG       OFF
        INTERPROCEDURAL_OPTIMIZATION_DEVELOPMENT OFF
        INTERPROCEDURAL_OPTIMIZATION_PROFILE     ON
        INTERPROCEDURAL_OPTIMIZATION_SHIPPING    ON
    )

endfunction()