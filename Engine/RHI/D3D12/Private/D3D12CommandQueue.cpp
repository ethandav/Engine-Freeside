#include "D3D12CommandQueue.h"

HRESULT D3D12CommandQueue::Initialize(ID3D12Device* device, D3D12_COMMAND_LIST_TYPE listType)
{
    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Type = listType;
    return device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_queue));
}
