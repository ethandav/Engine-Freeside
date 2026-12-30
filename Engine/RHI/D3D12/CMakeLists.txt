fs_add_module(RHI_D3D12)

target_sources(RHI_D3D12 PRIVATE
    Private/RHID3D12.cpp
    Private/D3D12Device.h
    Private/D3D12Device.cpp
    Private/D3D12CommandQueue.h
    Private/D3D12CommandQueue.cpp
    Private/Descriptors/D3D12BindlessHeap.h
    Private/Descriptors/D3D12BindlessHeap.cpp
    Private/Descriptors/D3D12DescriptorAllocation.h
    Private/Descriptors/D3D12DescriptorManager.h
    Private/Descriptors/D3D12DescriptorManager.cpp
)

fs_group_sources(RHI_D3D12)

target_link_libraries(RHI_D3D12
    PUBLIC
        RHI
    PRIVATE
        FS_AGILITY_SDK
        d3d12
        dxgi
        dxguid
)
