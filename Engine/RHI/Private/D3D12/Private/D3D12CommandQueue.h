#pragma once

#include <wrl/client.h>
#include <d3d12.h>
#include <stdint.h>

class D3D12CommandQueue
{
public:
	D3D12CommandQueue() {};
	D3D12CommandQueue(const D3D12CommandQueue&) = delete;
	D3D12CommandQueue& operator=(const D3D12CommandQueue&) = delete;
	HRESULT Initialize(ID3D12Device* device, D3D12_COMMAND_LIST_TYPE listType);
private:
	class D3D12FenceEvent
	{
	public:
		D3D12FenceEvent()
		{
			m_handle = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		}

		~D3D12FenceEvent()
		{
			if (m_handle)
			{
				CloseHandle(m_handle);
			}
		}

		D3D12FenceEvent(const D3D12FenceEvent&) = delete;
		D3D12FenceEvent& operator=(const D3D12FenceEvent&) = delete;

		HANDLE Get() const
		{
			return m_handle;
		}

	private:
		HANDLE m_handle = nullptr;
	};

	Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_queue;
	Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;
	D3D12FenceEvent m_fenceEvent = {};
	uint64_t m_fenceValue = 1;
};