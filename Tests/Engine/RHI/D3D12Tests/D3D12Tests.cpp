#include <gtest/gtest.h>
#include "RHID3D12.h"

TEST(RHITests, Initialization)
{
    EXPECT_NO_THROW(RHID3D12::InitializeD3D12());
}