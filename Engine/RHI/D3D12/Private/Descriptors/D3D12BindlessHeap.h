#pragma once

#include "D3D12DescriptorAllocation.h"

#include <Windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <wrl/client.h>
#include <vector>
#include <mutex>

namespace FS::RHI::D3D12
{
    class BindlessHeap final
    {
    public:
        BindlessHeap() = default;
        ~BindlessHeap() = default;
        BindlessHeap(const BindlessHeap&) = delete;
        BindlessHeap& operator=(const BindlessHeap&) = delete;
        HRESULT Initialize(ID3D12Device10* device, uint32_t capacity);
        [[nodiscard]] DescriptorAllocation Allocate();
        D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(DescriptorAllocation allocation) const;
        D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(DescriptorAllocation allocation) const;
        void Retire(DescriptorAllocation allocation, uint64_t graphicsFence, uint64_t computeFence);
        void CollectGarbage(uint64_t completedGraphicsFence, uint64_t completedComputeFence);
        ID3D12DescriptorHeap* GetNativeHeap() const
        {
            return m_heap.Get();
        }
    private:
        // Caller must hold m_mutex.
        [[nodiscard]] bool IsAllocationValidLocked(DescriptorAllocation allocation) const noexcept;
        void ReclaimSlot(uint32_t index);
    private:
        enum class SlotState : uint8_t
        {
            Free,
            Allocated,
            Retired
        };
        struct PendingRelease
        {
            uint32_t index;
            uint64_t graphicsFence;
            uint64_t computeFence;
        };
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_heap;
        uint32_t m_capacity = 0;
        uint32_t m_descriptorSize = 0;
        D3D12_CPU_DESCRIPTOR_HANDLE m_cpuStart = {};
        D3D12_GPU_DESCRIPTOR_HANDLE m_gpuStart = {};
        std::vector<uint32_t> m_freeList;
        std::vector<uint32_t> m_generations;
        std::vector<SlotState> m_states;
        std::vector<PendingRelease> m_pendingReleases;
        mutable std::mutex m_mutex;
    };
}