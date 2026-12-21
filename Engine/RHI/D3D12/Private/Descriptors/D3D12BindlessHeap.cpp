#include "D3D12BindlessHeap.h"
#include "Windows/WindowsError.h"

#include <cassert>

namespace FS::RHI::D3D12
{
    HRESULT BindlessHeap::Initialize(ID3D12Device10* device, uint32_t capacity)
    {
        if(m_heap != nullptr)
        {
            return E_UNEXPECTED;
        }

        if(device == nullptr)
        {
            return E_INVALIDARG;
        }

        if(capacity == 0)
        {
            return E_INVALIDARG;
        }

        D3D12_DESCRIPTOR_HEAP_DESC desc = {};
        desc.NumDescriptors = capacity;
        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        desc.NodeMask = 0;

        FS_RETURN_IF_FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_heap)));

        m_capacity = capacity;
        m_descriptorSize = device->GetDescriptorHandleIncrementSize(desc.Type);
        m_cpuStart = m_heap->GetCPUDescriptorHandleForHeapStart();
        m_gpuStart = m_heap->GetGPUDescriptorHandleForHeapStart();
        m_freeList.reserve(capacity);
        m_generations.resize(capacity, 1);
        m_states.resize(capacity, SlotState::Free);

        for(uint32_t i = capacity; i > 0; --i)
        {
            m_freeList.push_back(i - 1);
        }

        return S_OK;
    }

    DescriptorAllocation BindlessHeap::Allocate()
    {
        std::scoped_lock lock(m_mutex);

        if(m_freeList.empty())
        {
            return {};
        }

        const uint32_t index = m_freeList.back();
        m_freeList.pop_back();
        assert(m_states[index] == SlotState::Free);
        m_states[index] = SlotState::Allocated;
        return DescriptorAllocation{
            index,
            m_generations[index],
            D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
        };
    }

    bool BindlessHeap::IsAllocationValidLocked(DescriptorAllocation allocation) const noexcept
    {
        return allocation.index < m_capacity && m_states[allocation.index] == SlotState::Allocated && m_generations[allocation.index] == allocation.generation;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE BindlessHeap::GetCPUHandle(DescriptorAllocation allocation) const
    {
#if defined(_DEBUG)
        {
            std::scoped_lock lock(m_mutex);
            assert(IsAllocationValidLocked(allocation) && "Invalid or stale CPU descriptor allocation");
        }
#endif
        D3D12_CPU_DESCRIPTOR_HANDLE handle = m_cpuStart;
        handle.ptr += static_cast<SIZE_T>(allocation.index) * m_descriptorSize;
        
        return handle;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE BindlessHeap::GetGPUHandle(DescriptorAllocation allocation) const
    {
#if defined(_DEBUG)
        {
            std::scoped_lock lock(m_mutex);
            assert(IsAllocationValidLocked(allocation) && "Invalid or stale GPU descriptor allocation");
        }
#endif
        D3D12_GPU_DESCRIPTOR_HANDLE handle = m_gpuStart;
        handle.ptr += static_cast<UINT64>(allocation.index) * m_descriptorSize;
        
        return handle;
    }

    void BindlessHeap::Retire(DescriptorAllocation allocation, uint64_t graphicsFence, uint64_t computeFence)
    {
        std::scoped_lock lock(m_mutex);

        if(!IsAllocationValidLocked(allocation))
        {
            assert(false && "Invalid descriptor retirement");
            return;
        }

        m_pendingReleases.push_back({allocation.index, graphicsFence, computeFence});

        m_states[allocation.index] = SlotState::Retired;
    }

    void BindlessHeap::CollectGarbage(uint64_t completedGraphicsFence, uint64_t completedComputeFence)
    {
        std::scoped_lock lock(m_mutex);
        size_t i = 0;
        while(i < m_pendingReleases.size())
        {
            const PendingRelease& release = m_pendingReleases[i];
            if(release.graphicsFence > completedGraphicsFence || release.computeFence > completedComputeFence)
            {
                ++i; 
                continue;
            }
            ReclaimSlot(release.index);
            m_pendingReleases[i] = m_pendingReleases.back();
            m_pendingReleases.pop_back();
        }
    }

    void BindlessHeap::ReclaimSlot(uint32_t index)
    {
        assert(index < m_states.size());
        assert(m_states[index] == SlotState::Retired);
        assert(m_freeList.size() < m_states.size());

        ++m_generations[index];

        m_states[index] = SlotState::Free;
        m_freeList.push_back(index);
    }
}