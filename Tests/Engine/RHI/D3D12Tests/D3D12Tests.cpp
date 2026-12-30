#include "D3D12TestFixture.h"
#include "RHID3D12.h"

#include <gtest/gtest-spi.h>

TEST_F(D3D12TestFixture, ValidationReportsErrors)
{
    ASSERT_NO_FATAL_FAILURE(CheckValidationMessages());
    ASSERT_HRESULT_SUCCEEDED(m_infoQueue->AddApplicationMessage(
        D3D12_MESSAGE_SEVERITY_ERROR, "Freeside validation probe"));
    EXPECT_NONFATAL_FAILURE(CheckValidationMessages(), "Freeside validation probe");
    m_infoQueue->ClearStoredMessages();
}

TEST(RHID3D12Tests, CreateDeviceThroughRHI)
{
    if (UseWarpForTests())
    {
        GTEST_SKIP() << "The production factory currently selects hardware adapters only.";
    }

    auto device = FS::RHI::D3D12::CreateDevice();
    ASSERT_NE(device, nullptr);
}
