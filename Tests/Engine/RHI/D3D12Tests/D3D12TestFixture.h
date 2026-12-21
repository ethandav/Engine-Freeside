#pragma once

#include <gtest/gtest.h>
#include <d3d12.h>
#include <wrl/client.h>

#include <cstddef>
#include <vector>

class D3D12TestFixture : public ::testing::Test
{
protected:
    Microsoft::WRL::ComPtr<ID3D12Device10> m_device;
    Microsoft::WRL::ComPtr<ID3D12InfoQueue> m_infoQueue;

    void SetUp() override
    {
        // The debug layer must be enabled before the device is created.
        Microsoft::WRL::ComPtr<ID3D12Debug> debug;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug))))
        {
            debug->EnableDebugLayer();
        }

        ASSERT_HRESULT_SUCCEEDED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(m_device.GetAddressOf())));

        // Only available when the debug layer loaded; validation is skipped otherwise.
        if (SUCCEEDED(m_device.As(&m_infoQueue)))
        {
            m_infoQueue->ClearStoredMessages();
        }
    }

    void TearDown() override
    {
        if (!m_infoQueue)
        {
            return;
        }

        const UINT64 count = m_infoQueue->GetNumStoredMessages();
        for (UINT64 i = 0; i < count; ++i)
        {
            SIZE_T length = 0;
            if (FAILED(m_infoQueue->GetMessage(i, nullptr, &length)) || length == 0)
            {
                continue;
            }

            std::vector<std::byte> storage(length);
            auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
            if (FAILED(m_infoQueue->GetMessage(i, message, &length)))
            {
                continue;
            }

            if (message->Severity == D3D12_MESSAGE_SEVERITY_ERROR || message->Severity == D3D12_MESSAGE_SEVERITY_CORRUPTION)
            {
                ADD_FAILURE() << "D3D12 debug layer: " << message->pDescription;
            }
        }
    }
};
