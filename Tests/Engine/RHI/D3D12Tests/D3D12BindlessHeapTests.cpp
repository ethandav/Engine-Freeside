#include "D3D12TestFixture.h"
#include "Descriptors/D3D12BindlessHeap.h"

#include <array>
#include <cstdint>
#include <cstdlib>

namespace
{
    using FS::RHI::D3D12::DescriptorAllocation;

    class BindlessHeapTests : public D3D12TestFixture
    {
    protected:
        static constexpr uint32_t Capacity = 8;
        static constexpr uint64_t Graphics = 17;
        static constexpr uint64_t Compute = 43;

        FS::RHI::D3D12::BindlessHeap heap;
        DescriptorAllocation slot{};
        std::array<DescriptorAllocation, Capacity> slots{};

        void SetUp() override
        {
            ASSERT_NO_FATAL_FAILURE(D3D12TestFixture::SetUp());
            ASSERT_HRESULT_SUCCEEDED(heap.Initialize(m_device.Get(), Capacity));
        }

        // Keep every other slot live so only this slot can be recycled.
        void FillHeap()
        {
            for (uint32_t i = 0; i < Capacity; ++i)
            {
                slots[i] = heap.Allocate();
                ASSERT_TRUE(slots[i].IsValid()) << "Allocation " << i;
                ASSERT_LT(slots[i].index, Capacity);
            }

            slot = slots.back();

            ASSERT_FALSE(heap.Allocate().IsValid());
        }

        void ExpectRecycled(const DescriptorAllocation& original)
        {
            const DescriptorAllocation recycled = heap.Allocate();

            ASSERT_TRUE(recycled.IsValid());
            EXPECT_EQ(recycled.index, original.index);
            EXPECT_EQ(recycled.generation, original.generation + 1u);
        }
    };

    TEST_F(BindlessHeapTests, Initialize)
    {
        ID3D12DescriptorHeap* nativeHeap = heap.GetNativeHeap();
        ASSERT_NE(nativeHeap, nullptr);

        const D3D12_DESCRIPTOR_HEAP_DESC desc = nativeHeap->GetDesc();
        EXPECT_EQ(desc.Type, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        EXPECT_EQ(desc.NumDescriptors, Capacity);
        EXPECT_EQ(desc.Flags, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE);
    }

    TEST_F(BindlessHeapTests, FirstAllocationReturnsIndexZero)
    {
        const DescriptorAllocation first = heap.Allocate();
        ASSERT_TRUE(first.IsValid());
        EXPECT_EQ(first.index, 0u);
    }

    TEST_F(BindlessHeapTests, SequentialAllocationsReturnUniqueIndices)
    {
        std::array<bool, Capacity> seen{};
        for (uint32_t i = 0; i < Capacity; ++i)
        {
            const DescriptorAllocation allocation = heap.Allocate();
            ASSERT_TRUE(allocation.IsValid());
            ASSERT_LT(allocation.index, Capacity);
            EXPECT_FALSE(seen[allocation.index]) << "Duplicate index " << allocation.index;
            seen[allocation.index] = true;
        }
    }

    TEST_F(BindlessHeapTests, ExhaustionReturnsInvalidAllocation)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, RetireKeepsSlotUnavailable)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    // Synthetic fence values exercise recycling without submitting GPU work.
    TEST_F(BindlessHeapTests, IncompleteGraphicsFenceBlocksReuse)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);
        heap.CollectGarbage(Graphics - 1, Compute + 1);
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, IncompleteComputeFenceBlocksReuse)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);
        heap.CollectGarbage(Graphics + 1, Compute - 1);
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, CompletedFencesReturnSlotExactlyOnce)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);
        heap.CollectGarbage(Graphics, Compute);
        heap.CollectGarbage(Graphics, Compute);

        const DescriptorAllocation recycled = heap.Allocate();
        ASSERT_TRUE(recycled.IsValid());
        EXPECT_EQ(recycled.index, slot.index);
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, ReallocationIncrementsGeneration)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);
        heap.CollectGarbage(Graphics + 1, Compute + 1);

        const DescriptorAllocation recycled = heap.Allocate();
        ASSERT_TRUE(recycled.IsValid());
        ASSERT_EQ(recycled.index, slot.index);
        EXPECT_EQ(recycled.generation, slot.generation + 1u);
    }

#ifndef NDEBUG
    void RedirectAssertionOutput()
    {
#ifdef _MSC_VER
        _set_error_mode(_OUT_TO_STDERR);
#endif
    }
#endif

    TEST_F(BindlessHeapTests, DoubleRetirementIsRejected)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);
#ifndef NDEBUG
        EXPECT_DEATH({
            RedirectAssertionOutput();
            heap.Retire(slot, 0, 0);
        }, "Invalid descriptor retirement");
#else
        heap.Retire(slot, 0, 0);
#endif
        heap.CollectGarbage(0, 0);
        ASSERT_FALSE(heap.Allocate().IsValid());
        heap.CollectGarbage(Graphics, Compute);
        const DescriptorAllocation recycled = heap.Allocate();
        ASSERT_TRUE(recycled.IsValid());
        EXPECT_EQ(recycled.index, slot.index);
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, StaleAllocationCannotRetireNewOwner)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);
        heap.CollectGarbage(Graphics, Compute);
        const DescriptorAllocation current = heap.Allocate();
        ASSERT_TRUE(current.IsValid());
        ASSERT_EQ(current.index, slot.index);
        ASSERT_NE(current.generation, slot.generation);

#ifndef NDEBUG
        EXPECT_DEATH({
            RedirectAssertionOutput();
            heap.Retire(slot, Graphics, Compute);
        }, "Invalid descriptor retirement");
#else
        heap.Retire(slot, Graphics, Compute);
#endif
        heap.CollectGarbage(Graphics, Compute);
        ASSERT_FALSE(heap.Allocate().IsValid());

        heap.Retire(current, Graphics + 1, Compute + 1);
        heap.CollectGarbage(Graphics + 1, Compute + 1);
        const DescriptorAllocation next = heap.Allocate();
        ASSERT_TRUE(next.IsValid());
        EXPECT_EQ(next.index, current.index);
        EXPECT_EQ(next.generation, current.generation + 1u);
    }

    TEST_F(BindlessHeapTests, BothIncompleteFencesBlockReuse)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());

        heap.Retire(slot, Graphics, Compute);
        heap.CollectGarbage(Graphics - 1, Compute - 1);

        ASSERT_FALSE(heap.Allocate().IsValid());

        heap.CollectGarbage(Graphics, Compute);

        ASSERT_NO_FATAL_FAILURE(ExpectRecycled(slot));
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, EmptyPendingReleasesHaveNoEffect)
    {
        heap.CollectGarbage(0, 0);
        heap.CollectGarbage(Graphics, Compute);

        ASSERT_NO_FATAL_FAILURE(FillHeap());

        heap.CollectGarbage(Graphics + 1, Compute + 1);

        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, ZeroFenceValuesAllowImmediateCollection)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());

        heap.Retire(slot, 0, 0);
        heap.CollectGarbage(0, 0);

        ASSERT_NO_FATAL_FAILURE(ExpectRecycled(slot));
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, OutOfOrderCompletionReclaimsReadySlot)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());

        heap.Retire(slots[0], Graphics + 1, Compute);
        heap.Retire(slots[1], Graphics, Compute);

        heap.CollectGarbage(Graphics, Compute);

        ASSERT_NO_FATAL_FAILURE(ExpectRecycled(slots[1]));
        ASSERT_FALSE(heap.Allocate().IsValid());

        heap.CollectGarbage(Graphics + 1, Compute);

        ASSERT_NO_FATAL_FAILURE(ExpectRecycled(slots[0]));
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, AllPendingReleasesReclaimedInSingleCollection)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());

        for (const DescriptorAllocation& allocation : slots)
        {
            heap.Retire(allocation, Graphics, Compute);
        }

        heap.CollectGarbage(Graphics, Compute);

        std::array<bool, Capacity> seen{};
        std::array<uint32_t, Capacity> generations{};

        for (const DescriptorAllocation& allocation : slots)
        {
            generations[allocation.index] = allocation.generation;
        }

        for (uint32_t i = 0; i < Capacity; ++i)
        {
            const DescriptorAllocation recycled = heap.Allocate();

            ASSERT_TRUE(recycled.IsValid()) << "Allocation " << i;
            ASSERT_LT(recycled.index, Capacity);

            EXPECT_FALSE(seen[recycled.index])
                << "Duplicate index " << recycled.index;

            EXPECT_EQ(recycled.generation,
                    generations[recycled.index] + 1u);

            seen[recycled.index] = true;
        }

        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, MixedFenceCompletionReclaimsOnlyReadySlots)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());

        heap.Retire(slots[0], Graphics,     Compute);
        heap.Retire(slots[1], Graphics + 1, Compute);
        heap.Retire(slots[2], Graphics,     Compute + 1);
        heap.Retire(slots[3], Graphics,     Compute);

        heap.CollectGarbage(Graphics, Compute);

        const DescriptorAllocation first = heap.Allocate();
        const DescriptorAllocation second = heap.Allocate();

        ASSERT_TRUE(first.IsValid());
        ASSERT_TRUE(second.IsValid());

        EXPECT_NE(first.index, second.index);

        EXPECT_TRUE(
            first.index == slots[0].index ||
            first.index == slots[3].index);

        EXPECT_TRUE(
            second.index == slots[0].index ||
            second.index == slots[3].index);

        ASSERT_FALSE(heap.Allocate().IsValid());

        // Graphics catches up.
        heap.CollectGarbage(Graphics + 1, Compute);

        ASSERT_NO_FATAL_FAILURE(ExpectRecycled(slots[1]));
        ASSERT_FALSE(heap.Allocate().IsValid());

        // Compute catches up.
        heap.CollectGarbage(Graphics + 1, Compute + 1);

        ASSERT_NO_FATAL_FAILURE(ExpectRecycled(slots[2]));
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, RepeatedRecyclingIncrementsGenerationExactlyOnce)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());

        constexpr uint32_t Cycles = 100;

        DescriptorAllocation current = slot;

        for (uint32_t i = 0; i < Cycles; ++i)
        {
            SCOPED_TRACE(i);

            const uint64_t graphicsFence = Graphics + i;
            const uint64_t computeFence = Compute + i;

            heap.Retire(current, graphicsFence, computeFence);

            heap.CollectGarbage(graphicsFence - 1, computeFence);
            ASSERT_FALSE(heap.Allocate().IsValid());

            heap.CollectGarbage(graphicsFence, computeFence);
            heap.CollectGarbage(graphicsFence, computeFence);

            const DescriptorAllocation recycled = heap.Allocate();

            ASSERT_TRUE(recycled.IsValid());
            ASSERT_EQ(recycled.index, current.index);
            ASSERT_EQ(recycled.generation, current.generation + 1u);

            ASSERT_FALSE(heap.Allocate().IsValid());

            current = recycled;
        }

        EXPECT_EQ(current.generation, slot.generation + Cycles);
    }

    TEST_F(BindlessHeapTests, ReinitializationIsRejected)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());

        ID3D12DescriptorHeap* originalHeap = heap.GetNativeHeap();

        EXPECT_TRUE(FAILED(heap.Initialize(m_device.Get(), Capacity)));

        EXPECT_EQ(heap.GetNativeHeap(), originalHeap);
        EXPECT_FALSE(heap.Allocate().IsValid());

        heap.Retire(slot, Graphics, Compute);
        heap.CollectGarbage(Graphics, Compute);

        ASSERT_NO_FATAL_FAILURE(ExpectRecycled(slot));
        EXPECT_FALSE(heap.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, InitializeRejectsNullDevice)
    {
        FS::RHI::D3D12::BindlessHeap fresh;
        EXPECT_EQ(fresh.Initialize(nullptr, Capacity), E_INVALIDARG);
        EXPECT_EQ(fresh.GetNativeHeap(), nullptr);
        EXPECT_FALSE(fresh.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, InitializeRejectsZeroCapacity)
    {
        FS::RHI::D3D12::BindlessHeap fresh;
        EXPECT_EQ(fresh.Initialize(m_device.Get(), 0), E_INVALIDARG);
        EXPECT_EQ(fresh.GetNativeHeap(), nullptr);
        EXPECT_FALSE(fresh.Allocate().IsValid());
    }

    TEST_F(BindlessHeapTests, HandlesAreOffsetByIndexTimesIncrement)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());

        ID3D12DescriptorHeap* nativeHeap = heap.GetNativeHeap();
        const SIZE_T cpuStart = nativeHeap->GetCPUDescriptorHandleForHeapStart().ptr;
        const UINT64 gpuStart = nativeHeap->GetGPUDescriptorHandleForHeapStart().ptr;
        const UINT increment = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        for (const DescriptorAllocation& allocation : slots)
        {
            SCOPED_TRACE(allocation.index);
            EXPECT_EQ(allocation.type, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            EXPECT_EQ(heap.GetCPUHandle(allocation).ptr, cpuStart + static_cast<SIZE_T>(allocation.index) * increment);
            EXPECT_EQ(heap.GetGPUHandle(allocation).ptr, gpuStart + static_cast<UINT64>(allocation.index) * increment);
        }
    }

#if defined(_DEBUG)
    // Handle validation is compiled only into _DEBUG builds of BindlessHeap.
    TEST_F(BindlessHeapTests, StaleAllocationCannotGetCPUHandle)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);

        EXPECT_DEATH({
            RedirectAssertionOutput();
            (void)heap.GetCPUHandle(slot);
        }, "Invalid or stale CPU descriptor allocation");
    }

    TEST_F(BindlessHeapTests, StaleAllocationCannotGetGPUHandle)
    {
        ASSERT_NO_FATAL_FAILURE(FillHeap());
        heap.Retire(slot, Graphics, Compute);
        heap.CollectGarbage(Graphics, Compute);
        const DescriptorAllocation current = heap.Allocate();
        ASSERT_EQ(current.index, slot.index);

        EXPECT_DEATH({
            RedirectAssertionOutput();
            (void)heap.GetGPUHandle(slot);
        }, "Invalid or stale GPU descriptor allocation");
    }
#endif
}
