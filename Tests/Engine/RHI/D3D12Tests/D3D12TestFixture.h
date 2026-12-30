#pragma once

#include <gtest/gtest.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <cstddef>
#include <vector>

static_assert(D3D12_SDK_VERSION == FS_AGILITY_SDK_VERSION,
    "The D3D12 headers must match the deployed Agility SDK.");

inline bool UseWarpForTests()
{
    wchar_t value[2]{};
    return GetEnvironmentVariableW(L"FS_TEST_WARP", value, 2) == 1 && value[0] == L'1';
}

class D3D12TestFixture : public ::testing::Test
{
protected:
    Microsoft::WRL::ComPtr<ID3D12Device10> m_device;
    Microsoft::WRL::ComPtr<ID3D12InfoQueue> m_infoQueue;

    void SetUp() override
    {
        // The debug layer must be enabled before the device is created.
        Microsoft::WRL::ComPtr<ID3D12Debug> debug;
        ASSERT_HRESULT_SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)));
        debug->EnableDebugLayer();

        Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
        if (UseWarpForTests())
        {
            Microsoft::WRL::ComPtr<IDXGIFactory4> factory;
            ASSERT_HRESULT_SUCCEEDED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)));
            ASSERT_HRESULT_SUCCEEDED(factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)));
        }

        ASSERT_HRESULT_SUCCEEDED(D3D12CreateDevice(
            adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_device)));
        ASSERT_HRESULT_SUCCEEDED(m_device.As(&m_infoQueue));
    }

    void TearDown() override
    {
        if (m_infoQueue)
        {
            CheckValidationMessages();
        }
    }

    void CheckValidationMessages()
    {
        const UINT64 count = m_infoQueue->GetNumStoredMessages();
        for (UINT64 i = 0; i < count; ++i)
        {
            SIZE_T length = 0;
            ASSERT_HRESULT_SUCCEEDED(m_infoQueue->GetMessage(i, nullptr, &length));
            ASSERT_GE(length, sizeof(D3D12_MESSAGE));

            std::vector<std::byte> storage(length);
            auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
            ASSERT_HRESULT_SUCCEEDED(m_infoQueue->GetMessage(i, message, &length));

            if (message->Severity == D3D12_MESSAGE_SEVERITY_ERROR || message->Severity == D3D12_MESSAGE_SEVERITY_CORRUPTION)
            {
                ADD_FAILURE() << "D3D12 debug layer: " << message->pDescription;
            }
        }
    }
};
