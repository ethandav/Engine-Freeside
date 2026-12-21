#pragma once

#include "D3D12DescriptorAllocation.h"

#include <Windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <wrl/client.h>
#include <vector>
#include <Mutex>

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
        D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(uint32_t index) const;
        D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(uint32_t index) const;
        void Retire(DescriptorAllocation allocation, uint64_t graphicsFence, uint64_t computeFence);
        void CollectGarbage(uint64_t completeGraphicsFence, uint64_t completedComputeFence);
        ID3D12DescriptorHeap* GetNativeHeap() const
        {
            return m_heap.Get();
        }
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
        std::mutex m_mutex;
    };
}