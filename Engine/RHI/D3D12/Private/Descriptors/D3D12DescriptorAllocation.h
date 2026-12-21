#pragma once

#include <stdint.h>
#include <d3d12.h>

namespace FS::RHI::D3D12
{
    struct DescriptorAllocation
    {
        static constexpr uint32_t InvalidIndex = UINT32_MAX;
        uint32_t index = InvalidIndex;
        uint32_t generation = 0;
        D3D12_DESCRIPTOR_HEAP_TYPE type = {};

        bool IsValid() const noexcept
        {
            return index != InvalidIndex;
        }
    };
}