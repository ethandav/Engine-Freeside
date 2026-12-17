#include <gtest/gtest.h>
#include "RHID3D12.h"

TEST(RHID3D12Tests, CreateDevice)
{
	auto device = RHID3D12::CreateDevice();
	ASSERT_NE(device, nullptr);
}