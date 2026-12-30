include(FetchContent)

set(AGILITY_SDK_VERSION "1.616.1")
set(AGILITY_SDK_NUMBER 616)

FetchContent_Declare(
    agilitysdk
    URL https://www.nuget.org/api/v2/package/Microsoft.Direct3D.D3D12/${AGILITY_SDK_VERSION}
    URL_HASH SHA256=3d8f4af714947c8b64b5656f48deb08661d6a5f743d97c63766065bd633ad52e
    DOWNLOAD_NAME agilitysdk.zip
)
FetchContent_MakeAvailable(agilitysdk)

set(AGILITY_SDK_ROOT "${agilitysdk_SOURCE_DIR}/build/native")
add_library(FS_AGILITY_SDK INTERFACE)
target_include_directories(FS_AGILITY_SDK INTERFACE "${AGILITY_SDK_ROOT}/include")
target_compile_definitions(FS_AGILITY_SDK INTERFACE FS_AGILITY_SDK_VERSION=${AGILITY_SDK_NUMBER})

fs_add_runtime_files(FS_Agility_Runtime "${CMAKE_BINARY_DIR}/bin/$<CONFIG>/D3D12"
    "${AGILITY_SDK_ROOT}/bin/x64/D3D12Core.dll"
    "${AGILITY_SDK_ROOT}/bin/x64/d3d12SDKLayers.dll"
)

function(fs_enable_agility_sdk target)
    target_link_libraries(${target} PRIVATE FS_AGILITY_SDK)
    target_sources(${target} PRIVATE
        "${PROJECT_SOURCE_DIR}/Engine/RHI/D3D12/Private/D3D12Agility.cpp"
    )
    add_dependencies(${target} FS_Agility_Runtime)
endfunction()
