#pragma once

#include "RHI.h"

#include <memory>

namespace RHID3D12
{
	[[nodiscard]]
	std::unique_ptr<RHI::IDevice> CreateDevice();
}