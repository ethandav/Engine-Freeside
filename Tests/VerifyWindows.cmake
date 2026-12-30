cmake_minimum_required(VERSION 4.2)

set(root "${CMAKE_CURRENT_LIST_DIR}/..")
set(bin "${root}/out/build/${PRESET}/bin/${CONFIG}")
set(files
    EngineCoreTests.pdb
    RHID3D12Tests.pdb
    D3D12/D3D12Core.dll
    D3D12/d3d12SDKLayers.dll
)
if(PRESET STREQUAL "ninja-clangcl-asan")
    list(APPEND files clang_rt.asan_dynamic-x86_64.dll)
endif()

foreach(name IN LISTS files)
    file(SIZE "${bin}/${name}" size)
    if(size EQUAL 0)
        message(FATAL_ERROR "Empty build output: ${bin}/${name}")
    endif()
endforeach()

# CTest can report success even when an entire test executable went missing.
execute_process(
    COMMAND "${CMAKE_CTEST_COMMAND}" --preset "${PRESET}" -C "${CONFIG}" --show-only=json-v1
    WORKING_DIRECTORY "${root}"
    OUTPUT_VARIABLE inventory
    COMMAND_ERROR_IS_FATAL ANY
)
set(required
    UniqueHandleTests.DefaultConstructedIsInvalid
    D3D12TestFixture.ValidationReportsErrors
    BindlessHeapTests.Initialize
    RHID3D12Tests.CreateDeviceThroughRHI
)
string(JSON count LENGTH "${inventory}" tests)
if(count EQUAL 0)
    message(FATAL_ERROR "CTest discovered no tests")
endif()
math(EXPR last "${count} - 1")
foreach(i RANGE ${last})
    string(JSON name GET "${inventory}" tests ${i} name)
    list(REMOVE_ITEM required "${name}")
endforeach()
if(required)
    message(FATAL_ERROR "Missing tests: ${required}")
endif()
message(STATUS "Verified ${PRESET} ${CONFIG} with ${count} discovered tests")
