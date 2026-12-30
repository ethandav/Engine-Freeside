include_guard(GLOBAL)

function(fs_apply_compiler_options target)
    target_compile_options(${target} PRIVATE /W4 /utf-8)

    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(${target} PRIVATE
            /permissive-
            /Zc:__cplusplus
            /Zc:preprocessor
        )
    endif()

    set_target_properties(${target} PROPERTIES
        COMPILE_WARNING_AS_ERROR ON
        # No named C++ modules are imported by first-party sources.
        CXX_SCAN_FOR_MODULES OFF
        INTERPROCEDURAL_OPTIMIZATION_DEBUG       OFF
        INTERPROCEDURAL_OPTIMIZATION_DEVELOPMENT OFF
        INTERPROCEDURAL_OPTIMIZATION_PROFILE     ON
        INTERPROCEDURAL_OPTIMIZATION_SHIPPING    ON
    )

    if(FS_ENABLE_ASAN)
        fs_apply_asan(${target})
    endif()
endfunction()
