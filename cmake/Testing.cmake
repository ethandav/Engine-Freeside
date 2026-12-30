include_guard(GLOBAL)

include(GoogleTest)

function(fs_add_test target)

    set(options
        PRIVATE_HEADERS
        AGILITY_SDK
    )

    set(oneValueArgs
        MODULE
    )

    set(multiValueArgs
        SOURCES
    )

    cmake_parse_arguments(
        PARSE_ARGV 1
        ARG
        "${options}"
        "${oneValueArgs}"
        "${multiValueArgs}"
    )

    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "fs_add_test(${target}): Unknown arguments: "
            "${ARG_UNPARSED_ARGUMENTS}"
        )
    endif()

    if(ARG_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR
            "fs_add_test(${target}): Missing values for: "
            "${ARG_KEYWORDS_MISSING_VALUES}"
        )
    endif()

    if(NOT ARG_MODULE)
        message(FATAL_ERROR
            "fs_add_test(${target}): MODULE is required."
        )
    endif()

    if(NOT TARGET "${ARG_MODULE}")
        message(FATAL_ERROR
            "fs_add_test(${target}): Unknown module ${ARG_MODULE}."
        )
    endif()

    if(NOT ARG_SOURCES)
        message(FATAL_ERROR
            "fs_add_test(${target}): SOURCES is required."
        )
    endif()

    fs_add_executable(${target}
        ${ARG_SOURCES}
    )

    target_link_libraries(${target} PRIVATE
        GTest::gtest_main
        ${ARG_MODULE}
    )

    fs_group_sources(${target})

    if(ARG_PRIVATE_HEADERS)

        get_target_property(
            MODULE_SOURCE_DIR
            ${ARG_MODULE}
            SOURCE_DIR
        )

        target_include_directories(${target} PRIVATE
            "${MODULE_SOURCE_DIR}/Private"
        )

    endif()

    set(group cpu)
    if(ARG_AGILITY_SDK)
        set(group gpu)
        fs_enable_agility_sdk(${target})
    endif()

    gtest_discover_tests(${target}
        DISCOVERY_MODE PRE_TEST
        PROPERTIES LABELS "${group}/${target}"
    )

endfunction()
