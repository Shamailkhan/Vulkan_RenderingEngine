#pragma once
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include <GLFWWindow.h>
#include<VulkanPhysicalDeviceProvider.h>
#include<VulkanLogicalDeviceProvider.h>
#include <VulkanSwapchainProvider.h>
#include<VulkanDepthImage.h>
#include<VulkanRenderPass.h>
#include <VulkanFramebufferManager.h>
#include <VulkanCommandBufferManager.h>
#include <VulkanBufferManager.h>
#include <VulkanUploadManager.h>
#include <VulkanResourceUploader.h>
#include <VulkanShaderManager.h>
#include <VulkanPipelineCache.h>
#include <VulkanPipelineLayoutManager.h>
#include <VulkanPipelineManager.h>
#include <VulkanCommandPool.h>

struct VulkanTriangleVertex
{
    glm::vec2 position;
    glm::vec3 color;
};

class VulkanTriangleRenderer
{
public:

    bool Initialize(
        GLFWWindow& window,
        VulkanPhysicalDeviceProvider& physicalDevice,
        VulkanLogicalDeviceProvider& logicalDevice,
        VkSurfaceKHR surface,
        const QueueFamilyIndices& queueFamilies
    );

    void DrawFrame();

    void RecreateSwapchain();

    void Destroy();

private:

    bool CreateSwapchainResources();

    bool CreateDepthResources();

    bool CreateRenderPass();

    bool CreateGraphicsPipeline();

    bool CreateVertexBuffer();

    bool CreateFramebuffers();

    bool CreateCommandBuffers();

    bool CreateSyncObjects();

    bool RecordCommandBuffer(
        uint32_t imageIndex
    );

private:
    bool CreateSwapchainSyncObjects();

    static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

    GLFWWindow* m_window = nullptr;
    VulkanPhysicalDeviceProvider* m_physicalDevice = nullptr;
    VulkanLogicalDeviceProvider* m_logicalDevice = nullptr;

    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    QueueFamilyIndices m_queueFamilies{};

    // Swapchain and render resources
    std::unique_ptr<VulkanSwapchainProvider> m_swapchain;
    std::vector<VulkanDepthImage> m_depthImages;
    VulkanRenderPass m_renderPass;
    VulkanFramebufferManager m_framebufferManager;

    // Commands
    VulkanCommandBufferManager m_commandBufferManager;

    // Buffers and uploads
    VulkanBufferManager m_bufferManager;
    std::shared_ptr<VulkanCommandPool> m_uploadCommandPool;
    VulkanUploadManager m_uploadManager;
    VulkanResourceUploader m_resourceUploader;

    // Shaders and pipeline
    VulkanShaderManager m_shaderManager;
    VulkanPipelineCache m_pipelineCache;
    VulkanPipelineLayoutManager m_pipelineLayoutManager;
    VulkanPipelineManager m_pipelineManager;

    // Synchronization
    std::array<VkSemaphore, MAX_FRAMES_IN_FLIGHT> m_imageAvailableSemaphores{};
    std::vector<VkSemaphore> m_renderFinishedSemaphores;
    std::array<VkFence, MAX_FRAMES_IN_FLIGHT> m_inFlightFences{};
    std::vector<VkFence> m_imagesInFlight;

    uint32_t m_currentFrame = 0;
    bool m_initialized = false;

};