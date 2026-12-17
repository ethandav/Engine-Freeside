#include "D3D12Device.h"

void D3D12Device::CreateDXGIAdapter()
{
    Microsoft::WRL::ComPtr<IDXGIFactory6> factory6;
    if (SUCCEEDED(m_factory->QueryInterface(IID_PPV_ARGS(&factory6))))
    {
        for (UINT adapterIndex = 0; SUCCEEDED(factory6->EnumAdapterByGpuPreference(adapterIndex, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&m_hardwareAdapter))); ++adapterIndex)
        {
            DXGI_ADAPTER_DESC1 desc;
            m_hardwareAdapter->GetDesc1(&desc);

            if (SUCCEEDED(D3D12CreateDevice(m_hardwareAdapter.Get(), D3D_FEATURE_LEVEL_11_0, _uuidof(ID3D12Device), nullptr)))
            {
                break;
            }
        }
    }

    if (m_hardwareAdapter.Get() == nullptr)
    {
        throw std::runtime_error("Failed to fetch d3d12 Adapter");
    }
}

void D3D12Device::CreateDXGIFactory()
{
    UINT dxgiFactoryFlags = 0;

    HRESULT hr = CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&m_factory));
    if (hr != S_OK)
    {
        throw std::runtime_error("Failed to Create d3d12 DXGI Factory");
    }
}

void D3D12Device::CreateD3D12Device()
{
    HRESULT hr = D3D12CreateDevice(m_hardwareAdapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device));
    if (hr != S_OK)
    {
        throw std::runtime_error("Failed to Create d3d12 device");
    }
}

void D3D12Device::CreateCommandQueues()
{
    if (m_graphicsQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_DIRECT) != S_OK)
    {
        throw std::runtime_error("Failed to Create d3d12 Graphics Queue");
    }
    if (m_computeQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_COMPUTE) != S_OK)
    {
        throw std::runtime_error("Failed to Create d3d12 Compute Queue");
    }
    if (m_copyQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_COPY) != S_OK)
    {
        throw std::runtime_error("Failed to Create d3d12 Copy Queue");
    }
}

bool D3D12Device::Initialize()
{
    CreateDXGIFactory();
    CreateDXGIAdapter();
    CreateD3D12Device();
    CreateCommandQueues();
	return false;
}

