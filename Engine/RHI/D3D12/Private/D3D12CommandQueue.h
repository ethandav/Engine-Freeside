#pragma once

#include "Core/Windows/UniqueHandle.h"

#include <wrl/client.h>
#include <d3d12.h>
#include <stdint.h>

namespace FS::RHI::D3D12
{
	class CommandQueue
	{
	public:
		CommandQueue() {}
		CommandQueue(const CommandQueue&) = delete;
		CommandQueue& operator=(const CommandQueue&) = delete;
		HRESULT Initialize(ID3D12Device* device, D3D12_COMMAND_LIST_TYPE listType);
		HRESULT Signal(uint64_t& outFenceValue);
	private:
		Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_queue;
		Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;
		FS::Windows::UniqueHandle m_fenceEvent;
		uint64_t m_nextFenceValue = 1;
	};
}