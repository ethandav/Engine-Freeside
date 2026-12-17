file(GLOB_RECURSE RHI_D3D12_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Public/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.cpp")

add_library(RHI_D3D12 STATIC ${RHI_D3D12_SOURCES})

target_include_directories(RHI_D3D12
    PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/Public"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Private")

target_link_libraries(RHI_D3D12
    PUBLIC
        RHI
    PRIVATE
	FS_CORE
        d3d12
        dxgi
	dxguid
)

add_compile_definitions(
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)
