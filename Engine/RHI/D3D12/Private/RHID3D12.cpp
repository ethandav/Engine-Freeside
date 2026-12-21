#include "RHID3D12.h"
#include "D3D12Device.h"

#include <cstdio>

namespace FS::RHI::D3D12
{
	std::unique_ptr<RHI::IDevice> CreateDevice()
	{
		std::unique_ptr<Device> device(new Device());
		const HRESULT hr = device->Initialize();
		if (FAILED(hr))
		{
			std::fprintf(stderr, "D3D12 device initialization failed: 0x%08X\n", static_cast<unsigned int>(hr));
			return nullptr;
		}

		return device;
	}
}