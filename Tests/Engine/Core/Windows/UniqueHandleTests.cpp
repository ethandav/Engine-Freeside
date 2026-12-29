#include "Core/Windows/UniqueHandle.h"

#include <gtest/gtest.h>
#include <string>
#include <type_traits>
#include <utility>

using FS::Windows::UniqueHandle;

// Compile-time tests
static_assert(!std::is_copy_constructible_v<UniqueHandle>);
static_assert(!std::is_copy_assignable_v<UniqueHandle>);
static_assert(std::is_nothrow_move_constructible_v<UniqueHandle>);
static_assert(std::is_nothrow_move_assignable_v<UniqueHandle>);
static_assert(sizeof(UniqueHandle) == sizeof(HANDLE));
static_assert(std::is_constructible_v<UniqueHandle, HANDLE>);
static_assert(!std::is_convertible_v<HANDLE, UniqueHandle>);
static_assert(std::is_constructible_v<bool, UniqueHandle>);
static_assert(!std::is_convertible_v<UniqueHandle, bool>);

TEST(UniqueHandleTests, DefaultConstructedIsInvalid)
{
    UniqueHandle handle{};
    ASSERT_FALSE(handle.IsValid());
}

TEST(UniqueHandleTests, InvalidHandleValueIsInvalid)
{
    UniqueHandle handle(INVALID_HANDLE_VALUE);
    ASSERT_FALSE(handle.IsValid());
}

TEST(UniqueHandleTests, NullHandleIsInvalid)
{
    UniqueHandle uHandle(nullptr);
    EXPECT_FALSE(uHandle.IsValid());
}

TEST(UniqueHandleTests, CreatedEventIsValid)
{
    UniqueHandle event(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    EXPECT_TRUE(event.IsValid());
}

TEST(UniqueHandleTests, MoveConstructorTransfersOwnership)
{
    UniqueHandle source(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    ASSERT_TRUE(source.IsValid());

    const HANDLE original = source.Get();

    UniqueHandle dest(std::move(source));

    EXPECT_FALSE(source.IsValid());
    EXPECT_TRUE(dest.IsValid());
    EXPECT_EQ(dest.Get(), original);
}

TEST(UniqueHandleTests, MoveTransferTransfersOwnership)
{
    UniqueHandle source(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    ASSERT_TRUE(source.IsValid());
    UniqueHandle dest(nullptr);

    const HANDLE original = source.Get();
    dest = std::move(source);

    EXPECT_FALSE(source.IsValid());
    EXPECT_TRUE(dest.IsValid());
    EXPECT_EQ(dest.Get(), original);
}

TEST(UniqueHandleTests, ReleaseTransfersOwnership)
{
    UniqueHandle source(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    ASSERT_TRUE(source.IsValid());

    const HANDLE original = source.Get();
    UniqueHandle dest(source.Release());

    EXPECT_FALSE(source.IsValid());
    EXPECT_TRUE(dest.IsValid());
    EXPECT_EQ(dest.Get(), original);
}

TEST(UniqueHandleTests, ResetInvalidatesHandle)
{
    UniqueHandle handle(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    ASSERT_TRUE(handle.IsValid());

    handle.Reset();

    EXPECT_FALSE(handle.IsValid());
    EXPECT_EQ(handle.Get(), nullptr);
}

TEST(UniqueHandleTests, ResetWithSameHandleDoesNothing)
{
    UniqueHandle handle(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    ASSERT_TRUE(handle.IsValid());

    const HANDLE original = handle.Get();
    handle.Reset(original);
    ASSERT_TRUE(handle.IsValid());
    ASSERT_EQ(handle.Get(), original);
    ASSERT_TRUE(SetEvent(handle.Get()));

    EXPECT_EQ(WaitForSingleObject(handle.Get(), 0), WAIT_OBJECT_0);
}

TEST(UniqueHandleTests, DestructorClosesHandle)
{
    const std::wstring name = L"Local\\FreesideDestructorTest_" + std::to_wstring(GetCurrentProcessId());

    {
        UniqueHandle handle(CreateEventW(nullptr, FALSE, FALSE, name.c_str()));
        const DWORD error = GetLastError();
        ASSERT_TRUE(handle.IsValid());
        ASSERT_NE(error, ERROR_ALREADY_EXISTS);
    }

    UniqueHandle probe(CreateEventW(nullptr, FALSE, FALSE, name.c_str()));
    const DWORD error = GetLastError();

    ASSERT_TRUE(probe.IsValid());
    EXPECT_NE(error, ERROR_ALREADY_EXISTS);
}

TEST(UniqueHandleTests, MoveAssignmentClosesPreviousHandle)
{
    const std::wstring nameA = L"Local\\FreesideDestructorTestA_" + std::to_wstring(GetCurrentProcessId());
    const std::wstring nameB = L"Local\\FreesideDestructorTestB_" + std::to_wstring(GetCurrentProcessId());

    {
        UniqueHandle handleA(CreateEventW(nullptr, FALSE, FALSE, nameA.c_str()));
        const DWORD errorA = GetLastError();
        UniqueHandle handleB(CreateEventW(nullptr, FALSE, FALSE, nameB.c_str()));
        const DWORD errorB = GetLastError();
        ASSERT_TRUE(handleA.IsValid());
        ASSERT_TRUE(handleB.IsValid());
        ASSERT_NE(errorA, ERROR_ALREADY_EXISTS);
        ASSERT_NE(errorB, ERROR_ALREADY_EXISTS);
        const HANDLE originalB = handleB.Get();
        
        handleA = std::move(handleB);
        
        ASSERT_TRUE(handleA.IsValid());
        ASSERT_FALSE(handleB.IsValid());

        EXPECT_EQ(handleA.Get(), originalB);

        UniqueHandle probeA(CreateEventW(nullptr, FALSE, FALSE, nameA.c_str()));
        const DWORD probeErrorA = GetLastError();
        ASSERT_TRUE(probeA.IsValid());
        EXPECT_NE(probeErrorA, ERROR_ALREADY_EXISTS);

        UniqueHandle probeB(CreateEventW(nullptr, FALSE, FALSE, nameB.c_str()));
        const DWORD probeErrorB = GetLastError();
        ASSERT_TRUE(probeB.IsValid());
        EXPECT_EQ(probeErrorB, ERROR_ALREADY_EXISTS);
    }

    UniqueHandle handle(CreateEventW(nullptr, FALSE, FALSE, nameB.c_str()));
    const DWORD error = GetLastError();
    ASSERT_TRUE(handle.IsValid());
    EXPECT_NE(error, ERROR_ALREADY_EXISTS);
}

#if FS_ASAN_ENABLED

TEST(AddressSanitizerTests, DetectHeapBufferOverflow)
{
    constexpr size_t count = 8;

    auto values = std::make_unique<int[]>(count);

    volatile size_t index = count;

    values[index] = 42;

    std::printf("%d\n", values[index]);
}

#endif