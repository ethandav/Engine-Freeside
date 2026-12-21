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
                slot = heap.Allocate();
                ASSERT_TRUE(slot.IsValid()) << "Allocation " << i;
                ASSERT_LT(slot.index, Capacity);
            }
            ASSERT_FALSE(heap.Allocate().IsValid());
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
}
