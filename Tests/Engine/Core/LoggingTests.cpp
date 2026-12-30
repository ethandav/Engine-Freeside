#include "Core/Logging.h"

#include <gtest/gtest.h>

using namespace FS::Log;

constexpr Category kTestCategory{"Test", Level::Info};

static_assert(kTestCategory.name == "Test");
static_assert(kTestCategory.minimumLevel == Level::Info);
static_assert(kTestCategory.IsEnabled(Level::Info));
static_assert(!kTestCategory.IsEnabled(Level::Debug));
static_assert(!kTestCategory.IsEnabled(Level::Off));

TEST(LoggingTests, ShouldLog_AboveMinimum_ReturnsTrue)
{
    EXPECT_TRUE(ShouldLog(Level::Info, Level::Debug));
}

TEST(LoggingTests, ShouldLog_BelowMinimum_ReturnsFalse)
{
    EXPECT_FALSE(ShouldLog(Level::Debug, Level::Info));
}

TEST(LoggingTests, ShouldLog_AtMinimum_ReturnsTrue)
{
    EXPECT_TRUE(ShouldLog(Level::Info, Level::Info));
}

TEST(LoggingTests, CategoryDeclared_AggregateConstruction_NamePreserved)
{
    constexpr Category kLogRHI{"RHI", Level::Info};
    EXPECT_EQ(kLogRHI.name, "RHI");
}

TEST(LoggingTests, Category_IsEnabled_AtMinimum_ReturnsTrue)
{
    constexpr Category kLogRHI{"RHI", Level::Info};
    EXPECT_TRUE(kLogRHI.IsEnabled(Level::Info));
}

TEST(LoggingTests, Category_IsEnabled_AboveMinimum_ReturnsTrue)
{
    constexpr Category kLogRHI{"RHI", Level::Info};
    EXPECT_TRUE(kLogRHI.IsEnabled(Level::Warning));
}

TEST(LoggingTests, Category_IsEnabled_BelowMinimum_ReturnsFalse)
{
    constexpr Category kLogRHI{"RHI", Level::Info};
    EXPECT_FALSE(kLogRHI.IsEnabled(Level::Debug));
}

TEST(LoggingTests, Category_IsEnabled_TwoCategories_ReturnsExpected)
{
    constexpr Level currentLogLevel = Level::Info;
    constexpr Category kLogRHI{"RHI", Level::Info};
    constexpr Category kLogD3D12{"D3D12", Level::Warning};
    EXPECT_TRUE(kLogRHI.IsEnabled(currentLogLevel));
    EXPECT_FALSE(kLogD3D12.IsEnabled(currentLogLevel));
}

TEST(LoggingTests, Category_IsEnabled_LevelOff_ReturnsFalse)
{
    constexpr Category kDisabled{"Disabled", Level::Off};

    EXPECT_FALSE(kDisabled.IsEnabled(Level::Error));
    EXPECT_FALSE(kDisabled.IsEnabled(Level::Trace));
    EXPECT_FALSE(kDisabled.IsEnabled(Level::Off));
}