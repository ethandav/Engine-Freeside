include_guard(GLOBAL)

function(fs_apply_linker_options target)
    # Debug inherits the platform defaults. The other configurations need
    # the linker's /DEBUG as well as compiler debug information to emit a PDB.
    target_link_options(${target} PRIVATE
        "$<$<NOT:$<CONFIG:Debug>>:/DEBUG:FULL>"
        "$<$<CONFIG:Profile,Shipping>:/INCREMENTAL:NO;/OPT:REF;/OPT:ICF>"
    )
    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_link_options(${target} PRIVATE "$<$<CONFIG:Development>:/INCREMENTAL>")
    endif()
endfunction()
