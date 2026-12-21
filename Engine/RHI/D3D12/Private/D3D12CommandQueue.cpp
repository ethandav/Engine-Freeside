#include "D3D12CommandQueue.h"
#include "Windows/WindowsError.h"

namespace FS::RHI::D3D12
{
    HRESULT CommandQueue::Initialize(ID3D12Device* device, D3D12_COMMAND_LIST_TYPE listType)
    {
        if(m_queue != nullptr)
        {
            return E_UNEXPECTED;
        }

        D3D12_COMMAND_QUEUE_DESC queueDesc = {};
        queueDesc.Type = listType;
        FS_RETURN_IF_FAILED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_queue)));
        FS_RETURN_IF_FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)));
        HANDLE eventHandle = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!eventHandle)
        {
            return HRESULT_FROM_WIN32(GetLastError());
        }
        m_fenceEvent.Reset(eventHandle);

        return S_OK;
    }
}