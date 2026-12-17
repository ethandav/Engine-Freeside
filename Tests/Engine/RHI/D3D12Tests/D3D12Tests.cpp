#include <gtest/gtest.h>
#include "D3D12Device.h"

TEST(RHITests, Initialization)
{
	D3D12Device device;
	EXPECT_NO_THROW(device.Initialize());
}