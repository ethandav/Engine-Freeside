#pragma once

#include "RHI.h"

#include <memory>

namespace FS::RHI::D3D12
{
	[[nodiscard]]
	std::unique_ptr<RHI::IDevice> CreateDevice();
}