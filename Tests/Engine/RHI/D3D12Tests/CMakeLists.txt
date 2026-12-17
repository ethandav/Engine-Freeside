add_executable(RHID3D12Tests
    D3D12Tests.cpp
)

target_link_libraries(RHID3D12Tests PRIVATE
    GTest::gtest_main
    RHI_D3D12
)