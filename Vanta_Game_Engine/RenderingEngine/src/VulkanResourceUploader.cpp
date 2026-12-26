#include "VulkanResourceUploader.h"


bool VulkanResourceUploader::Initialize(
    VulkanBufferManager& bufferManager,
    VulkanUploadManager& uploadManager)
{
    if (m_initialize)
    {
        return m_bufferManager == &bufferManager &&
            m_uploadManager == &uploadManager;
    }

    if (!bufferManager.IsInitialized() ||
        !uploadManager.Initialized())
    {
        std::cerr
            << "VulkanResourceUploader: Required managers "
            << "are not initialized.\n";

        return false;
    }

    m_bufferManager = &bufferManager;
    m_uploadManager = &uploadManager;

    m_initialize = true;

    return true;
}


VulkanBuffer* VulkanResourceUploader::CreateDeviceLocalBuffer(const std::string& name, const void* data, VkDeviceSize size, VkBufferUsageFlags usage)
{
    if (!m_initialize ||
        m_bufferManager == nullptr ||
        m_uploadManager == nullptr)
    {
        std::cerr
            << "VulkanResourceUploader: "
            << "Uploader is not initialized.\n";

        return nullptr;
    }

    if (name.empty() ||
        data == nullptr ||
        size == 0 ||
        usage == 0)
    {
        std::cerr
            << "VulkanResourceUploader: "
            << "Invalid buffer creation arguments.\n";

        return nullptr;
    }

    VulkanBufferDescription description{};
    description.size = size;
    description.usage = usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

    description.memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    /*
        * Create the destination buffer.
     */


    VulkanBuffer* destinationBuffer = m_bufferManager->Create(name, description);
    if (destinationBuffer == nullptr)
    {
        std::cerr
            << "VulkanResourceUploader: "
            << "Failed to create destination buffer.\n";
        return nullptr;

    }
    /*
       * Upload CPU data into the destination buffer.
       */

    if (!m_uploadManager->UploadBuffer(data, size, *destinationBuffer))
    {
        std::cerr
            << "VulkanResourceUploader: "
            << "Failed to upload buffer data.\n";

        m_bufferManager->Remove(name);

        return nullptr;
    }
    return destinationBuffer;

}

VulkanBuffer* VulkanResourceUploader::CreateVertexBuffer(const std::string& name, const void* vertices, VkDeviceSize size)
{
    return CreateDeviceLocalBuffer(name, vertices, size, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
}

VulkanBuffer* VulkanResourceUploader::CreateIndexBuffer(const std::string& name, const void* indices, VkDeviceSize size)
{
    return CreateDeviceLocalBuffer(
        name,
        indices,
        size,
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT
    );
}

bool VulkanResourceUploader::UploadToExisitBuffer(const void* data, VkDeviceSize size, VulkanBuffer& destinationBuffer, VkDeviceSize destinationOffset)
{
    
    if (!m_initialize ||
        m_uploadManager == nullptr ||
        data == nullptr ||
        size == 0)
    {
        return false;
    }


    return m_uploadManager->UploadBuffer(data, size, destinationBuffer, destinationOffset);


}
