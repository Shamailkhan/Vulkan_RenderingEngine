#include "VulkanFramebufferManager.h"
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>
VulkanFramebufferManager::~VulkanFramebufferManager()
{
	Destroy();

}



bool VulkanFramebufferManager::CreateFrame(
    VkDevice device,
    const VulkanRenderPass& renderpass,
    const std::vector<VulkanImageView>& swapChainImageView,
    const std::vector<VulkanDepthImage>& depthImages,
    VkExtent2D extent)
{
    if (m_Initialize)
    {
        Destroy();
    }

    if (device == VK_NULL_HANDLE)
    {
        std::cout
            << "VulkanFramebufferManager::Create - "
            "invalid VkDevice\n";

        return false;
    }

    if (!renderpass.IsInitialized())
    {
        std::cout
            << "VulkanFramebufferManager::Create - "
            "render pass is not initialized\n";

        return false;
    }

    // Validate swapchain image views.
    if (swapChainImageView.empty())
    {
        std::cout
            << "VulkanFramebufferManager::Create - "
            "swapchain image view list is empty\n";

        return false;
    }

    // Validate depth image views.
    if (depthImages.empty())
    {
        std::cout
            << "VulkanFramebufferManager::Create - "
            "depth image view list is empty\n";

        return false;
    }

    // Every swapchain image must have its own depth image view.
    if (swapChainImageView.size() != depthImages.size())
    {
        std::cout
            << "VulkanFramebufferManager::Create - "
            "swapchain image view count and depth view count "
            "do not match\n";

        return false;
    }

    if (extent.width == 0 || extent.height == 0)
    {
        std::cerr
            << "VulkanFramebufferManager::Create - "
            "invalid framebuffer extent\n";

        return false;
    }

    // Temporary framebuffer collection.
    std::vector<VulkanFramebuffer> newFrameBuffer;

    newFrameBuffer.reserve(swapChainImageView.size());

    // One framebuffer per swapchain image.
    for (size_t i = 0;
        i < swapChainImageView.size();
        ++i)
    {
        const VulkanImageView& swapChainView =
            swapChainImageView[i];

        const VulkanImageView& depthView =
            depthImages[i].GetImageViewObject();

        // Validate swapchain image view.
        if (!swapChainView.IsCreated())
        {
            std::cout
                << "VulkanFramebufferManager::Create - "
                "invalid swapchain image view at index "
                << i << '\n';

            return false;
        }

        // Validate corresponding depth image view.
        if (!depthView.IsCreated())
        {
            std::cout
                << "VulkanFramebufferManager::Create - "
                "invalid depth image view at index "
                << i << '\n';

            return false;
        }

        VulkanFramebuffer buffer;

        // Each framebuffer gets its own depth attachment.
        if (!buffer.Initialize(
            device,
            renderpass,
            swapChainView,
            depthView,
            extent))
        {
            std::cout
                << "VulkanFramebufferManager::Create - "
                "failed to create framebuffer at index "
                << i << '\n';

            return false;
        }

        newFrameBuffer.push_back(std::move(buffer));
    }

    // Commit only when every framebuffer succeeds.
    m_frameBuffers = std::move(newFrameBuffer);

    m_extents = extent;

    m_Initialize = true;

    return true;
}

void VulkanFramebufferManager::Destroy()
{
	/*
	 * Clearing the vector destroys every
	 * VulkanFramebuffer.
	 *
	 * VulkanFramebuffer::~VulkanFramebuffer()
	 * calls Destroy(), which destroys its VkFramebuffer.
	 */

	m_frameBuffers.clear();
	m_extents = {};
	m_Initialize = false;

}
const VulkanFramebuffer& VulkanFramebufferManager::Get(uint32_t imageIndex)const
{
	return m_frameBuffers.at(imageIndex);
}