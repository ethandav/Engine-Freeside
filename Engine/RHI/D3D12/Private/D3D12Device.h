#pragma once

#include "RHI.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <memory>

#include "D3D12CommandQueue.h"

namespace FS::RHI::D3D12
{
	class Device final : public RHI::IDevice
	{
	public:
		~Device() override = default;
		Device(const Device&) = delete;
		Device& operator=(const Device&) = delete;

		static constexpr D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_12_0;
	private:
		friend std::unique_ptr<RHI::IDevice> CreateDevice();
		Device() = default;
		HRESULT Initialize();
		HRESULT CreateDXGIFactory();
		HRESULT SelectAdapter();
		HRESULT CreateD3D12Device();
		HRESULT CreateCommandQueues();

		Microsoft::WRL::ComPtr<ID3D12Debug> m_debugController;
		Microsoft::WRL::ComPtr<ID3D12Device10> m_device;
		Microsoft::WRL::ComPtr<IDXGIFactory7> m_factory;
		Microsoft::WRL::ComPtr<IDXGIAdapter1> m_hardwareAdapter;

		CommandQueue m_graphicsQueue = {};
		CommandQueue m_computeQueue = {};
		CommandQueue m_copyQueue = {};
	};
}
