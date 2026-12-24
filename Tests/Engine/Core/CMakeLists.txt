add_executable(EngineCoreTests
    Windows/UniqueHandleTests.cpp
    BuildConfigTests.cpp
)

fs_apply_compiler_options(EngineCoreTests)

target_link_libraries(EngineCoreTests PRIVATE
    GTest::gtest_main
    FS_CORE
)

gtest_discover_tests(EngineCoreTests DISCOVERY_MODE PRE_TEST)