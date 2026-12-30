#include "VulkanTriangleRenderer.h"

#include <iostream>
#include <stdexcept>
#include <cstddef>
#include <algorithm>
#include <cmath>
#include <vector>
namespace
{
    const std::vector<VulkanVertex> TRIANGLE_VERTICES =
    {
        { {  -0.5f, -0.5f }, { 1.0f, 0.0f, 0.0f } },
        { {  0.5f,  0.5f }, { 0.0f, 1.0f, 0.0f } },
        { { 0.5f,  -0.5f }, { 0.0f, 0.0f, 1.0f } }
    };

    bool CheckVkResult(VkResult result, const char* operation)
    {
        if (result == VK_SUCCESS)
            return true;

        std::cerr << operation
            << " failed. VkResult = "
            << result << '\n';

        return false;
    }

    std::vector<VulkanVertex> GenerateCircleVertices(float  radius, uint32_t segments)
    {
        std::vector<VulkanVertex> vertices;

        const float PI = 3.14159265359f;

        for (uint32_t i = 0; i <= segments; ++i)
        {
            float angle =
                2.0f * PI * i / segments;
            float x = radius * std::cos(angle);
            float y = radius * std::sin(angle);
            vertices.push_back(
                {
                    { x, y },
                    { 1.0f, 0.0f, 0.0f }
                }
            );
        }
        return vertices;
    }
}

bool VulkanTriangleRenderer::Initialize(
    GLFWWindow& window,
    VulkanPhysicalDeviceProvider& physicalDevice,
    VulkanLogicalDeviceProvider& logicalDevice,
    VkSurfaceKHR surface,
    const QueueFamilyIndices& queueFamilies)
{
    if (m_initialized)
        return true;

    if (!window.getHandler() ||
        physicalDevice.getPhysicalDevice() == VK_NULL_HANDLE ||
        logicalDevice.GetDevice() == VK_NULL_HANDLE ||
        surface == VK_NULL_HANDLE ||
        !queueFamilies.isCompleted())
    {
        std::cerr << "VulkanTriangleRenderer: Invalid initialization arguments.\n";
        return false;
    }

    m_window = &window;
    m_physicalDevice = &physicalDevice;
    m_logicalDevice = &logicalDevice;
    m_surface = surface;
    m_queueFamilies = queueFamilies;

    if (!CreateSwapchainResources())
        goto initialization_failed;

    if (!CreateDepthResources())
        goto initialization_failed;

    if (!CreateRenderPass())
        goto initialization_failed;

    if (!m_bufferManager.Initialize(logicalDevice, physicalDevice))
        goto initialization_failed;

    // The upload manager requires a shared command pool.
    // This is separate from the frame command pool.
    m_uploadCommandPool = std::make_shared<VulkanCommandPool>();

    if (!m_uploadCommandPool->Initialize(
        logicalDevice.GetDevice(),
        *queueFamilies.graphicFamily))
    {
        goto initialization_failed;
    }

    if (!m_uploadManager.Initialize(
        logicalDevice,
        physicalDevice,
        m_uploadCommandPool))
    {
        goto initialization_failed;
    }

    if (!m_resourceUploader.Initialize(
        m_bufferManager,
        m_uploadManager))
    {
        goto initialization_failed;
    }

    if (!CreateVertexBuffer())
        goto initialization_failed;

    if (!m_shaderManager.Initialize(logicalDevice))
        goto initialization_failed;

    if (!m_pipelineCache.Initialization(logicalDevice.GetDevice()))
        goto initialization_failed;

    if (!m_pipelineLayoutManager.Initialize(logicalDevice.GetDevice()))
        goto initialization_failed;

    if (!m_pipelineLayoutManager.Create("TriangleLayout"))
        goto initialization_failed;

    if (!m_pipelineManager.Initialize(
        logicalDevice.GetDevice(),
        &m_pipelineCache))
    {
        goto initialization_failed;
    }

    if (!CreateGraphicsPipeline())
        goto initialization_failed;

    if (!CreateFramebuffers())
        goto initialization_failed;

    if (!CreateCommandBuffers())
        goto initialization_failed;

    if (!CreateSyncObjects())
        goto initialization_failed;

    m_initialized = true;

    std::cout << "VulkanTriangleRenderer initialized successfully.\n";
    return true;

initialization_failed:
    std::cerr << "VulkanTriangleRenderer initialization failed.\n";
    Destroy();
    return false;
}

bool VulkanTriangleRenderer::CreateSwapchainResources()
{
    m_swapchain = std::make_unique<VulkanSwapchainProvider>(
        m_physicalDevice->getPhysicalDevice(),
        m_logicalDevice->GetDevice(),
        m_surface,
        m_queueFamilies,
        *m_window
    );

    if (!m_swapchain->Initialize())
    {
        std::cerr << "Failed to initialize swapchain.\n";
        return false;
    }

    return true;
}

bool VulkanTriangleRenderer::CreateDepthResources()
{
    if (!m_swapchain || !m_swapchain->isInitialized())
        return false;

    const uint32_t imageCount = m_swapchain->getImageCount();
    const VkExtent2D extent = m_swapchain->getExtent();

    if (imageCount == 0 || extent.width == 0 || extent.height == 0)
        return false;

    m_depthImages.clear();
    m_depthImages.reserve(imageCount);

    for (uint32_t i = 0; i < imageCount; ++i)
    {
        VulkanDepthImage depthImage;

        if (!depthImage.Initialization(
            m_physicalDevice->getPhysicalDevice(),
            m_logicalDevice->GetDevice(),
            extent))
        {
            std::cerr << "Failed to create depth image " << i << ".\n";
            return false;
        }

        m_depthImages.push_back(std::move(depthImage));
    }

    return true;
}

bool VulkanTriangleRenderer::CreateRenderPass()
{
    if (!m_swapchain || m_depthImages.empty())
        return false;

    return m_renderPass.Initialize(
        m_logicalDevice->GetDevice(),
        m_swapchain->getImageFormat(),
        m_depthImages.front().GetFormat()
    );
}

bool VulkanTriangleRenderer::CreateVertexBuffer()
{

    std::vector<VulkanVertex> vertices = GenerateCircleVertices(0.5, 72);


    const VkDeviceSize bufferSize =
        sizeof(VulkanVertex) * vertices.size();

    VulkanBuffer* vertexBuffer =
        m_resourceUploader.CreateVertexBuffer(
            "CircleVertexBuffer",
            vertices.data(),
            bufferSize
        );

    if (!vertexBuffer)
    {
        std::cerr << "Failed to create triangle vertex buffer.\n";
        return false;
    }

    return true;


    /*const VkDeviceSize bufferSize =
        sizeof(VulkanVertex) * TRIANGLE_VERTICES.size();

    VulkanBuffer* vertexBuffer =
        m_resourceUploader.CreateVertexBuffer(
            "TriangleVertexBuffer",
            TRIANGLE_VERTICES.data(),
            bufferSize
        );

    if (!vertexBuffer)
    {
        std::cerr << "Failed to create triangle vertex buffer.\n";
        return false;
    }

    return true;*/
}

bool VulkanTriangleRenderer::CreateGraphicsPipeline()
{
    VulkanShaderModule* vertexShader =
        m_shaderManager.Get("TriangleVertexShader");

    if (!vertexShader)
    {
        vertexShader = m_shaderManager.Create(
            "TriangleVertexShader",
            "../RenderingEngine/Shader/Triangle.vert.spv"
        );
    }

    if (!vertexShader)
        return false;


    VulkanShaderModule* fragmentShader =
        m_shaderManager.Get("TriangleFragmentShader");

    if (!fragmentShader)
    {
        fragmentShader = m_shaderManager.Create(
            "TriangleFragmentShader",
            "../RenderingEngine/Shader/Triangle.frag.spv"
        );
    }

    if (!fragmentShader)
        return false;

    

    VulkanPipelineLayout* pipelineLayout =
        m_pipelineLayoutManager.Get("TriangleLayout");

    if (!pipelineLayout)
        return false;

    VulkanGraphicPipelineCreateInfo pipelineInfo{};

    // Shader stages
    VulkanPipelineShaderStage vertexStage{};
    vertexStage.module = vertexShader->GetHandle();
    vertexStage.Stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertexStage.entryPoint = "main";

    VulkanPipelineShaderStage fragmentStage{};
    fragmentStage.module = fragmentShader->GetHandle();
    fragmentStage.Stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragmentStage.entryPoint = "main";

    pipelineInfo.shader_Stage =
    {
        vertexStage,
        fragmentStage
    };

    // Vertex input
    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(VulkanVertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription positionAttribute{};
    positionAttribute.location = 0;
    positionAttribute.binding = 0;
    positionAttribute.format = VK_FORMAT_R32G32_SFLOAT;
    positionAttribute.offset =
        static_cast<uint32_t>(offsetof(VulkanVertex, position));

    VkVertexInputAttributeDescription colorAttribute{};
    colorAttribute.location = 1;
    colorAttribute.binding = 0;
    colorAttribute.format = VK_FORMAT_R32G32B32_SFLOAT;
    colorAttribute.offset =
        static_cast<uint32_t>(offsetof(VulkanVertex, color));

    pipelineInfo.vertexInput.binding.push_back(binding);
    pipelineInfo.vertexInput.attribute.push_back(positionAttribute);
    pipelineInfo.vertexInput.attribute.push_back(colorAttribute);

    // Input assembly
    pipelineInfo.Topology =
        VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;

    // Rasterization
    pipelineInfo.rasterizationState.CullMode =
        VK_CULL_MODE_NONE;

    pipelineInfo.rasterizationState.frontFace =
        VK_FRONT_FACE_COUNTER_CLOCKWISE;

    // Depth testing
    pipelineInfo.depthStencil.depthTestEnable = VK_TRUE;
    pipelineInfo.depthStencil.depthWriteEnable = VK_TRUE;
    pipelineInfo.depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

    // One color attachment
    pipelineInfo.colorBlend.attachments.resize(1);

    // Dynamic viewport and scissor
    pipelineInfo.dynamic_state.states =
    {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    pipelineInfo.viewportState.viewportCount = 1;
    pipelineInfo.viewportState.scissorCount = 1;

    pipelineInfo.pipeline_layput =
        pipelineLayout->getInstance();

    pipelineInfo.RenderPass =
        m_renderPass.GetHandle();

    pipelineInfo.subpass = 0;

    return m_pipelineManager.CreatePipeline(
        "TrianglePipeline",
        pipelineInfo
    ) != nullptr;
}

bool VulkanTriangleRenderer::CreateFramebuffers()
{
    if (!m_swapchain || !m_renderPass.IsInitialized())
        return false;

    return m_framebufferManager.CreateFrame(
        m_logicalDevice->GetDevice(),
        m_renderPass,
        m_swapchain->getSwapChainImageView(),
        m_depthImages,
        m_swapchain->getExtent()
    );
}

bool VulkanTriangleRenderer::CreateCommandBuffers()
{
    if (!m_swapchain)
        return false;

    return m_commandBufferManager.Initialize(
        m_logicalDevice->GetDevice(),
        m_queueFamilies,
        m_swapchain->getImageCount(),
        0
    );
}

bool VulkanTriangleRenderer::CreateSyncObjects()
{
    VkDevice device = m_logicalDevice->GetDevice();

    // Per-frame image-available semaphores and fences.
    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
    {
        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        if (!CheckVkResult(
            vkCreateSemaphore(
                device,
                &semaphoreInfo,
                nullptr,
                &m_imageAvailableSemaphores[i]),
            "vkCreateSemaphore(imageAvailable)"))
        {
            return false;
        }

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        if (!CheckVkResult(
            vkCreateFence(
                device,
                &fenceInfo,
                nullptr,
                &m_inFlightFences[i]),
            "vkCreateFence"))
        {
            return false;
        }
    }

    // Render-finished semaphores are associated with swapchain images.
    const uint32_t imageCount = m_swapchain->getImageCount();

    m_renderFinishedSemaphores.resize(imageCount);
    m_imagesInFlight.assign(imageCount, VK_NULL_HANDLE);

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    for (uint32_t i = 0; i < imageCount; ++i)
    {
        if (!CheckVkResult(
            vkCreateSemaphore(
                device,
                &semaphoreInfo,
                nullptr,
                &m_renderFinishedSemaphores[i]),
            "vkCreateSemaphore(renderFinished)"))
        {
            return false;
        }
    }

    return true;
}

bool VulkanTriangleRenderer::RecordCommandBuffer(uint32_t imageIndex)
{
    if (imageIndex >= m_commandBufferManager.GetGraphicCommandBufferCount() ||
        imageIndex >= m_framebufferManager.count())
    {
        return false;
    }

    VulkanCommandBuffer& commandBuffer =
        m_commandBufferManager.getGraphicCommandBuffer(imageIndex);

    if (!commandBuffer.Reset())
        return false;

    if (!commandBuffer.Begin())
        return false;

    const VkExtent2D extent = m_swapchain->getExtent();

    VkClearValue clearValues[2]{};

    clearValues[0].color =
    {
        { 0.05f, 0.05f, 0.08f, 1.0f }
    };

    clearValues[1].depthStencil =
    {
        1.0f,
        0
    };

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType =
        VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;

    renderPassInfo.renderPass = m_renderPass.GetHandle();

    renderPassInfo.framebuffer =
        m_framebufferManager.Get(imageIndex).getHandle();

    renderPassInfo.renderArea.offset = { 0, 0 };
    renderPassInfo.renderArea.extent = extent;

    renderPassInfo.clearValueCount = 2;
    renderPassInfo.pClearValues = clearValues;

    vkCmdBeginRenderPass(
        commandBuffer.getHandle(),
        &renderPassInfo,
        VK_SUBPASS_CONTENTS_INLINE
    );

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(extent.width);
    viewport.height = static_cast<float>(extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = extent;

    vkCmdSetViewport(
        commandBuffer.getHandle(),
        0,
        1,
        &viewport
    );

    vkCmdSetScissor(
        commandBuffer.getHandle(),
        0,
        1,
        &scissor
    );

    VulkanPipeline* pipeline =
        m_pipelineManager.Get("TrianglePipeline");

    VulkanBuffer* vertexBuffer =
        m_bufferManager.get("CircleVertexBuffer");

    if (!pipeline || !vertexBuffer)
    {
        vkCmdEndRenderPass(commandBuffer.getHandle());
        commandBuffer.End();
        return false;
    }

    vkCmdBindPipeline(
        commandBuffer.getHandle(),
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        pipeline->getHandle()
    );

    VkBuffer vertexBuffers[] =
    {
        vertexBuffer->getHandler()
    };

    VkDeviceSize offsets[] = { 0 };

    vkCmdBindVertexBuffers(
        commandBuffer.getHandle(),
        0,
        1,
        vertexBuffers,
        offsets
    );

    vkCmdDraw(
        commandBuffer.getHandle(),
        73,
        1,
        0,
        0
    );

    vkCmdEndRenderPass(commandBuffer.getHandle());

    return commandBuffer.End();
}

bool VulkanTriangleRenderer::CreateSwapchainSyncObjects()
{
    VkDevice device = m_logicalDevice->GetDevice();

    const uint32_t imageCount = m_swapchain->getImageCount();

    m_renderFinishedSemaphores.resize(imageCount);
    m_imagesInFlight.assign(imageCount, VK_NULL_HANDLE);

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    for (uint32_t i = 0; i < imageCount; ++i)
    {
        if (!CheckVkResult(
            vkCreateSemaphore(
                device,
                &semaphoreInfo,
                nullptr,
                &m_renderFinishedSemaphores[i]),
            "vkCreateSemaphore(renderFinished)"))
        {
            return false;
        }
    }

    return true;
}

void VulkanTriangleRenderer::DrawFrame()
{
    if (!m_initialized || !m_swapchain)
        return;

    if (m_window->isMinimized())
        return;

    VkDevice device = m_logicalDevice->GetDevice();

    // 1. Wait until this frame's previous submission has finished.
    if (!CheckVkResult(
        vkWaitForFences(
            device,
            1,
            &m_inFlightFences[m_currentFrame],
            VK_TRUE,
            UINT64_MAX),
        "vkWaitForFences"))
    {
        return;
    }

    // 2. Acquire the next swapchain image.
    uint32_t imageIndex = 0;

    VkResult acquireResult = vkAcquireNextImageKHR(
        device,
        m_swapchain->getSwapChain(),
        UINT64_MAX,
        m_imageAvailableSemaphores[m_currentFrame],
        VK_NULL_HANDLE,
        &imageIndex
    );

    if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR)
    {
        RecreateSwapchain();
        return;
    }

    if (acquireResult != VK_SUCCESS &&
        acquireResult != VK_SUBOPTIMAL_KHR)
    {
        CheckVkResult(acquireResult, "vkAcquireNextImageKHR");
        return;
    }

    const bool acquireSuboptimal =
        acquireResult == VK_SUBOPTIMAL_KHR;

    // 3. Wait for any previous frame using this swapchain image.
    if (m_imagesInFlight[imageIndex] != VK_NULL_HANDLE)
    {
        if (!CheckVkResult(
            vkWaitForFences(
                device,
                1,
                &m_imagesInFlight[imageIndex],
                VK_TRUE,
                UINT64_MAX),
            "vkWaitForFences(image)"))
        {
            return;
        }
    }

    m_imagesInFlight[imageIndex] =
        m_inFlightFences[m_currentFrame];

    // 4. Record commands for this image.
    if (!RecordCommandBuffer(imageIndex))
    {
        std::cerr << "Failed to record command buffer.\n";

        // An image has already been acquired. Do not continue
        // rendering with this frame's synchronization state.
        vkDeviceWaitIdle(device);
        RecreateSwapchain();
        return;
    }

    // 5. Reset the fence immediately before submitting work
    // that is expected to signal it.
    if (!CheckVkResult(
        vkResetFences(
            device,
            1,
            &m_inFlightFences[m_currentFrame]),
        "vkResetFences"))
    {
        return;
    }

    VkCommandBuffer commandBuffer =
        m_commandBufferManager
        .getGraphicCommandBuffer(imageIndex)
        .getHandle();

    VkSemaphore waitSemaphores[] =
    {
        m_imageAvailableSemaphores[m_currentFrame]
    };

    VkPipelineStageFlags waitStages[] =
    {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };

    VkSemaphore signalSemaphores[] =
    {
        m_renderFinishedSemaphores[imageIndex]
    };

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;

    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    VkResult submitResult = vkQueueSubmit(
        m_logicalDevice->GetGraphicQueue(),
        1,
        &submitInfo,
        m_inFlightFences[m_currentFrame]
    );

    if (submitResult != VK_SUCCESS)
    {
        CheckVkResult(submitResult, "vkQueueSubmit");

        // The fence was reset but will not be signaled by a
        // successful submission. Stop using this renderer.
        m_initialized = false;
        return;
    }

    // 6. Present the rendered image.
    VkSwapchainKHR swapchains[] =
    {
        m_swapchain->getSwapChain()
    };

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;

    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapchains;
    presentInfo.pImageIndices = &imageIndex;

    VkResult presentResult = vkQueuePresentKHR(
        m_logicalDevice->GetPresentQueue(),
        &presentInfo
    );

    if (presentResult == VK_ERROR_OUT_OF_DATE_KHR ||
        presentResult == VK_SUBOPTIMAL_KHR ||
        acquireSuboptimal ||
        m_window->wasResized())
    {
        RecreateSwapchain();
    }
    else if (presentResult != VK_SUCCESS)
    {
        CheckVkResult(presentResult, "vkQueuePresentKHR");
        return;
    }

    m_currentFrame =
        (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void VulkanTriangleRenderer::RecreateSwapchain()
{
    if (!m_window || !m_swapchain)
        return;

    VkDevice device = m_logicalDevice->GetDevice();

    // Wait until the window has a usable framebuffer size.
    while (m_window->isMinimized())
    {
        if (m_window->ShouldClose())
            return;

        m_window->PollEvent();
    }

    if (vkDeviceWaitIdle(device) != VK_SUCCESS)
    {
        std::cerr << "Failed to wait for device idle during resize.\n";
        return;
    }

    // Destroy resources that depend on the old swapchain.
    m_framebufferManager.Destroy();

    m_commandBufferManager.Destroy();

    m_pipelineManager.DestroyAll();

    m_renderPass.Destroy();

    m_depthImages.clear();

    // Render-finished semaphores are per swapchain image.
    for (VkSemaphore semaphore : m_renderFinishedSemaphores)
    {
        if (semaphore != VK_NULL_HANDLE)
            vkDestroySemaphore(device, semaphore, nullptr);
    }

    m_renderFinishedSemaphores.clear();
    m_imagesInFlight.clear();

    // Recreate the swapchain and its image views.
    if (!m_swapchain->Recreate())
    {
        std::cerr << "Failed to recreate swapchain.\n";
        m_initialized = false;
        return;
    }

    if (!CreateDepthResources() ||
        !CreateRenderPass() ||
        !CreateGraphicsPipeline() ||
        !CreateFramebuffers() ||
        !CreateCommandBuffers() ||
        !CreateSwapchainSyncObjects())
    {
        std::cerr << "Failed to recreate swapchain resources.\n";
        m_initialized = false;
        return;
    }

    m_currentFrame = 0;
    m_window->ResetResizeFlag();

    std::cout << "Swapchain recreated successfully.\n";
}

void VulkanTriangleRenderer::Destroy()
{
    VkDevice device =
        m_logicalDevice
        ? m_logicalDevice->GetDevice()
        : VK_NULL_HANDLE;

    if (device != VK_NULL_HANDLE)
        vkDeviceWaitIdle(device);

    m_initialized = false;

    // Framebuffers depend on render pass, image views and depth images.
    m_framebufferManager.Destroy();

    // Command buffers and their pool.
    m_commandBufferManager.Destroy();

    // Pipelines depend on pipeline layout and render pass.
    m_pipelineManager.Destroy();

    // Shader modules.
    m_shaderManager.Destroy();

    // Pipeline layouts and cache.
    m_pipelineLayoutManager.Destroy();
    m_pipelineCache.Destroy();

    // Render pass and depth images.
    m_renderPass.Destroy();
    m_depthImages.clear();

    // Buffer resources.
    m_bufferManager.Destroy();

    // Upload pool must outlive the upload manager's use of it.
    m_uploadCommandPool.reset();

    // Frame synchronization.
    if (device != VK_NULL_HANDLE)
    {
        for (VkSemaphore semaphore : m_imageAvailableSemaphores)
        {
            if (semaphore != VK_NULL_HANDLE)
                vkDestroySemaphore(device, semaphore, nullptr);
        }

        for (VkSemaphore semaphore : m_renderFinishedSemaphores)
        {
            if (semaphore != VK_NULL_HANDLE)
                vkDestroySemaphore(device, semaphore, nullptr);
        }

        for (VkFence fence : m_inFlightFences)
        {
            if (fence != VK_NULL_HANDLE)
                vkDestroyFence(device, fence, nullptr);
        }
    }

    m_imageAvailableSemaphores.fill(VK_NULL_HANDLE);
    m_renderFinishedSemaphores.clear();
    m_inFlightFences.fill(VK_NULL_HANDLE);
    m_imagesInFlight.clear();

    // Swapchain image views and swapchain.
    if (m_swapchain)
    {
        m_swapchain->DestroySwapChain();
        m_swapchain.reset();
    }

    m_window = nullptr;
    m_physicalDevice = nullptr;
    m_logicalDevice = nullptr;
    m_surface = VK_NULL_HANDLE;

    m_currentFrame = 0;
}