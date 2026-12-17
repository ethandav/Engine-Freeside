#include <wrl.h>
#include <d3d12.h>
#include <stdint.h>

class D3D12CommandQueue
{
public:
	HRESULT Initialize(ID3D12Device* device, D3D12_COMMAND_LIST_TYPE listType);
private:
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_queue;
	Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;
	HANDLE m_fenceEvent = nullptr;
	uint64_t m_fenceValue = 1;
};