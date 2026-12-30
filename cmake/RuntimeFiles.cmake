include_guard(GLOBAL)

# One producer per destination, even when several executables share a DLL.
# Declared outputs let the build tool repair missing files without relinking.
function(fs_add_runtime_files target directory)
    set(outputs)
    foreach(source IN LISTS ARGN)
        if(NOT EXISTS "${source}")
            message(FATAL_ERROR "Missing runtime dependency: ${source}")
        endif()
        get_filename_component(name "${source}" NAME)
        set(output "${directory}/${name}")
        add_custom_command(
            OUTPUT "${output}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${directory}"
            COMMAND ${CMAKE_COMMAND} -E copy "${source}" "${output}"
            DEPENDS "${source}"
            VERBATIM
        )
        list(APPEND outputs "${output}")
    endforeach()
    add_custom_target(${target} DEPENDS ${outputs})
endfunction()
