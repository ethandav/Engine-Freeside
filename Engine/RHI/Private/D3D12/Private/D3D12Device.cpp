#include "D3D12Device.h"
#include "Windows/WindowsError.h"

HRESULT D3D12Device::SelectAdapter()
{
    for (UINT adapterIndex = 0; SUCCEEDED(m_factory->EnumAdapterByGpuPreference(adapterIndex, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&m_hardwareAdapter))); ++adapterIndex)
    {
        if (SUCCEEDED(D3D12CreateDevice(m_hardwareAdapter.Get(), D3D_FEATURE_LEVEL_12_0, __uuidof(ID3D12Device), nullptr)))
        {
            return S_OK;
        }
    }

    return E_FAIL;
}

HRESULT D3D12Device::CreateDXGIFactory()
{
    UINT dxgiFactoryFlags = 0;

    return CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&m_factory));
}

HRESULT D3D12Device::CreateD3D12Device()
{
    return D3D12CreateDevice(m_hardwareAdapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_device));
}

HRESULT D3D12Device::CreateCommandQueues()
{
    HRESULT hr = E_FAIL;
    FS_RETURN_IF_FAILED(m_graphicsQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_DIRECT));
    FS_RETURN_IF_FAILED(m_computeQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_COMPUTE));
    FS_RETURN_IF_FAILED(m_copyQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_COPY));

    return S_OK;
}

HRESULT D3D12Device::Initialize()
{
    HRESULT hr = E_FAIL;
    FS_RETURN_IF_FAILED(CreateDXGIFactory());
    FS_RETURN_IF_FAILED(SelectAdapter());
    FS_RETURN_IF_FAILED(CreateD3D12Device());
    FS_RETURN_IF_FAILED(CreateCommandQueues());

	return S_OK;
}

