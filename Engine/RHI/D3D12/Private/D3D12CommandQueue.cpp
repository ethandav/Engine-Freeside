#include "D3D12CommandQueue.h"
#include "Core/Windows/WindowsError.h"

#include <utility>

namespace FS::RHI::D3D12
{
    HRESULT CommandQueue::Initialize(ID3D12Device* device, D3D12_COMMAND_LIST_TYPE listType)
    {
        if(m_queue != nullptr)
        {
            return E_UNEXPECTED;
        }

        if(device == nullptr)
        {
            return E_INVALIDARG;
        }

        // Build into locals so a failure leaves this object untouched and retryable.
        Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
        Microsoft::WRL::ComPtr<ID3D12Fence> fence;

        D3D12_COMMAND_QUEUE_DESC queueDesc = {};
        queueDesc.Type = listType;
        FS_RETURN_IF_FAILED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue)));
        FS_RETURN_IF_FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
        FS::Windows::UniqueHandle fenceEvent(CreateEventW(nullptr, FALSE, FALSE, nullptr));
        if (!fenceEvent)
        {
            return HRESULT_FROM_WIN32(GetLastError());
        }

        m_queue = std::move(queue);
        m_fence = std::move(fence);
        m_fenceEvent = std::move(fenceEvent);

        return S_OK;
    }

    HRESULT CommandQueue::Signal(uint64_t& outFenceValue)
    {
        FS_RETURN_IF_FAILED(m_queue->Signal(m_fence.Get(), outFenceValue));
        m_nextFenceValue++;
        return S_OK;
    }
}