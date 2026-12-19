#pragma once

#include <gtest/gtest.h>
#include <d3d12.h>
#include <wrl/client.h>

class D3D12TestFixture : public ::testing::Test
{
protected:
    Microsoft::WRL::ComPtr<ID3D12Device10> m_device;

    void SetUp() override
    {
        ASSERT_HRESULT_SUCCEEDED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(m_device.GetAddressOf())));
    }
};