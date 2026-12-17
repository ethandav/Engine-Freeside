#pragma once

#include "RHI.h"
#include "D3D12CommandQueue.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <stdexcept>

class D3D12Device final : public RHI::IDevice
{
public:
	bool Initialize();
private:
	void CreateDXGIFactory();
	void CreateDXGIAdapter();
	void CreateD3D12Device();
	void CreateCommandQueues();

	Microsoft::WRL::ComPtr<ID3D12Device> m_device;
	Microsoft::WRL::ComPtr<IDXGIFactory7> m_factory;
	Microsoft::WRL::ComPtr<IDXGIAdapter1> m_hardwareAdapter;

	D3D12CommandQueue m_graphicsQueue = {};
	D3D12CommandQueue m_computeQueue = {};
	D3D12CommandQueue m_copyQueue = {};
};