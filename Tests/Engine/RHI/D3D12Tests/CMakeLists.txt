add_executable(RHID3D12Tests
    D3D12Tests.cpp
    D3D12BindlessHeapTests.cpp
)

target_link_libraries(RHID3D12Tests PRIVATE
    GTest::gtest_main
    RHI_D3D12
)

target_include_directories(RHID3D12Tests PRIVATE
    ${PROJECT_SOURCE_DIR}/Engine/RHI/D3D12/Private
)

fs_enable_agility_sdk(RHID3D12Tests)

gtest_discover_tests(RHID3D12Tests DISCOVERY_MODE PRE_TEST)