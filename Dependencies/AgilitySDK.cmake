include(FetchContent)

set(AGILITY_SDK_VERSION "1.616.1")
set(AGILITY_SDK_NUMBER 616)

FetchContent_Declare(
    agilitysdk
    URL https://www.nuget.org/api/v2/package/Microsoft.Direct3D.D3D12/${AGILITY_SDK_VERSION}
    DOWNLOAD_NAME agilitysdk.zip
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)

FetchContent_MakeAvailable(agilitysdk)

set(AGILITY_SDK_ROOT
    "${agilitysdk_SOURCE_DIR}/build/native"
)

add_library(FS_AGILITY_SDK INTERFACE)

target_include_directories(FS_AGILITY_SDK INTERFACE
    "${AGILITY_SDK_ROOT}/include"
)

target_compile_definitions(FS_AGILITY_SDK INTERFACE
    FS_AGILITY_SDK_VERSION=${AGILITY_SDK_NUMBER}
)

function(fs_enable_agility_sdk TARGET_NAME)

    FetchContent_GetProperties(agilitysdk
        SOURCE_DIR SDK_SOURCE_DIR
    )

    set(SDK_BIN "${SDK_SOURCE_DIR}/build/native/bin/x64")

    message(STATUS "Agility SDK binaries: ${SDK_BIN}")

    foreach(DLL_NAME IN ITEMS
        D3D12Core.dll
        d3d12SDKLayers.dll
    )
        if(NOT EXISTS "${SDK_BIN}/${DLL_NAME}")
            message(FATAL_ERROR
                "Missing Agility SDK dependency: ${SDK_BIN}/${DLL_NAME}"
            )
        endif()
    endforeach()

    target_link_libraries(${TARGET_NAME} PRIVATE
        FS_AGILITY_SDK
    )

    target_sources(${TARGET_NAME} PRIVATE
        "${CMAKE_SOURCE_DIR}/Engine/RHI/D3D12/Private/D3D12Agility.cpp"
    )

    add_custom_command(
        TARGET ${TARGET_NAME}
        POST_BUILD

        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/D3D12"

        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDK_BIN}/D3D12Core.dll"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/D3D12"

        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDK_BIN}/d3d12SDKLayers.dll"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/D3D12"

        COMMENT "Deploying DirectX 12 Agility SDK"
        VERBATIM
    )

endfunction()