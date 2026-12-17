#pragma once

#include "RHI.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <stdexcept>

#include "D3D12CommandQueue.h"

class D3D12Device final : public RHI::IDevice
{
public:
	D3D12Device() = default;
	~D3D12Device() override = default;
	D3D12Device(const D3D12Device&) = delete;
	D3D12Device& operator=(const D3D12Device&) = delete;
	HRESULT Initialize();
private:
	HRESULT CreateDXGIFactory();
	HRESULT SelectAdapter();
	HRESULT CreateD3D12Device();
	HRESULT CreateCommandQueues();

	Microsoft::WRL::ComPtr<ID3D12Device> m_device;
	Microsoft::WRL::ComPtr<IDXGIFactory7> m_factory;
	Microsoft::WRL::ComPtr<IDXGIAdapter1> m_hardwareAdapter;

	D3D12CommandQueue m_graphicsQueue = {};
	D3D12CommandQueue m_computeQueue = {};
	D3D12CommandQueue m_copyQueue = {};
};