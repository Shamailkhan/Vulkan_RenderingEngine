#include "VulkanUploadManager.h"

#include "VulkanSingleTimeCommand.h"
#include <iostream>


bool VulkanUploadManager::Initialize(
    const VulkanLogicalDeviceProvider& logicalDevice,
    const VulkanPhysicalDeviceProvider& physicalDevice,
    std::shared_ptr<VulkanCommandPool> commandPool)
{
    if (logicalDevice.GetDevice() == VK_NULL_HANDLE ||
        physicalDevice.getPhysicalDevice() == VK_NULL_HANDLE ||
        logicalDevice.GetGraphicQueue() == VK_NULL_HANDLE ||
        !commandPool)
    {
        std::cerr << "VulkanUploadManager: Invalid providers.\n";
        return false;
    }

    if (!commandPool->InInitialized())
    {
        std::cerr << "VulkanUploadManager: Command pool not initialized.\n";
        return false;
    }

    if (commandPool->getDevice() != logicalDevice.GetDevice())
    {
        std::cerr << "VulkanUploadManager: Command pool belongs to a different logical device.\n";
        return false;
    }

    m_logicalDevice = &logicalDevice;
    m_physicalDevice = &physicalDevice;
    m_commandPool = std::move(commandPool);

    isInitialize = true;
    return true;
}
bool VulkanUploadManager::UploadBuffer(
    const void* sourceData,
    VkDeviceSize size,
    VulkanBuffer& destinationBuffer,
    VkDeviceSize destinationOffset)
{
    if (!ValidateUpload(
        sourceData,
        size,
        destinationBuffer,
        destinationOffset))
    {
        std::cerr
            << "VulkanUploadManager: Invalid upload request.\n";

        return false;
    }

    VulkanBufferDescription stagingDescription{};

    stagingDescription.size = size;

    stagingDescription.usage =
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

    stagingDescription.memoryProperties =
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    VulkanBuffer stagingBuffer;

    if (!stagingBuffer.Create(
        *m_logicalDevice,
        *m_physicalDevice,
        stagingDescription))
    {
        return false;
    }

    if (!stagingBuffer.Write(sourceData, size))
    {
        return false;
    }

    VulkanSingleTimeCommand singleTimeCommand;

    if (!singleTimeCommand.Begin(
        m_logicalDevice->GetDevice(),
        m_commandPool))
    {
        return false;
    }

    VkBufferCopy copyRegion{};

    copyRegion.srcOffset = 0;
    copyRegion.dstOffset = destinationOffset;
    copyRegion.size = size;

    vkCmdCopyBuffer(
        singleTimeCommand.GetCommandBuffer().getHandle(),
        stagingBuffer.getHandler(),
        destinationBuffer.getHandler(),
        1,
        &copyRegion
    );

    if (!singleTimeCommand.EndAndSubmit(
        m_logicalDevice->GetGraphicQueue()))
    {
        return false;
    }

    return true;
}

const bool VulkanUploadManager::ValidateUpload(
	const void* sourceData,
	VkDeviceSize size,
	const VulkanBuffer& destinationBuffer,
	VkDeviceSize destinationOffset) const
{
	if (!isInitialize ||
		sourceData == nullptr ||
		size == 0 ||
		!destinationBuffer.isCreated())
	{
		return false;
	}

	if (!(destinationBuffer.GetUsage() &
		VK_BUFFER_USAGE_TRANSFER_DST_BIT))
	{
		return false;
	}

	if (destinationOffset > destinationBuffer.GetSize() ||
		size > destinationBuffer.GetSize() - destinationOffset)
	{
		return false;
	}

	return true;
}