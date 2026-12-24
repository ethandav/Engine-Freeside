add_library(RHI INTERFACE)

target_include_directories(RHI INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Public
)

target_link_libraries(RHI INTERFACE FS_CORE)

add_subdirectory(D3D12)