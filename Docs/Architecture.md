# Freeside Engine: Renderer & RHI Architecture

| | |
|---|---|
| **Status** | Living document |
| **Scope** | Build system, module architecture, RHI and D3D12 backend, render graph, renderer, runtime, tooling, milestones |
| **Primary platform** | Windows, Direct3D 12 (Vulkan planned) |
| **Last updated** | 2026-12-21 |

---

## Table of contents

1. Goals and non-goals
2. Platform and hardware baseline
3. Foundational conventions
4. Build system
5. Module architecture
6. Threading and frame pipelining
7. Core module
8. RHI interface
9. D3D12 backend
10. Shader system
11. Render graph
12. Renderer: scene representation
13. Renderer: geometry pipeline
14. Renderer: lighting, shadows and effects
15. Renderer: temporal, post-processing and output
16. Anatomy of a frame
17. Runtime and asset pipeline
18. Tooling, debugging and profiling
19. Testing strategy
20. Public API and SDK
21. Portability (Vulkan and Linux)
22. Milestones
23. Decision log
24. Appendix: current code vs. target

---

## 1. Goals and non-goals

### Goals
- **A production-grade architecture from the start.** Every milestone delivers components in their final architectural form. No throwaway demo paths that later need to be replaced.
- **Hard separation of layers.** Game code knows nothing about rendering techniques. The renderer knows nothing about D3D12. The RHI knows nothing about scenes.
- **GPU-driven rendering.** CPU cost does not scale with object count.
- **Bindless resources** throughout.
- **Scalable multithreading:** pipelined game and render threads, plus parallel command recording.
- **Debuggability:** validation-clean at all times, named GPU objects, per-pass GPU timings, crash diagnostics.
- **Testability:** every layer below the renderer is unit-tested; rendering output is covered by golden-image tests.

### Non-goals (for now)
- Hardware older than DirectX 12 Ultimate.
- Mobile and tile-based GPUs.
- A full editor (planned later; the architecture must not prevent it).
- Multi-GPU / linked adapters.

---

## 2. Platform and hardware baseline

| Item | Requirement | Rationale |
|---|---|---|
| OS | Windows 10 21H2+ / Windows 11 | Agility SDK support, DirectStorage |
| Graphics API | Direct3D 12 via **Agility SDK** (shipped with the app) | Latest D3D12 features independent of OS version |
| Feature level | **12_2 (DirectX 12 Ultimate)** | Guarantees mesh shaders, DXR 1.1, VRS tier 2, sampler feedback and SM 6.5+ |
| Shader model | **6.6 minimum**; target 6.8 where available | 6.6 is required for `ResourceDescriptorHeap[]` bindless |
| Resource binding | **Tier 3** | Full bindless |
| Barriers | **Enhanced barriers** required | Modern, Vulkan-like barrier model |
| Architecture | x64 only | |
| Reference GPUs (min spec) | NVIDIA RTX 2060 / AMD RX 6600 / Intel Arc A580 class | All support 12_2 |

Device creation **fails cleanly** with a clear message if any requirement isn't met. There are no fallback paths for older hardware.

---

## 3. Foundational conventions

| Area | Convention |
|---|---|
| **Coordinate system** | Right-handed, **Y-up**, −Z forward (view space). *Proposed; lock it before M4.* |
| **Units** | 1 unit = 1 meter |
| **Depth** | **Reverse-Z** with infinite far plane, 32-bit float depth |
| **Color pipeline** | Linear, scene-referred HDR internally. Tonemapping and output transform only at the end. sRGB textures decoded on sample |
| **Matrices** | Column vectors, column-major storage in shader constants (HLSL compiled with `-Zpc`); one convention in C++ and HLSL |
| **Namespaces** | `FS` (root), `FS::RHI`, `FS::RHI::D3D12`, `FS::RenderGraph`, `FS::Renderer`, `FS::Windows` |
| **Header paths** | Every module's public headers live in `Public/<Module>/`, so includes are always qualified, e.g. `"RHI/Device.h"`, `"Core/Log.h"` |
| **Error handling** | No exceptions (compile with exceptions disabled in engine code). See §7.3 |
| **Ownership** | RAII everywhere. `ComPtr` only inside the D3D12 backend. `std::unique_ptr` for owned polymorphic objects. Handles for GPU resources |
| **Naming** | Types `PascalCase`, functions `PascalCase`, members `m_camelCase`, constants `kPascalCase`, macros `FS_UPPER_CASE` |
| **Strings** | UTF-8 `std::string` internally; convert to UTF-16 only at OS boundaries |
| **Debug names** | Every GPU object gets a debug name at creation |

---

## 4. Build system

### 4.1 Tooling
- **CMake** (target-based, 3.28+) is the single source of truth. Visual Studio solutions and Ninja builds are generated and never committed.
- **CMakePresets.json** defines toolchains:
  - `vs2026`: Visual Studio 2026 generator, multi-configuration (daily development).
  - `ninja-msvc`: Ninja Multi-Config with `cl` (fast command-line and CI builds).
  - `ninja-clangcl`: Ninja with `clang-cl` (second compiler in CI).
  - Later: `ninja-icx` (Intel ICX), `linux-clang` (with the Vulkan backend).
- **Dependencies** via `FetchContent`, pinned by version and SHA-256 hash, or vcpkg manifest mode for larger libraries.

### 4.2 Configurations

| Config | Optimization | Asserts | Debug info | Dev tooling | LTCG | Purpose |
|---|---|---|---|---|---|---|
| **Debug** | Off | ✅ | Full | ✅ | ❌ | Stepping through code |
| **Development** | Full | ✅ | Full | ✅ | ❌ | **Daily driver** |
| **Profile** | Full | ❌ | Full | Profiling markers only | ✅ | Performance measurement |
| **Shipping** | Full | ❌ | PDBs kept, not shipped | ❌ | ✅ | Release |

Global defines: `FS_BUILD_DEBUG`, `FS_BUILD_DEVELOPMENT`, `FS_BUILD_PROFILE`, `FS_BUILD_SHIPPING`, `FS_ENABLE_ASSERTS`, `FS_ENABLE_DEV_TOOLS`.

Debug-layer and GPU-validation toggles are **runtime switches** (command line and CVars), available in every non-Shipping configuration.

### 4.3 Compiler settings (first-party code)
- MSVC-style front end (`cl`, `clang-cl`, ICX on Windows): `/W4 /WX /permissive- /Zc:preprocessor /Zc:__cplusplus /utf-8 /MP /external:anglebrackets /external:W0`.
- GNU-style front end (later, Linux): `-Wall -Wextra -Werror`.
- C++20 (move to C++23 when all toolchains support `std::expected` well).
- `WIN32_LEAN_AND_MEAN`, `NOMINMAX` and `UNICODE` defined via `target_compile_definitions(FS_Core PUBLIC ...)`, so every consumer gets them.
- Precompiled headers per large module; optional unity builds.

### 4.4 Conventions
- **Module helper functions** (`fs_add_module`, `fs_add_executable`, `fs_add_test`) apply the layout, compiler settings, folders and Agility SDK handling uniformly.
- **Only `target_*` commands**, never directory-wide ones like `add_compile_definitions`.
- **Output directories** live under `${CMAKE_BINARY_DIR}/bin/<Config>`, so each build tree has its own outputs.
- **Agility SDK:** every executable gets the generated `D3D12SDKVersion` / `D3D12SDKPath` exports source and a post-build copy of `D3D12Core.dll` and `d3d12SDKLayers.dll` into `<exe>/D3D12/`. A `static_assert` in the backend checks that the `d3d12.h` header version matches the exported version.
- **Tests:** `gtest_discover_tests(... DISCOVERY_MODE PRE_TEST)` for every test executable.

---

## 5. Module architecture

### 5.1 Modules

| Module | Type | Depends on | Responsibility |
|---|---|---|---|
| `FS_Core` | static lib | — | Platform layer, logging, asserts, memory, containers, math, job system, CVars, profiling hooks |
| `FS_RHI` | static lib | Core | Backend-agnostic GPU interface. **No graphics API headers** |
| `FS_RHI_D3D12` | static lib | RHI (public), Agility SDK, D3D12MA, WinPixEventRuntime (private) | D3D12 implementation |
| `FS_ShaderSystem` | static lib | Core, RHI, DXC (private) | Shader compilation, permutations, shader cache, hot reload |
| `FS_RenderGraph` | static lib | Core, RHI | Frame graph: pass declaration, compilation, barriers, aliasing, scheduling. **No scene knowledge** |
| `FS_Renderer` | static lib | RenderGraph, ShaderSystem, RHI, Core | Scene representation, GPU scene, visibility, all render features |
| `FS_Runtime` | static lib | Renderer, Core | Engine object, world/entities, asset loading, game/render bridge. **The public face** |
| `FS_AssetPipeline` | static lib | Core, Runtime asset formats | Importers (glTF, FBX), texture compression, meshlet generation |
| `AssetCooker` | exe | AssetPipeline | CLI: raw assets → cooked runtime formats |
| `ShaderCooker` | exe | ShaderSystem | CLI: precompile all shader permutations |
| `Sandbox` | exe | Runtime (plus RHI for internal testing) | Engine-internal test application |
| `Editor` | exe | Runtime + editor modules | Later |
| `*Tests` | exe | per module | GoogleTest suites |

### 5.2 Dependency graph

```
Sandbox / Editor / Games
        │
     Runtime ──────────────────┐
        │                      │
     Renderer             AssetPipeline ◄── AssetCooker
     │      │                  │
RenderGraph ShaderSystem ◄─────┼──────────── ShaderCooker
     │      │                  │
     └──► RHI ◄── RHI_D3D12    │   (only executables link a concrete backend)
           │                   │
          Core ◄───────────────┘
```

**Rules (enforced by PUBLIC/PRIVATE linkage):**
- Renderer never includes backend headers. It only sees `FS::RHI`.
- `FS_RHI` never includes graphics API headers.
- RenderGraph has no knowledge of scenes, meshes or materials.
- Runtime never includes D3D12 headers.
- Executables choose the backend: `FS::RHI::D3D12::CreateDevice(desc)`.

### 5.3 Directory layout

```
Engine-Freeside/
├── CMakeLists.txt, CMakePresets.json, cmake/
├── Engine/
│   ├── Core/                 Public/Core/..., Private/... (Private/Windows/ for platform code)
│   ├── RHI/                  Public/RHI/...           (interface)
│   │   └── D3D12/            Public/RHI/D3D12/..., Private/...
│   ├── ShaderSystem/
│   ├── RenderGraph/
│   ├── Renderer/             Public/Renderer/..., Private/{Scene,Visibility,Geometry,Lighting,Shadows,Post,...}
│   └── Runtime/
├── Shaders/                  HLSL sources; Shared/ for C++/HLSL shared headers
├── Tools/                    AssetPipeline, AssetCooker, ShaderCooker
├── Apps/                     Sandbox, (Editor)
├── Tests/                    mirrors Engine/ (Tests/Engine/RHI/D3D12Tests, ...)
├── Content/                  source assets (Git LFS)
└── Docs/
```

### 5.4 Linking strategy
- Internally, every module is a **static library**.
- For SDK distribution (M9), modules are linked into a single **`Freeside.dll`** with an `FS_API` export macro on the public API. Add the macro from the start; it expands to nothing until then.

---

## 6. Threading and frame pipelining

### 6.1 Threads

| Thread | Responsibility |
|---|---|
| **Game thread** | Input, simulation, gameplay, animation, physics. Produces scene changes for frame N+1 |
| **Render thread** | Consumes scene changes, runs visibility setup, builds and compiles the render graph, coordinates parallel recording, submits to queues, presents |
| **Job workers** (N) | Parallel tasks for both game and render work: command list recording, culling setup, asset decoding |
| **IO / streaming** | DirectStorage requests and file IO completion |

### 6.2 Pipelining

```
           Frame N-1          Frame N            Frame N+1
Game:                                            [simulate N+1]
Render:                       [build/record N]
GPU:       [execute N-1]
```

- **Frames in flight:** 2 by default, configurable to 3.
- **Pacing:** the render thread waits on the swapchain's frame-latency waitable object before starting a frame, which bounds input latency. Hooks for NVIDIA Reflex / AMD Anti-Lag come later.
- **Game → render handoff:** the game thread never touches render objects. It enqueues **scene commands** (create/update/destroy proxy, camera, settings) into a double-buffered command queue that the render thread consumes at the start of the frame (§12.1).

### 6.3 Job system
- A fixed-size worker pool created at startup, where each worker has a **stable thread index** (0 = render thread, 1..N = workers, plus the game thread).
- The thread index selects per-thread state in RHI frame contexts, linear allocators and profiling buffers **without locks**.
- Task-graph API with dependencies and parallel-for. Fibers are an option later; the API shouldn't assume either.

---

## 7. Core module

### 7.1 Contents
- **Platform:** window creation, message pump, input, high-resolution timer, file system, dynamic library loading. Windows implementation in `Private/Windows/`.
- **Logging:** categories, levels, multiple sinks (console, debugger output, file, in-engine console). Thread-safe, formatted with `std::format`.
- **Asserts:** `FS_ASSERT`, `FS_VERIFY` and `FS_FATAL` (see §7.3).
- **Memory:** linear/frame allocators, pool allocators, allocation tracking with per-category budgets in development builds.
- **Containers:** STL with allocator support; small custom containers (handle pool, fixed vector, ring buffer) where needed.
- **Math:** SIMD vectors, matrices, quaternions, bounds (AABB, sphere, frustum), sharing types with HLSL headers where practical.
- **Job system** (§6.3).
- **CVars:** typed console variables, settable from the command line, config files and the in-engine console.
- **Profiling hooks:** CPU scopes forwarded to the chosen profiler (Tracy or in-house) and to PIX markers.
- **Windows utilities:** `UniqueHandle`, HRESULT helpers (`FS_RETURN_IF_FAILED`), UTF-8/UTF-16 conversion.

### 7.2 Thread-safety rule
All Core services are thread-safe unless their documentation says otherwise.

### 7.3 Error-handling policy

| Situation | Mechanism |
|---|---|
| Expected, recoverable failure (no suitable GPU, file missing, shader compile error) | Return a failure value (`nullptr`, invalid handle, result type) and log the reason |
| Programmer error (invalid handle, contract violation) | `FS_ASSERT`: breaks into the debugger if attached, otherwise aborts. Compiled out in Profile and Shipping |
| Unrecoverable runtime failure (device removed, out of memory) | `FS_FATAL` path: log diagnostics (including DRED data), then either a controlled shutdown or device recreation |
| HRESULTs | Only inside the D3D12 backend; converted at the RHI boundary |

---

## 8. RHI interface

### 8.1 Purpose and clients
The RHI is a thin, explicit, API-neutral GPU abstraction. Its clients are **RenderGraph, Renderer, ShaderSystem, tests and Sandbox**. Game code and SDK users don't use it directly (see §20 for extension tiers).

### 8.2 Design principles
1. **Thin and explicit.** Modeled on modern APIs (D3D12, Vulkan): explicit barriers, explicit queues, explicit synchronization.
2. **No state tracking in the RHI.** Resource states are owned by the render graph.
3. **Handles for resources, virtual interfaces for a few root objects.**
4. **Bindless only.** There is no slot-binding API.
5. **No graphics API types** in any public RHI header.

### 8.3 Object model

| Kind | Representation | Owned by |
|---|---|---|
| Device | `IDevice` (virtual), created by a backend factory | Caller (`unique_ptr`) |
| Swapchain | `ISwapchain` (virtual) | Caller (`unique_ptr`) |
| Command list | `ICommandList` (virtual), borrowed per frame | Device frame context |
| Buffer, Texture, Sampler, Pipeline, QueryPool | **Typed handles** | Device resource pools |
| GPU progress | `SyncPoint { QueueType, uint64 value }` | Value type |

**Handles:** 32-bit, made of index bits plus generation bits (proposed split: 20 + 12). Each handle type is a distinct type (`BufferHandle`, `TextureHandle`, ...). A default-constructed handle is invalid. Using a stale handle is caught by the generation check in development builds.

### 8.4 Descriptions

- **`DeviceDesc`:** adapter preference (HighPerformance / MinimumPower / Software), debug layer, GPU-based validation, break on validation error, GPU crash diagnostics (DRED), frames in flight, max worker threads.
- **`BufferDesc`:** size, stride (structured), usage flags (Vertex, Index, Constant, ShaderResource, UnorderedAccess, Indirect, CopySource, CopyDest, AccelerationStructure later), memory (GpuOnly, Upload, Readback), debug name.
- **`TextureDesc`:** dimension (1D/2D/3D/Cube), width, height, depth or array size, mip count, sample count, `Format`, usage flags (ShaderResource, UnorderedAccess, RenderTarget, DepthStencil), optional optimized clear value, debug name.
- **`SamplerDesc`:** filters, address modes, anisotropy, comparison function, LOD bias and clamps.
- **`GraphicsPipelineDesc`:** shader bytecode (amplification/mesh, or vertex; pixel), rasterizer, blend, depth/stencil state, render target formats, depth format, sample count, topology, debug name. **No input layout and no root signature.**
- **`ComputePipelineDesc`:** compute bytecode, debug name.
- **`Format`:** an engine-defined enum (no DXGI values) with a format-info table (block size, bits per pixel, depth/stencil/sRGB traits).

### 8.5 `IDevice` responsibilities

| Group | Responsibilities |
|---|---|
| Info | Backend, adapter info, capabilities, memory budget (local/non-local usage and budget), validation stats, device-lost state |
| Resource lifetime | Create/destroy buffers, textures, samplers, pipelines and query pools; set debug names. `Destroy*` is **safe at any time** (deferred release) |
| Bindless | Descriptor index for each view: buffer SRV/UAV, texture SRV (whole resource or subresource range), texture UAV (per mip), sampler |
| CPU access | Persistent mapping of Upload/Readback buffers; **transient upload allocation** for the current frame (CPU pointer + GPU address, aligned) |
| Frame | `BeginFrame` (pacing wait, reset frame slot, process deferred releases) and `EndFrame` (record per-queue fence values) |
| Commands | Acquire a command list for a queue type from the calling thread's pool; `Submit(lists, queue, waits)` returns a `SyncPoint` |
| Synchronization | GPU queue wait on a `SyncPoint`, CPU wait on a `SyncPoint`, `WaitIdle` |
| Swapchain | Create a swapchain for a native window |
| Timing | Timestamp frequency per queue, GPU/CPU clock calibration |

### 8.6 `ICommandList` responsibilities

| Group | Responsibilities |
|---|---|
| Barriers | Batched buffer, texture and global barriers using the RHI barrier vocabulary (§8.7) |
| Render passes | Begin/end with color targets and depth/stencil target, each with load/store ops and clear values; optional resolve targets |
| State | Pipeline, viewport(s), scissor(s), index buffer, stencil reference, blend factor, shading rate (VRS) |
| Bindless data | **Push constants** (up to the push-constant budget) and **per-pass constant buffer** (GPU address) |
| Work | Draw, DrawIndexed, DispatchMesh, Dispatch, plus indirect variants with count buffers (ExecuteIndirect) |
| Copy | Buffer→buffer, buffer→texture, texture→buffer (readback), texture→texture |
| Clears | Clear UAV (float/uint) |
| Queries | Timestamps, pipeline statistics (development), resolve query data |
| Debug | Begin/end named events and markers (PIX / RenderDoc / Insights compatible), GPU breadcrumbs |

A command list is recorded by **one thread** and submitted once.

### 8.7 Barrier vocabulary
Modeled on enhanced barriers and Vulkan Synchronization2, so the same vocabulary maps onto both backends:
- **Sync scope:** which pipeline stages must finish or wait (Draw, Vertex/Mesh shading, Pixel shading, Depth/stencil, Render target, Compute, Copy, Resolve, ExecuteIndirect, AllShading, All).
- **Access:** how the resource is used (VertexBuffer, IndexBuffer, ConstantBuffer, ShaderResource, UnorderedAccess, RenderTarget, DepthWrite, DepthRead, IndirectArgument, CopySource, CopyDest, Present, NoAccess, Common).
- **Texture layout:** Undefined, Common, RenderTarget, DepthStencilWrite, DepthStencilRead, ShaderResource, UnorderedAccess, CopySource, CopyDest, Present.
- **Subresource range** for textures (mips and array slices).
- **Discard flag** for transient or aliased resources (first use after aliasing).

The render graph computes all of these. Hand-written barriers only appear in tests and RHI-level utilities.

### 8.8 Synchronization model
- Each queue owns one monotonically increasing fence.
- `Submit` signals the next value and returns a `SyncPoint`.
- Cross-queue dependencies are GPU-side waits on `SyncPoint`s, e.g. async compute waits for the depth prepass.
- CPU waits happen only for frame pacing, readback and shutdown.

### 8.9 Threading contract

| Operation | Thread safety |
|---|---|
| Resource create/destroy, descriptor index queries, debug names | Any thread |
| Command list acquire and record | Any job thread with a registered thread index; one thread per list |
| Transient upload allocation | Any registered thread (per-thread allocators) |
| `Submit`, `BeginFrame`, `EndFrame`, swapchain `Present` / `Resize` | Render thread only |

### 8.10 Lifetime categories

| Lifetime | Examples | Released |
|---|---|---|
| Device | Queues, descriptor heaps, root signature, pools | Device destruction, after `WaitIdle` |
| Persistent | Buffers, textures, samplers, pipelines | Deferred: once the GPU passes the fence values recorded at `Destroy*` time |
| Per-frame | Command allocators, transient upload memory, per-frame query ranges | Bulk reset in `BeginFrame` when that frame slot's fences complete |
| Transient (graph) | Render graph textures and buffers | Aliased memory owned by the graph; reused every frame |

### 8.11 What is never exposed
Descriptor heaps and handles, root signatures, command allocators, fences, HRESULTs, `ID3D12*`/DXGI types, D3D12MA objects, D3D12 enums. A native-handle escape hatch (`GetNativeDevice`, etc.) exists for tools, interop and tests only.

---

## 9. D3D12 backend

### 9.1 Ownership tree

```
D3D12 Device  (implements FS::RHI::IDevice)
├── DXGI factory, adapter (IDXGIAdapter4), ID3D12Device10+     ← created first, destroyed last
├── Debug: debug layer, GPU-based validation, info queue callback (log + error counter), DRED settings
├── Capabilities (CheckFeatureSupport) + requirement gate
├── CommandQueue × 3 (Graphics, Compute, Copy)
│     └── ID3D12CommandQueue, ID3D12Fence, next value, timestamp frequency, debug name
├── MemoryAllocator (D3D12MA): pools for GPU-only, upload, readback; budget queries
├── DescriptorManager
│     ├── BindlessHeap  CBV/SRV/UAV, shader-visible (~1,000,000), free list + deferred free
│     ├── SamplerHeap   shader-visible (2,048), deduplicated by SamplerDesc
│     ├── RTVHeap       CPU-only, free list
│     └── DSVHeap       CPU-only, free list
├── GlobalRootSignature (graphics + compute)
├── ResourcePools (handle → entry, generational)
│     ├── Buffers   { resource, allocation, GPU VA, SRV/UAV indices, desc }
│     ├── Textures  { resource, allocation, SRV index, per-mip UAV indices, RTV/DSV slots, desc }
│     ├── Samplers  { sampler heap index }
│     ├── Pipelines { ID3D12PipelineState, type }
│     └── QueryPools
├── PipelineCache (disk-backed, keyed by desc + bytecode hash)
├── UploadChunkPool (persistently mapped upload heap chunks, 2–4 MB)
├── CommandListPool (reusable ID3D12GraphicsCommandList10 objects per queue type)
├── FrameContext × N
│     ├── per-queue fence values recorded at EndFrame
│     └── ThreadContext × (max threads)
│           ├── CommandAllocator pool per queue type
│           ├── Upload linear allocator (chunks from UploadChunkPool)
│           └── Query range allocator
├── DeferredReleaseQueue { object/allocation/descriptor slots, per-queue fence values }
└── Swapchains (IDXGISwapChain4, flip model, tearing support, HDR color space, latency waitable)
```

Member declaration order matches the tree above, so destruction runs in reverse: per-frame and pooled objects first, then queues, and the device last.

### 9.2 Device creation sequence
1. Enable the debug layer, GPU-based validation and DRED **if requested**. This must happen before any device exists in the process.
2. Create the DXGI factory, with the debug flag when debugging.
3. Select the adapter: enumerate by GPU preference and **skip software adapters**, unless the Software preference requests WARP explicitly.
4. Create the device at feature level 12_2 and query `ID3D12Device10` (Agility).
5. Check capabilities: SM ≥ 6.6, binding tier 3, enhanced barriers, mesh shaders. Fail with a precise message.
6. Set up the info queue: break on error and corruption if a debugger is attached; filter known-benign messages; register the callback that forwards to the log and increments the error counter.
7. Create queues, fences, descriptor heaps, the global root signature, the memory allocator and frame contexts.
8. Return the device through the factory. Any failure returns null and logs the HRESULT.

### 9.3 Bindless implementation

**Global root signature (one, shared by every pipeline):**

| Parameter | Type | Register | Purpose |
|---|---|---|---|
| 0 | Root constants (push-constant budget, proposed 16 × 32-bit) | b0 | Per-draw/dispatch data, mostly resource indices |
| 1 | Root CBV | b1 | Per-pass constants (from transient upload memory) |
| 2 | Root CBV | b2 | Per-view / per-frame constants |
| Flags | `CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED`, `SAMPLER_HEAP_DIRECTLY_INDEXED` | | Enables `ResourceDescriptorHeap[]` and `SamplerDescriptorHeap[]` |

Static samplers for the common cases (linear/point/aniso with wrap/clamp) are optional, purely as a convenience.

**Rules:**
- Descriptors are created at resource creation into **persistent** bindless slots, and freed only through the deferred release queue.
- Both shader-visible heaps are bound once when a command list is acquired, never by callers.
- RTVs and DSVs are created in CPU-only heaps and used only by render pass begin.
- Per-draw data never gets its own descriptor. It goes in root constants or in transient upload memory addressed by root CBVs, or by indices into structured buffers.

### 9.4 Memory
- **D3D12MA** for all allocations; committed resources only for swapchain images and special cases.
- **Budgets:** query local and non-local memory budgets each frame and expose them through `IDevice`; streaming systems react to over-budget conditions (§17.4).
- **Transient render graph memory:** dedicated heaps from which the graph places aliased resources (§11.4).
- **Upload paths:**
  - *Per-frame data* (constants, dynamic buffers): the thread's upload linear allocator, consumed directly by GPU reads.
  - *Asset uploads:* the copy queue, from staging memory or DirectStorage (§17.4), with fence-tracked completion and a graphics-queue wait before first use.
- **Readback:** readback heap buffers; results consumed N frames later to avoid stalls.

### 9.5 Per-frame / per-thread pools
`BeginFrame(slot i)`:
1. Wait for the swapchain latency object (pacing).
2. Wait until **every queue's** fence reaches the values recorded for slot i.
3. Reset every command allocator and upload allocator in slot i; return its chunks to the pool.
4. Process deferred releases whose fence values have completed.

Notes:
- A command allocator backs only one command list being recorded at a time, so each thread holds a **pool** of allocators per queue type.
- Command list objects themselves are pooled and reset against a fresh allocator when acquired.
- Upload chunk exhaustion pulls another chunk; the pool grows on demand and the high-water mark is reported in debug UI.

### 9.6 Pipelines
- Created from `GraphicsPipelineDesc` / `ComputePipelineDesc` using pipeline state streams, always with the global root signature.
- **Disk-backed pipeline cache** keyed by hash(desc + bytecode); creation is asynchronous-capable.
- **Pipeline precaching:** pipelines required by loaded materials are created during loading, never at first draw.

### 9.7 Swapchain
- Flip-model, tearing allowed (for VRR), frame-latency waitable object, back buffers registered as `TextureHandle`s.
- HDR: scRGB (FP16) or HDR10 (10-bit, ST.2084) color spaces chosen from display capabilities.
- Resize: `WaitIdle`, release back buffers, resize, re-register.

### 9.8 Diagnostics
- Info queue error and warning counters (exposed to tests).
- DRED auto-breadcrumbs and page-fault reporting; on device removal, log the removal reason and DRED output.
- Debug names on every object; PIX markers through WinPixEventRuntime.
- Optional vendor crash SDK integration (Aftermath, Radeon GPU Detective) behind a compile-time switch.

---

## 10. Shader system

- **Language:** HLSL, Shader Model 6.6+, compiled with **DXC** to DXIL (later also SPIR-V for Vulkan).
- **Shared headers:** `Shaders/Shared/*.h` are included by both C++ and HLSL for struct layouts (GPUScene data, push constant layouts, light structs), with a small macro layer for type differences.
- **Bindless conventions:** helper functions in a shared HLSL header for typed access to `ResourceDescriptorHeap[index]`; index constants have explicit names in push constant structs.
- **Permutations:** compile-time feature defines combined into a permutation key; permutations declared next to the shader; unused permutations never compiled.
- **Cache:** content-addressed bytecode cache (hash of source + includes + defines + compiler version). Shared between runtime compilation (Development) and the offline **ShaderCooker** (Shipping).
- **Hot reload:** in Development, file changes trigger recompilation of dependent permutations and recreation of affected pipelines at the next frame boundary.
- **Debug info:** shader PDBs stored alongside the cache for PIX and RenderDoc debugging.
- **Material shaders:** materials provide a surface function (inputs → BRDF parameters) that is inserted into engine-owned templates (visibility resolve, forward translucency). Shading models are engine-defined.

---

## 11. Render graph

### 11.1 Responsibilities
- The single owner of **frame structure**, **resource states** and **transient memory**.
- Declarative: features declare passes and their resource usage; the graph decides barriers, memory and scheduling.

### 11.2 API phases
1. **Setup:** each pass declares the resources it creates (transient), imports (persistent or external), reads and writes, along with the usage (SRV, UAV, render target, depth, copy, indirect args) and the queue preference (graphics or async compute).
2. **Compile:**
   - Build the dependency graph; **cull** passes whose outputs are unused.
   - Compute resource lifetimes; **alias** transient resources in placed-resource heaps.
   - Plan barriers using the RHI barrier vocabulary, including split barriers where beneficial, with discard on first use of aliased memory.
   - Schedule async compute passes and insert cross-queue `SyncPoint` waits.
   - Group passes into command lists for parallel recording.
3. **Execute:** record pass lambdas in parallel across job workers, then submit in dependency order.

### 11.3 Persistent and external resources
- **Imported resources** (swapchain back buffer, GPUScene buffers, shadow atlases) carry their state across frames. The graph records the final state of each frame.
- **History resources** (TAA history, exposure, previous depth and Hi-Z) are double-buffered, owned by the graph, and accessed as "previous frame" and "current frame".

### 11.4 Transient memory
- Heaps sized from the high-water mark, grown when needed, never shrunk during gameplay.
- Aliasing respects resource heap tier requirements; render targets and depth targets carry their optimized clear values.

### 11.5 Debugging
- Graphviz/JSON export of the compiled graph: passes, resources, lifetimes, barriers, queues.
- Per-pass GPU timestamps automatically wrapped around every pass.
- A "dump resource" debug view for visualizing any transient texture.

### 11.6 Extension point
The renderer exposes **pass hooks** at well-defined stages (after depth, after opaque, after lighting, before post, before UI) so that engine-internal features, and later SDK users, can add passes without bypassing the graph.

---

## 12. Renderer: scene representation

### 12.1 Game/render separation
- Game-side components own gameplay data. Their render-relevant subset is mirrored into **render proxies** owned by the renderer.
- Changes flow as **scene commands** (add/update/remove proxy, update transform, update material parameters), batched per frame and consumed by the render thread.
- Proxy types: mesh instance, light, decal, reflection probe, sky/atmosphere, fog volume, camera/view.

### 12.2 GPUScene
Persistent GPU buffers mirror the scene, with **sparse per-frame updates** of only what changed:
- **Instance buffer:** world transform, **previous-frame transform** (for motion vectors), bounds, mesh index, material index, flags, LOD info.
- **Mesh buffer:** meshlet ranges, LOD table, bounds.
- **Meshlet buffer:** vertex/triangle offsets, bounding sphere, normal cone.
- **Geometry buffers:** quantized vertex attributes and meshlet index data in large shared buffers (vertex pulling).
- **Material buffer:** parameters and **bindless texture indices**.
- **Light buffer:** all lights with type-specific data.

Updates are written into transient upload memory and scattered into the GPU buffers by a compute pass at the start of the frame.

### 12.3 Views
Every rendered viewpoint is a **view**: main camera, shadow cascades, local light shadow faces, reflection captures. Views share the same GPU-driven culling and drawing path; only their parameters and outputs differ.

---

## 13. Renderer: geometry pipeline

### 13.1 Representation
- Meshes are cooked offline into **meshlets** (≤ 64 vertices, ≤ 124 triangles) with bounding spheres and normal cones, plus a discrete **LOD chain**. Generated with meshoptimizer in the AssetCooker.
- Vertex data is quantized (positions in 16-bit relative to bounds, octahedral normals and tangents, 16-bit UVs).

### 13.2 GPU-driven culling
1. **Instance culling** (compute): frustum and distance culling, LOD selection by screen-space error.
2. **Meshlet culling** (amplification shader or compute): frustum, normal-cone backface and **Hi-Z occlusion**.
3. **Two-phase occlusion:**
   - Phase 1 draws what was visible last frame, tested against last frame's Hi-Z.
   - The Hi-Z pyramid is rebuilt from the phase 1 depth.
   - Phase 2 re-tests the culled items against the new Hi-Z and draws what newly became visible.
4. **Drawing:** mesh shaders driven by indirect dispatch arguments generated on the GPU. The CPU issues a constant number of indirect calls per view, independent of scene size.

### 13.3 Visibility buffer
- The geometry passes write a **visibility buffer** (instance ID + triangle ID, 64-bit or a 32-bit packed format) plus depth.
- **Material resolve:** compute passes classify screen tiles by material and shading model, reconstruct attributes from the visibility buffer, evaluate the material surface function and write a **thin G-buffer** (base color, normal, roughness/metal/AO, emissive, velocity).
- Lighting reads the G-buffer (§14).

*Implementation note:* the first geometry milestone may write the G-buffer directly from the mesh shader pixel stage using the same material surface functions. The visibility-buffer resolve then slots in between geometry and lighting without changing material or lighting code.

### 13.4 Other geometry
- **Skinned meshes:** compute skinning into per-frame vertex buffers, then the same meshlet path (meshlet bounds expanded conservatively).
- **Translucent geometry:** forward path, sorted, using the same GPUScene data (§14.6).
- **Terrain, vegetation and particles:** specialized producers that feed the same visibility and lighting stages. Later milestones.

---

## 14. Renderer: lighting, shadows and effects

### 14.1 Shading model
- Physically based: GGX specular with Smith height-correlated visibility, multi-scattering energy compensation, Lambert/Burley diffuse.
- Shading models: Default Lit, Unlit, Subsurface (later), Clear Coat (later), Hair and Cloth (later). The shading model ID is stored in the G-buffer.

### 14.2 Light culling
- **Clustered (froxel) light culling** in compute: per-cluster light index lists for point, spot and area lights (area lights later).
- The same cluster data is consumed by deferred lighting, forward translucency and volumetric fog.

### 14.3 Deferred lighting
- A compute-based lighting pass over G-buffer tiles, evaluating direct lighting, shadows, ambient (probes + AO) and reflections. Output is the HDR scene color.

### 14.4 Shadows
- **Directional:** cascaded shadow maps (4 cascades, stabilized, texel-snapped), rendered through the GPU-driven view path, filtered with PCF/PCSS.
- **Local lights:** a shadow atlas with per-light resolution based on screen coverage, and caching for static lights.
- **Upgrade path:** **virtual shadow maps** replace CSM and the atlas for high-end settings; CSM remains the scalable fallback. Both use the same shadow view interfaces.

### 14.5 Global illumination and reflections
- **Ambient occlusion:** GTAO on async compute, temporally filtered.
- **Indirect diffuse:** irradiance probe volumes (DDGI-style) with a baked fallback, updated incrementally.
- **Specular:** screen-space reflections combined with reflection probes (parallax-corrected).
- **Upgrade path:** ray-traced shadows, reflections and GI (DXR 1.1 inline ray tracing) behind the same lighting interfaces.

### 14.6 Translucency
- Forward+ shading using the cluster light lists, sorted per object, rendered after opaque lighting. Supports refraction via a scene color copy.
- Separate low-resolution translucency (particles) as an option, composited before post.

### 14.7 Atmosphere and volumetrics
- Physically based sky and atmosphere using precomputed LUTs (transmittance, multi-scattering, sky view).
- Height fog plus **froxel-based volumetric fog** lit by the cluster lists and shadows, temporally reprojected.

### 14.8 Decals
- Deferred decals applied to the G-buffer after material resolve, with a channel mask (base color, normal, roughness).

---

## 15. Renderer: temporal, post-processing and output

### 15.1 Temporal foundation (designed in from M4/M5)
- **Sub-pixel jitter** in all main-view projections.
- **Motion vectors** for every opaque pixel (previous transforms come from GPUScene; camera-only motion is used for the background).
- Reactive and transparency masks for upscalers.

### 15.2 Anti-aliasing and upscaling
- An engine **temporal upscaler/AA** (history rejection, reprojection, sharpening).
- A plugin interface for **DLSS / FSR / XeSS**, sharing the same inputs: color, depth, motion vectors, jitter, exposure, reactive mask.
- **Dynamic resolution scaling** driven by GPU frame time, with the upscaler restoring output resolution.

### 15.3 Post-processing chain (HDR, after upscaling unless noted)
1. Exposure: luminance histogram → eye adaptation (supports manual exposure).
2. Depth of field: physically based CoC; gather-based.
3. Motion blur: tile-based, using motion vectors.
4. Bloom: energy-conserving downsample/upsample chain.
5. Lens effects (optional): vignette, chromatic aberration, film grain.
6. **Tonemapping and grading:** ACES or AgX-style tonemapper plus a 3D LUT grading volume.
7. **Output transform:** SDR (sRGB / Rec.709) or HDR10 (ST.2084 / Rec.2020) / scRGB, with paper-white and peak brightness settings.

### 15.4 UI and debug overlays
- Game UI composited in display space after the output transform, with HDR-aware UI brightness.
- Debug draw (lines, boxes, text) and the ImGui-based developer UI are rendered as graph passes and stripped from Shipping.

---

## 16. Anatomy of a frame

**CPU (render thread + jobs):**
1. `BeginFrame`: latency wait, frame slot reset, deferred releases.
2. Consume scene commands; update proxies; gather GPUScene deltas.
3. Set up views (camera jitter, shadow cascades, local shadow views).
4. Build the render graph from feature passes; compile it.
5. Record passes in parallel; submit per queue in dependency order.
6. Present; `EndFrame` records per-queue fence values.

**GPU (graph-scheduled):**

| # | Pass | Queue |
|---|---|---|
| 1 | GPUScene update (scatter deltas) | Graphics |
| 2 | Instance culling + LOD selection (phase 1) | Graphics |
| 3 | Meshlet culling + mesh shader draw → visibility buffer + depth (phase 1) | Graphics |
| 4 | Hi-Z build | Graphics |
| 5 | Culling + draw (phase 2, newly visible) | Graphics |
| 6 | Shadow views: cull + draw (cascades, atlas) | Graphics |
| 7 | GTAO, light clustering, volumetric fog injection | **Async compute** |
| 8 | Material classification + resolve → G-buffer | Graphics |
| 9 | Decals | Graphics |
| 10 | Deferred lighting (direct + shadows + probes + AO + reflections) | Graphics |
| 11 | Sky / atmosphere, fog composite | Graphics |
| 12 | Forward translucency | Graphics |
| 13 | Temporal upscaling / AA | Graphics |
| 14 | Exposure, DoF, motion blur, bloom | Graphics / async |
| 15 | Tonemap + grading + output transform | Graphics |
| 16 | UI, debug overlays | Graphics |
| 17 | Present | Graphics |

Every pass is automatically wrapped in a named GPU event and a timestamp pair.

---

## 17. Runtime and asset pipeline

### 17.1 Runtime
- The `Engine` object owns the platform window, job system, RHI device (backend chosen from config or auto-detected), renderer, asset system and world(s).
- **World/entities:** an ECS-style world. *Open decision: in-house ECS vs. an existing library.* Components hold gameplay data; render-relevant components produce scene commands.
- The main loop: `Engine::Tick` runs input → game update → scene command submission → render thread kick.

### 17.2 Asset identity and formats
- Assets are referenced by **GUID** (stable across renames); a path → GUID registry exists for tooling.
- Cooked formats are designed for direct GPU upload: mesh (meshlets, LODs, quantized streams), texture (BC1–BC7 / BC6H with full mip chain, pre-tiled where possible), material (shading model + parameters + texture GUIDs), level/scene.
- Cooked data is packaged into **archives** with a table of contents for shipping.

### 17.3 AssetCooker
- Importers: glTF 2.0 first, FBX later.
- Processing: meshlet generation and LODs (meshoptimizer), texture compression (BC7/BC6H/BC5/BC4) with mips, material conversion.
- **Incremental:** cache keyed by source hash + cooker version + settings.
- Runs standalone (CLI), from CMake for samples, and later from the editor.

### 17.4 Streaming
- **DirectStorage** for asset IO with GPU decompression (GDeflate).
- **Texture streaming:** mip residency driven by screen-space demand (later sampler feedback), within the memory budget.
- **Mesh streaming:** LOD-level residency.
- The streaming manager reacts to memory budget changes reported by the device.

---

## 18. Tooling, debugging and profiling

| Tool | Description |
|---|---|
| **Developer UI** (ImGui) | Stats, CVar editor, render graph viewer, resource viewer, memory and budget overview |
| **CVars & console** | Every renderer feature toggle and quality setting is a CVar |
| **Debug views** | G-buffer channels, visibility buffer IDs, meshlets/instances colored, overdraw, light complexity, shadow cascades, mip levels, motion vectors, Hi-Z, culling stats |
| **CPU profiling** | Scoped markers via Tracy (or in-house), mirrored as PIX events |
| **GPU profiling** | Per-pass timestamps in the developer UI; PIX, RenderDoc, Nsight, RGP and Unreal Insights-compatible markers |
| **Capture integration** | `-renderdoc` / `-pix` command-line switches load the capture APIs; capture next frame via a hotkey |
| **Validation** | Debug layer counters surfaced in the UI; GPU-based validation via a switch |
| **Crash diagnostics** | DRED breadcrumbs and page faults; vendor SDK integrations optional; minidumps with renderer state |
| **Debugger visualizers** | `.natvis` files for handles, containers and render graph IDs |

---

## 19. Testing strategy

| Level | Scope | Runs on |
|---|---|---|
| **Unit tests** (GoogleTest) | Core (allocators, containers, job system), RHI utilities, handle pools, descriptor allocators | CPU |
| **RHI backend tests** | Device creation, capability gating, queue sync, descriptor lifetime, upload/readback round-trips, multi-threaded recording, deferred release, swapchain (headless/offscreen) | Hardware GPU **and** WARP |
| **Validation policy** | Every GPU test asserts **zero debug-layer errors**; a dedicated test proves error capture works | Hardware + WARP |
| **Render graph tests** | Culling, lifetime and aliasing, barrier planning, async scheduling. Uses a **mock/recording RHI**, no GPU | CPU |
| **Golden-image tests** | Fixed scenes and cameras rendered and compared against references with a perceptual tolerance | WARP (deterministic) + hardware |
| **Performance tests** | Fixed fly-through captures; per-pass GPU times and CPU frame times tracked over time with regression thresholds | Reference hardware |

**CI matrix:** {MSVC, clang-cl} × {Debug, Development, Shipping}; tests on WARP for every change, and on hardware nightly.

---

## 20. Public API and SDK

### 20.1 Access tiers

| Tier | Audience | Surface |
|---|---|---|
| 1. Scene API | Almost all users | Engine, World, entities/components, assets, cameras, lights, materials, render settings |
| 2. Materials/shaders | Technical artists | Material surface functions and parameters in engine shading models |
| 3. Render graph hooks | Graphics programmers | Add passes at renderer hook points; uses RHI command lists *inside* graph passes |
| 4. Native interop | Middleware | Native device and queue handles (e.g. for upscaler SDKs or video decoding) |

The RHI and render graph headers ship as an "advanced, may change" tier. Backend internals never ship as headers.

### 20.2 Distribution
- **Library model first:** `Freeside.dll` + import libraries, public headers, a CMake package (`find_package(Freeside)`), and helper functions (`freeside_add_app`) that handle Agility SDK exports, runtime DLL copying and asset cooking.
- **Host model later:** an editor plus a game-module DLL with hot reload, and packaging tools.

---

## 21. Portability (Vulkan and Linux)

Constraints already applied so a Vulkan backend does not require changes above the RHI:
- The barrier vocabulary maps onto Vulkan Synchronization2.
- Bindless maps onto descriptor indexing (or descriptor heaps / `VK_EXT_descriptor_buffer`).
- Push constants and root CBVs map onto push constants and buffer device addresses.
- Shaders compile to SPIR-V through DXC.
- Platform code is isolated in Core's platform layer.
- The build already selects backends per platform.

---

## 22. Milestones

Every milestone produces **final-architecture components** with tests. Exit criteria are objective. Nothing built in an earlier milestone is meant to be replaced, only extended.

### M0: Foundation
**Deliverables**
- Build system per §4: presets, four configurations, module helpers, compiler settings, Agility SDK handling, test discovery, CI (MSVC + clang-cl, WARP tests).
- Core: platform window/input, logging (sinks, categories), asserts, error policy, memory allocators with tracking, math library, **job system with stable thread indices**, CVars, profiling hooks, `UniqueHandle` and HRESULT utilities.
- Namespace and header-path conventions applied repository-wide.

**Exit criteria**
- CI is green on the full matrix.
- Job system stress tests (dependencies, parallel-for, thread indices) pass under the address sanitizer (clang-cl).

### M1: RHI and D3D12 backend core
**Deliverables**
- The complete RHI interface from §8 (descriptions, handles, barrier vocabulary, `IDevice` / `ICommandList` / `ISwapchain`, threading contract).
- D3D12 backend: creation sequence with capability gate (§9.2), debug layer, info queue callback, DRED; queues and `SyncPoint`s; D3D12MA; descriptor manager with persistent bindless slots; global root signature; generational resource pools; deferred release; frame contexts with per-thread allocator pools; upload chunk pool and linear allocators; copy-queue upload path; readback; enhanced barriers; timestamps and PIX events; swapchain with latency pacing, tearing and HDR color spaces.
- Sandbox runs the **production frame loop** (`BeginFrame` → acquire lists on several job threads → submit → present → `EndFrame`) with a clear and a timestamped empty pass.

**Exit criteria**
- The RHI test suite passes on hardware and WARP with **zero validation errors**, including: queue round-trips on all queues, cross-queue waits, upload → readback byte comparison for buffers and textures, 100k create/destroy cycles without leaks or descriptor reuse while in flight, multi-threaded recording.
- Sandbox runs for 10 minutes with stable frame pacing, live resize and fullscreen toggle without validation errors.

### M2: Shader system and pipelines
**Deliverables**
- DXC integration, shared C++/HLSL headers, bindless HLSL helpers, permutation system, content-addressed bytecode cache, shader PDBs, hot reload, the ShaderCooker CLI.
- Graphics (mesh + pixel) and compute pipeline creation through the global root signature; disk-backed pipeline cache; asynchronous pipeline creation.

**Exit criteria**
- A compute shader reads and writes buffers and textures through bindless indices; results verified by readback in tests.
- A mesh shader pipeline renders a procedurally generated meshlet to an offscreen target; covered by a golden-image test.
- Editing a shader updates the running Sandbox within one second; Shipping builds use only cooked shaders.

### M3: Render graph
**Deliverables**
- `FS_RenderGraph` module per §11: setup/compile/execute, culling, lifetimes, transient aliasing, barrier planning (split barriers, discards), async compute scheduling, imported and history resources, parallel recording, graph export, automatic per-pass timing.
- The Sandbox frame is built entirely as a graph (compute pass → raster pass → copy to back buffer → present).

**Exit criteria**
- Render graph unit tests (mock RHI) cover culling, aliasing correctness, barrier correctness and cross-queue sync.
- **No barriers outside the render graph** in Sandbox and Renderer code (enforced by code review and a test that wraps the RHI and flags non-graph barriers).
- Transient memory usage is reported and below the sum of individual resource sizes for a test graph with aliasing opportunities.

### M4: Runtime, scene and assets
**Deliverables**
- Game/render thread split and scene command queue (§6, §12.1).
- World/entities and core components (transform, mesh, light, camera).
- GPUScene with sparse updates, including **previous transforms**.
- Material system with engine shading-model templates and bindless material buffers.
- AssetCooker v1: glTF → meshlets with LODs, BC-compressed textures with mips, materials; GUID-based asset registry; async asset loading through the copy queue.
- Developer UI (ImGui) with stats and the CVar editor.

**Exit criteria**
- A cooked large test scene (e.g. Amazon Lumberyard Bistro) loads asynchronously without frame hitches; its data is resident in GPUScene and validated by debug views.
- Game thread and render thread run concurrently, verified in profiler captures; no shared mutable state other than the scene command queue.

### M5: GPU-driven geometry
**Deliverables**
- Instance culling with LOD selection, meshlet culling (frustum, cone, Hi-Z), two-phase occlusion, Hi-Z build, mesh shader rasterization via indirect dispatch.
- Visibility buffer and material resolve to the thin G-buffer, or direct G-buffer output as described in §13.3, behind the same interfaces.
- Jitter and motion vectors (§15.1); geometry debug views.

**Exit criteria**
- CPU render-thread cost is **constant with respect to instance count**: shown by scaling a test scene from 1k to 100k+ instances.
- Occlusion-culling efficiency is reported in the UI; there are no popping artifacts during camera motion in golden-image sequences.

### M6: Lighting
**Deliverables**
- PBR shading model, clustered light culling, deferred compute lighting, CSM and local light shadow atlas through GPU-driven shadow views, GTAO on async compute, probe-based indirect diffuse, SSR + reflection probes, sky/atmosphere, height and volumetric fog, forward+ translucency, deferred decals.

**Exit criteria**
- The test scene with 1,000+ dynamic lights and 50+ shadowed lights renders within the GPU budget on reference hardware.
- Golden-image coverage for each lighting feature; zero validation errors under GPU-based validation runs.

### M7: Temporal, post-processing and output
**Deliverables**
- Temporal upscaler/AA with the DLSS/FSR/XeSS plugin interface, dynamic resolution, the full post chain from §15.3, tonemapping and grading, SDR and HDR output, UI composition.

**Exit criteria**
- Stable temporal output (no ghosting or shimmering on test sequences, judged against references).
- HDR output verified on an HDR display; dynamic resolution holds the target frame time within ±5% on the test fly-through.

### M8: Performance, streaming and robustness
**Deliverables**
- DirectStorage streaming with GPU decompression, texture mip streaming and mesh LOD streaming within memory budgets.
- Pipeline precaching at load time; async compute tuning; frame-pacing and latency hooks.
- Device-removed handling (diagnostics + recovery or controlled shutdown); vendor crash SDKs.
- Automated performance regression tests.

**Exit criteria**
- The fly-through traversal of a streamed scene has no frame over 2× the median frame time, with no pipeline-creation or IO hitches.
- Memory stays within budget when VRAM is artificially restricted.
- Frame-time targets met on min-spec hardware (proposed: 1080p/60 with upscaling at the default quality preset).

### M9: Public API and SDK
**Deliverables**
- A stable Runtime public API with `FS_API` exports, `Freeside.dll`, CMake package and helper functions, samples, render graph hook API, documentation.

**Exit criteria**
- An external sample project builds against the installed SDK using only `find_package(Freeside)`, and renders a cooked scene without access to private headers.

### M10+: Advanced features (in priority order, refined as M8 completes)
- Virtual shadow maps.
- Ray tracing: inline-RT shadows and reflections, then RT GI with denoising.
- Virtual texturing / sampler feedback streaming.
- Vulkan backend and Linux platform layer.
- Editor with the host model (game modules, hot reload, packaging).
- Work graphs for GPU-driven pipelines where supported.

---

## 23. Decision log

| # | Decision | Status |
|---|---|---|
| D1 | CMake as the single build description; presets per toolchain | Decided |
| D2 | Debug / Development / Profile / Shipping configurations | Decided |
| D3 | Static libraries internally; single DLL for the SDK | Decided |
| D4 | Module split per §5.1, with Public/Private layout and `Public/<Module>/` header paths | Decided |
| D5 | Namespaces `FS::...` | Decided |
| D6 | No exceptions; error policy per §7.3 | Decided |
| D7 | D3D12 first via Agility SDK; Vulkan later | Decided |
| D8 | **Minimum feature level 12_2 (DirectX 12 Ultimate)** | **Proposed** (replaces the earlier 12_0 suggestion) |
| D9 | Bindless with SM 6.6 heap indexing and one global root signature | Decided |
| D10 | Typed generational handles for resources; virtual interfaces for device, command list and swapchain | Decided |
| D11 | Explicit enhanced barriers in the RHI; state tracking only in the render graph | Decided |
| D12 | Per-frame, per-thread command allocator and upload pools, indexed by stable thread indices | Decided |
| D13 | D3D12MA for GPU memory | Decided |
| D14 | Vertex pulling; no input layouts | Decided |
| D15 | Render graph as a separate module | Decided |
| D16 | GPU-driven meshlet pipeline with two-phase occlusion culling | Decided |
| D17 | Visibility buffer → thin G-buffer → clustered deferred lighting; forward+ translucency | Decided |
| D18 | CSM + shadow atlas with virtual shadow maps as an upgrade | Decided |
| D19 | Reverse-Z, linear HDR pipeline, HDR output | Decided |
| D20 | Coordinate system: right-handed, Y-up, meters | **Proposed** (lock before M4) |
| D21 | GoogleTest; WARP for CI GPU tests; zero-validation-error policy | Decided |
| D22 | Handle bit layout (proposed 20-bit index / 12-bit generation) | **Open** |
| D23 | Push-constant budget (proposed 16 × 32-bit) | **Open** |
| D24 | Maximum worker thread count (sizes per-thread arrays) | **Open** |
| D25 | ECS: in-house vs. library | **Open** (decide before M4) |
| D26 | CPU profiler: Tracy vs. in-house | **Open** (decide in M0) |

---

## 24. Appendix: current code vs. target

Status as of the last review (2026-12-18):

| Area | Current | Target | Milestone |
|---|---|---|---|
| Namespaces | `RHI`, `RHID3D12`, `FSLogging`, `FS::Windows` | `FS`, `FS::RHI`, `FS::RHI::D3D12`, ... | M0 |
| Header paths | Flat (`RHI.h`, `RHID3D12.h`, `Logging.h`) | `Public/<Module>/...` | M0 |
| CMake | Ninja presets (x64/x86, Debug/Release); directory-wide defines; outputs in source tree; no test discovery | §4 | M0 |
| Core | Logging stub, `UniqueHandle`, `FS_RETURN_IF_FAILED` | §7 | M0 |
| RHI interface | `IDevice` with destructor only | §8 | M1 |
| D3D12 device | Factory with private construction; factory, adapter, device at 12_0; three queues with fence and event | §9.2 sequence: Agility, debug layer, capability gate at 12_2, info queue | M1 |
| Queue description | Uninitialized struct (bug at last review) | Zero-initialized | Immediate |
| Tests | One device-creation test (public API) | §19 RHI suite on hardware + WARP | M1 |

The existing factory pattern, private-constructor device, HRESULT-internal error style and RAII handle wrapper all carry forward unchanged into M1.
