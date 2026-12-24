#include "D3D12Device.h"
#include "Core/Windows/WindowsError.h"

namespace FS::RHI::D3D12
{
    HRESULT Device::SelectAdapter()
    {
        for (UINT adapterIndex = 0; SUCCEEDED(m_factory->EnumAdapterByGpuPreference(adapterIndex, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&m_hardwareAdapter))); ++adapterIndex)
        {
            DXGI_ADAPTER_DESC1 desc; 
            m_hardwareAdapter->GetDesc1(&desc);
            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
            {
                continue;
            }
            if (SUCCEEDED(D3D12CreateDevice(m_hardwareAdapter.Get(), featureLevel, __uuidof(ID3D12Device), nullptr)))
            {
                return S_OK;
            }
        }

        return DXGI_ERROR_NOT_FOUND;
    }

    HRESULT Device::CreateDXGIFactory()
    {
        UINT dxgiFactoryFlags = 0;
#if defined(_DEBUG)
        {
            if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&m_debugController))))
            {
                m_debugController->EnableDebugLayer();
                dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
            }
        }
#endif
        return CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&m_factory));
    }

    HRESULT Device::CreateD3D12Device()
    {
        return D3D12CreateDevice(m_hardwareAdapter.Get(), featureLevel, IID_PPV_ARGS(&m_device));
    }

    HRESULT Device::CreateCommandQueues()
    {
        FS_RETURN_IF_FAILED(m_graphicsQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_DIRECT));
        FS_RETURN_IF_FAILED(m_computeQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_COMPUTE));
        FS_RETURN_IF_FAILED(m_copyQueue.Initialize(m_device.Get(), D3D12_COMMAND_LIST_TYPE_COPY));

        return S_OK;
    }

    HRESULT Device::Initialize()
    {
        FS_RETURN_IF_FAILED(CreateDXGIFactory());
        FS_RETURN_IF_FAILED(SelectAdapter());
        FS_RETURN_IF_FAILED(CreateD3D12Device());
        FS_RETURN_IF_FAILED(CreateCommandQueues());

	    return S_OK;
    }

}