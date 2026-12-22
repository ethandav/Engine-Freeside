add_executable(EngineCoreTests
    Windows/UniqueHandleTests.cpp
)

target_link_libraries(EngineCoreTests PRIVATE
    GTest::gtest_main
    FS_CORE
)

fs_enable_agility_sdk(EngineCoreTests)

gtest_discover_tests(EngineCoreTests DISCOVERY_MODE PRE_TEST)