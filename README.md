<div align="center">

# 🌋 Vulkan Rendering Engine

**A modular C++ rendering engine built on Vulkan and GLFW**

![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Vulkan](https://img.shields.io/badge/Vulkan-AC162C?style=for-the-badge&logo=vulkan&logoColor=white)
![GLFW](https://img.shields.io/badge/GLFW-Windowing-4B8BBE?style=for-the-badge)
![SPIR-V](https://img.shields.io/badge/SPIR--V-Shaders-F5A623?style=for-the-badge)
![Status](https://img.shields.io/badge/status-in%20development-orange?style=for-the-badge)

*Window → Device → Swapchain → Resources → Pipeline → Frame loop*

</div>

---

## 📑 Table of Contents

- [Overview](#-overview)
- [Design Goals](#-design-goals)
- [Architecture](#-architecture)
- [Class Reference](#-class-reference)
- [Buffer Upload Workflow](#-buffer-upload-workflow)
- [Rendering Lifecycle](#-rendering-lifecycle)
- [First Scene: The Triangle](#-first-scene-the-triangle)
- [Vulkan Correctness Checklist](#-vulkan-correctness-checklist)
- [Build and Dependencies](#-build-and-dependencies)
- [Further Documentation](#-further-documentation)

---

## 🔭 Overview

The architecture separates the engine into focused layers:

| Layer | Responsibility |
|---|---|
| 🪟 **Platform** | Window creation, input and event handling (GLFW) |
| ⚙️ **Vulkan core** | Instance, surface, physical device, logical device |
| 🖼️ **Presentation** | Swapchain, render targets, framebuffers |
| 📦 **GPU resources** | Buffers, images, staging and uploads |
| 🎨 **Pipeline** | Shaders, pipeline layouts, pipeline cache, graphics pipelines |
| 🎬 **Frame** | Command recording, submission, presentation |

> [!NOTE]
> This README documents the architecture and workflow established in the shared project code and design discussions. The complete graphics-pipeline implementation, frame-synchronization wrappers, and final application entry point were not part of the reviewed material, so their exact APIs and build commands are intentionally not guessed.

---

## 🎯 Design Goals

- ✅ Keep `GLFWWindow` independent from Vulkan-specific operations.
- ✅ Use focused **provider** classes for instance, surface, physical device, logical device, and swapchain setup.
- ✅ Give every Vulkan resource a clear owner and destruction responsibility.
- ✅ Reuse one common buffer system instead of a class per buffer type.
- ✅ Upload CPU data to device-local memory via **staging buffers** and one-time command submission.
- ✅ Keep pipeline, shader, framebuffer, command-pool, and command-buffer management in dedicated classes.
- ✅ Make the frame loop explicit: **acquire → record → submit → present**.

---

## 🏗️ Architecture

### High-level layers

```mermaid
flowchart LR
    subgraph PLAT["🪟 Platform"]
        WIN[GLFWWindow]
    end
    subgraph CORE["⚙️ Vulkan Core"]
        INST[Instance] --> SURF[Surface] --> PHYS[Physical Device] --> LOG[Logical Device]
    end
    subgraph PRES["🖼️ Presentation"]
        SWAP[Swapchain] --> RT[Render Targets] --> FB[Framebuffers]
    end
    subgraph RES["📦 GPU Resources"]
        BUF[Buffers] --> UP[Upload Manager]
    end
    subgraph PIPE["🎨 Pipeline"]
        SH[Shaders] --> GP[Graphics Pipeline]
        PL[Pipeline Layout] --> GP
        PC[Pipeline Cache] --> GP
    end
    subgraph FRAME["🎬 Frame"]
        CMD[Command Buffers] --> SUB[Submit + Present]
    end

    WIN --> SURF
    LOG --> SWAP
    LOG --> BUF
    LOG --> CMD
    FB --> CMD
    GP --> CMD
    BUF --> CMD
```

### Detailed component map

```mermaid
flowchart TD
    APP[Application / Renderer] --> WIN[GLFWWindow]
    APP --> CORE[Vulkan core]
    CORE --> INST[VulkanInstanceProvider]
    INST --> SURF[VulkanSurfaceProvider]
    SURF --> PHYS[VulkanPhysicalDeviceProvider]
    PHYS --> LOG[VulkanLogicalDeviceProvider]
    LOG --> SWAP[VulkanSwapchainProvider]

    SWAP --> TARGETS[Render targets]
    TARGETS --> IMG[VulkanImage / VulkanImageView]
    TARGETS --> DEPTH[VulkanDepthImage]
    TARGETS --> RP[VulkanRenderPass]
    RP --> FB[VulkanFramebufferManager]

    LOG --> CMD[VulkanCommandPool / VulkanCommandBufferManager]
    CMD --> SINGLE[VulkanSingleTimeCommand]

    LOG --> BUFFERS[VulkanBufferDescription / VulkanBuffer]
    BUFFERS --> BMAN[VulkanBufferManager]
    BMAN --> UP[VulkanUploadManager]
    UP --> RESOURCE[VulkanResourceUploader]

    SH[VulkanShaderManager / VulkanShaderModule] --> PIPE[VulkanPipelineManager]
    LAYOUT[VulkanPipelineLayoutManager] --> PIPE
    CACHE[VulkanPipelineCache] --> PIPE
    RP --> PIPE
    PIPE --> FRAME[Frame command recording]
    FB --> FRAME
    BUFFERS --> FRAME
    CMD --> FRAME
    FRAME --> PRESENT[Graphics submit and presentation]
    SWAP --> PRESENT
```

---

## 🧩 Class Reference

### 🪟 Window and Vulkan core

| Class | Responsibility |
|---|---|
| `GLFWWindow` | Initializes GLFW, creates the window, registers callbacks, polls events, reports framebuffer size and minimized state. Does **not** create Vulkan surfaces or expose Vulkan extension details. |
| `VulkanInstanceProvider` | Creates/destroys `VkInstance`, including application info and validation-layer configuration. |
| `VulkanSurfaceProvider` | Obtains GLFW-required instance extensions; creates/destroys `VkSurfaceKHR`. |
| `VulkanPhysicalDeviceProvider` | Selects a suitable GPU; discovers queue-family and swapchain support. |
| `QueueFamilyIndices` | Stores graphics, present, compute, and transfer family indices. Graphics and present are required for presentation; compute and transfer may be optional. |
| `VulkanLogicalDeviceProvider` | Creates `VkDevice`, one queue per unique required family, and retrieves graphics, present, and optional compute/transfer queues. |
| `VulkanSwapchainProvider` | Selects surface format, present mode, extent, image count, and composite alpha; creates the swapchain, retrieves images, and creates image views. |

### 🖼️ Images, render pass, and framebuffers

| Class | Responsibility |
|---|---|
| `VulkanImage` | Owns a `VkImage` and its `VkDeviceMemory`. |
| `VulkanImageView` | Owns a `VkImageView` referring to an image. |
| `VulkanDepthImage` | Composes a depth `VulkanImage` and `VulkanImageView`; provides the depth attachment. |
| `VulkanRenderPass` | Defines color and depth attachments, subpass configuration, and dependencies. |
| `VulkanFramebufferManager` | Creates and owns framebuffers combining swapchain image views and the depth view. |

```mermaid
flowchart LR
    SW[Swapchain image views] --> FB1[Framebuffer 0]
    SW --> FB2[Framebuffer 1]
    SW --> FB3[Framebuffer N]
    D[Depth image view] --> FB1
    D --> FB2
    D --> FB3
    RP[Render pass] -. compatible with .-> FB1
    RP -. compatible with .-> FB2
    RP -. compatible with .-> FB3
```

### 🎬 Commands and synchronization

| Class | Responsibility |
|---|---|
| `VulkanCommandPool` | Owns a Vulkan command pool for a queue family. |
| `VulkanCommandBuffer` | Thin, non-owning wrapper around `VkCommandBuffer` with begin/end/reset operations. |
| `VulkanCommandBufferManager` | Owns or manages the frame-rendering command buffers and relevant pools. |
| `VulkanSingleTimeCommand` | Allocates a temporary primary command buffer, records one-time commands, submits, waits, and frees it. Used for uploads. |
| Frame sync objects | Semaphores and fences coordinating acquisition, graphics submission, and presentation. *Exact wrapper names to be added once finalized.* |

### 📦 Buffers and uploads

| Class | Responsibility |
|---|---|
| `VulkanBufferDescription` | Describes buffer size, usage flags, and memory properties. |
| `VulkanBuffer` | Owns a `VkBuffer` and its memory; supports mapping/writing where memory properties permit. |
| `VulkanBufferManager` | Creates, tracks, retrieves, and removes buffers. |
| `VulkanUploadManager` | Validates an upload, creates a host-visible staging buffer, writes CPU data, records `vkCmdCopyBuffer`, submits, and waits. |
| `VulkanResourceUploader` | High-level helper that creates a device-local destination buffer and uploads data into it. |

### 🎨 Shaders and graphics pipeline

| Class | Responsibility |
|---|---|
| `VulkanShaderModule` | Loads SPIR-V and creates/destroys a `VkShaderModule`. |
| `VulkanShaderManager` | Owns and retrieves named shader modules. |
| `VulkanPipelineCache` | Creates/loads/saves a `VkPipelineCache` to reduce repeated pipeline-creation work. |
| `VulkanPipelineLayout` | Owns a `VkPipelineLayout` built from descriptor-set and push-constant descriptions. |
| `VulkanPipelineLayoutManager` | Owns and retrieves named pipeline layouts. |
| `VulkanPipeline` | Creates and owns a graphics pipeline from shader stages and fixed-function state. |
| `VulkanPipelineManager` | Owns and retrieves named pipelines; uses a non-owning pipeline-cache reference. |
| `VulkanGraphicPipelineCreateInfo` | Collects shader stages, vertex input, input assembly, viewport, rasterization, multisampling, depth/stencil, blending, and dynamic state. |

```mermaid
flowchart LR
    SM[VulkanShaderModule<br/>vertex + fragment] --> CI[VulkanGraphicPipelineCreateInfo]
    VI[Vertex input] --> CI
    FX[Fixed-function state<br/>raster, blend, depth, MSAA] --> CI
    DYN[Dynamic state<br/>viewport, scissor] --> CI
    CI --> P[VulkanPipeline]
    PLY[VulkanPipelineLayout] --> P
    RPASS[VulkanRenderPass] --> P
    PCACHE[VulkanPipelineCache] -.-> P
    P --> PM[VulkanPipelineManager]
```

---

## 🚚 Buffer Upload Workflow

Data moves from CPU memory to fast device-local memory through a temporary staging buffer.

```mermaid
sequenceDiagram
    autonumber
    participant R as VulkanResourceUploader
    participant B as VulkanBufferManager
    participant U as VulkanUploadManager
    participant S as Staging Buffer (host-visible)
    participant C as VulkanSingleTimeCommand
    participant Q as GPU Queue

    R->>B: Create destination buffer (TRANSFER_DST + final usage)
    R->>U: UploadBuffer(src, size, dst)
    U->>U: ValidateUpload (pointer, size, usage, range)
    U->>S: Create staging buffer
    U->>S: Map + write CPU data
    U->>C: Begin one-time command
    C->>Q: vkCmdCopyBuffer(staging → dst)
    C->>Q: Submit and wait
    Q-->>C: Copy complete
    U->>S: Destroy staging buffer
    U-->>R: Device-local buffer ready
```

<details>
<summary><b>Step-by-step notes</b></summary>

1. Create a destination buffer with `VK_BUFFER_USAGE_TRANSFER_DST_BIT` plus its final usage (e.g. `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`).
2. Validate the source pointer, byte count, destination buffer, destination usage, and copy range.
3. Create a temporary host-visible staging buffer (host-coherent is convenient when available).
4. Write the CPU data into the staging buffer.
5. Begin a `VulkanSingleTimeCommand` and record `vkCmdCopyBuffer` from staging to destination.
6. Submit and wait for completion.
7. Destroy the staging buffer only after the copy finishes; keep the device-local buffer for rendering.

> `ValidateUpload()` only validates. It must not call itself recursively or perform the copy. Staging, recording, submission, and cleanup belong in `UploadBuffer()`.

</details>

---

## 🔄 Rendering Lifecycle

### 1️⃣ Initialization

```mermaid
flowchart TD
    A[Create GLFW window] --> B[Create Vulkan instance]
    B --> C[Create window surface]
    C --> D[Select physical device<br/>+ queue families]
    D --> E[Create logical device<br/>+ retrieve queues]
    E --> F[Create swapchain<br/>+ image views]
    F --> G[Create render pass,<br/>depth image/view, framebuffers]
    G --> H[Create command pools<br/>+ frame command buffers]
    H --> I[Load shaders, pipeline layout,<br/>pipeline cache, graphics pipeline]
    I --> J[Create + upload scene buffers]
    J --> K[Create per-frame semaphores + fences]
    K --> L([Ready to render])
```

### 2️⃣ Per-frame work

```mermaid
sequenceDiagram
    autonumber
    participant App as Renderer
    participant Win as GLFWWindow
    participant Fence as Frame Fence
    participant Sc as Swapchain
    participant Cmd as Command Buffer
    participant GQ as Graphics Queue
    participant PQ as Present Queue

    App->>Win: Poll events / should close?
    App->>Win: Minimized? (width or height = 0)
    App->>Fence: Wait for current frame fence
    App->>Sc: vkAcquireNextImageKHR (signals image-available)
    Sc-->>App: imageIndex (or OUT_OF_DATE / SUBOPTIMAL)
    App->>Cmd: Reset + begin
    App->>Cmd: Begin render pass (framebuffer[imageIndex], clear color + depth)
    App->>Cmd: Bind pipeline, set viewport/scissor
    App->>Cmd: Bind vertex/index buffers, draw
    App->>Cmd: End render pass + end
    App->>GQ: Submit (wait image-available, signal render-finished + fence)
    App->>PQ: Present (wait render-finished)
    App->>App: Advance frame-in-flight index
```

> [!IMPORTANT]
> The **acquired image index** and the **frame-in-flight index** are different things.
> - Acquired image index → selects the matching **framebuffer**.
> - Frame-in-flight index → selects that frame's **fence and semaphores**.

Frame state at a glance:

```mermaid
stateDiagram-v2
    [*] --> Polling
    Polling --> Waiting: minimized
    Waiting --> Polling: usable size
    Polling --> WaitFence: window active
    WaitFence --> Acquire
    Acquire --> Recreate: out of date
    Acquire --> Record: image acquired
    Record --> Submit
    Submit --> Present
    Present --> Recreate: out of date / suboptimal
    Present --> Polling: ok, next frame
    Recreate --> Polling
```

### 3️⃣ Swapchain recreation

Triggered when the framebuffer size changes, or acquire/present reports an out-of-date or suboptimal swapchain.

```mermaid
flowchart TD
    T[Resize or OUT_OF_DATE / SUBOPTIMAL] --> W1{Framebuffer size<br/>non-zero?}
    W1 -- no --> W2[Wait for events] --> W1
    W1 -- yes --> I[Wait for device idle]
    I --> S[Recreate swapchain + image views]
    S --> D[Recreate depth resources]
    D --> F[Recreate framebuffers]
    F --> C[Reset / re-record command buffers]
    C --> O[Recreate other extent-dependent resources]
    O --> R([Resume rendering])
```

### 4️⃣ Shutdown

Wait for the device to become idle, then destroy in dependency order:

```mermaid
flowchart TD
    I[vkDeviceWaitIdle] --> P1[1. Graphics pipelines]
    P1 --> P2[2. Pipeline layouts]
    P2 --> P3[3. Shader modules]
    P3 --> P4[4. Framebuffers]
    P4 --> P5[5. Depth image view, image, memory]
    P5 --> P6[6. Render pass]
    P6 --> P7[7. Command buffers]
    P7 --> P8[8. Command pools]
    P8 --> P9[9. Scene buffers]
    P9 --> P10[10. Save + destroy pipeline cache]
    P10 --> P11[11. Swapchain views + swapchain]
    P11 --> P12[12. Logical device]
    P12 --> P13[13. Surface]
    P13 --> P14[14. Instance]
    P14 --> P15[15. GLFW window + library]
```

> Adjust the order to the actual ownership graph if a manager owns additional resources. Command buffers must no longer be pending or reference destroyed framebuffers, and framebuffers must be destroyed before the image views and render pass they depend on.

---

## 🔺 First Scene: The Triangle

A minimal first scene uses three vertices with a 2D position and an RGB color:

```cpp
struct Vertex
{
    float position[2];
    float color[3];
};
```

The vertex-input description must match the struct's stride and member offsets. The vertex shader consumes position and color at matching locations and passes color to the fragment shader, which outputs it.

```mermaid
flowchart LR
    V[Vertex array<br/>3 × position+color] --> UPL[VulkanResourceUploader]
    UPL --> VB[(Device-local<br/>vertex buffer)]
    VB --> BIND[vkCmdBindVertexBuffers]
    BIND --> DRAW["vkCmdDraw(cmd, 3, 1, 0, 0)"]
    DRAW --> VS[Vertex shader] --> FS[Fragment shader] --> IMG[Swapchain image]
```

**Recommended first-pipeline settings**

| Setting | Value |
|---|---|
| Topology | Triangle list |
| Rasterization | Fill |
| Culling | Back-face culling **disabled** initially |
| Multisampling | 1 sample |
| Blending | Disabled |
| Viewport / scissor | Dynamic only if both are set while recording |
| Depth testing | Enable only when render pass and framebuffer have a compatible depth attachment |

---

## ✅ Vulkan Correctness Checklist

<details open>
<summary><b>Resource creation and lifetime</b></summary>

- [ ] Check every Vulkan function result and clean up partially created objects on failure.
- [ ] Keep all pointer-backed create-info data alive for the duration of the creation call. Store queue-family index arrays as members if the swapchain create info uses them.
- [ ] Ensure shader entry-point strings and all create-info arrays remain valid while creating the pipeline.
- [ ] Do not free or reuse a command buffer while the GPU may still be executing it.
- [ ] Do not destroy a staging buffer before the copy submission has completed.

</details>

<details open>
<summary><b>Memory and buffers</b></summary>

- [ ] Use `resize()` (not `reserve()`) before writing into a vector through `.data()` for queried swapchain formats or present modes.
- [ ] Use parenthesized bitwise tests for memory-property flags: `(flags & requiredFlags) == requiredFlags`.
- [ ] Verify the chosen memory type satisfies **all** required property bits.
- [ ] Include both transfer-destination and final-use flags on buffers used with staging uploads.

</details>

<details open>
<summary><b>Rendering and swapchain</b></summary>

- [ ] If viewport and scissor are dynamic, call `vkCmdSetViewport` and `vkCmdSetScissor` before drawing.
- [ ] Render-pass attachment order must match framebuffer attachment-view order.
- [ ] During swapchain recreation, rebuild every resource that refers to old swapchain images or framebuffer handles.
- [ ] Save pipeline cache data using the actual destination pointer, and handle `VK_INCOMPLETE` when retrieving cache data if needed.

</details>

---

## 🛠️ Build and Dependencies

The shared project context identifies **C++**, **Vulkan**, and **GLFW** as the core technologies. Exact compiler version, SDK paths, build-system configuration, shader-compile commands, and target names should be documented from the repository's real build files rather than assumed.

**Typical prerequisites**

| Requirement | Notes |
|---|---|
| C++ compiler | Supporting the project's configured language standard |
| Vulkan SDK | Headers and loader |
| GLFW | Library and headers |
| GPU driver | With Vulkan support |
| Shader compiler | `glslc` or `glslangValidator` (GLSL → SPIR-V), if shaders are compiled during development |

---

## 📚 Further Documentation

`vulkan_scene_rendering_architecture.html` contains larger visual flowcharts for initialization, render-target creation, pipeline construction, staging uploads, the frame loop, swapchain recreation, and shutdown. Open it in a browser; Mermaid.js loads from a CDN, so internet access is required.

---

<div align="center">

*Built with 🌋 Vulkan and C++*

</div>
