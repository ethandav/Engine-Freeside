add_executable(RHID3D12Tests
    D3D12Tests.cpp
)

target_link_libraries(RHID3D12Tests PRIVATE
    GTest::gtest_main
    RHI_D3D12
)

target_include_directories(RHID3D12Tests PRIVATE
    ${PROJECT_SOURCE_DIR}/Engine/RHI/Private/D3D12/Public
)