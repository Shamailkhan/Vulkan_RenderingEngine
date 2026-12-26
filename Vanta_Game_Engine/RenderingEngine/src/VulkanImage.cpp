
#include "VulkanImage.h"

#include <iostream>
#include <limits>

VulkanImage::~VulkanImage()
{
    Destroy();
}

VulkanImage::VulkanImage(VulkanImage&& other) noexcept
    : m_device(other.m_device),
    m_memory(other.m_memory),
    m_image(other.m_image),
    m_format(other.m_format),
    m_width(other.m_width),
    m_height(other.m_height)
{
    other.m_device = VK_NULL_HANDLE;
    other.m_memory = VK_NULL_HANDLE;
    other.m_image = VK_NULL_HANDLE;
    other.m_format = VK_FORMAT_UNDEFINED;
    other.m_width = 0;
    other.m_height = 0;
}

VulkanImage& VulkanImage::operator=(VulkanImage&& other) noexcept
{
    if (this == &other)
        return *this;

    Destroy();

    m_device = other.m_device;
    m_memory = other.m_memory;
    m_image = other.m_image;
    m_format = other.m_format;
    m_width = other.m_width;
    m_height = other.m_height;

    other.m_device = VK_NULL_HANDLE;
    other.m_memory = VK_NULL_HANDLE;
    other.m_image = VK_NULL_HANDLE;
    other.m_format = VK_FORMAT_UNDEFINED;
    other.m_width = 0;
    other.m_height = 0;

    return *this;
}

uint32_t VulkanImage::FindMemoryType(
    VkPhysicalDevice physicalDevice,
    uint32_t typeFilter,
    VkMemoryPropertyFlags properties) const
{
    VkPhysicalDeviceMemoryProperties memoryProperties{};

    vkGetPhysicalDeviceMemoryProperties(
        physicalDevice,
        &memoryProperties
    );

    for (uint32_t i = 0;
        i < memoryProperties.memoryTypeCount;
        ++i)
    {
        const bool typeSupported =
            (typeFilter & (1u << i)) != 0;

        const bool propertiesSupported =
            (memoryProperties.memoryTypes[i].propertyFlags
                & properties) == properties;

        if (typeSupported && propertiesSupported)
            return i;
    }

    return UINT32_MAX;
}

bool VulkanImage::Create(
    VkDevice device,
    VkPhysicalDevice physical,
    uint32_t width,
    uint32_t height,
    VkFormat format,
    VkImageTiling tiling,
    VkImageUsageFlags usage,
    VkMemoryPropertyFlags memoryProperties)
{
    if (device == VK_NULL_HANDLE ||
        physical == VK_NULL_HANDLE)
    {
        std::cerr << "VulkanImage: Invalid device.\n";
        return false;
    }

    if (width == 0 || height == 0)
    {
        std::cerr << "VulkanImage: Invalid image dimensions.\n";
        return false;
    }

    if (format == VK_FORMAT_UNDEFINED || usage == 0)
    {
        std::cerr << "VulkanImage: Invalid format or usage.\n";
        return false;
    }

    if (tiling != VK_IMAGE_TILING_OPTIMAL &&
        tiling != VK_IMAGE_TILING_LINEAR)
    {
        std::cerr << "VulkanImage: Invalid image tiling.\n";
        return false;
    }

    // Release any previously owned image.
    Destroy();

    m_device = device;
    m_format = format;
    m_width = width;
    m_height = height;

    VkImageCreateInfo imageInfo{};

    imageInfo.sType =
        VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;

    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = format;

    imageInfo.extent.width = width;
    imageInfo.extent.height = height;
    imageInfo.extent.depth = 1;

    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;

    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;

    imageInfo.tiling = tiling;
    imageInfo.usage = usage;

    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkResult result = vkCreateImage(
        m_device,
        &imageInfo,
        nullptr,
        &m_image
    );

    if (result != VK_SUCCESS)
    {
        std::cerr
            << "VulkanImage: vkCreateImage failed: "
            << result << '\n';

        Destroy();
        return false;
    }

    VkMemoryRequirements requirements{};

    vkGetImageMemoryRequirements(
        m_device,
        m_image,
        &requirements
    );

    const uint32_t memoryTypeIndex =
        FindMemoryType(
            physical,
            requirements.memoryTypeBits,
            memoryProperties
        );

    if (memoryTypeIndex == UINT32_MAX)
    {
        std::cerr
            << "VulkanImage: No suitable memory type found.\n";

        Destroy();
        return false;
    }

    VkMemoryAllocateInfo allocationInfo{};

    allocationInfo.sType =
        VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;

    allocationInfo.allocationSize = requirements.size;

    allocationInfo.memoryTypeIndex = memoryTypeIndex;

    result = vkAllocateMemory(
        m_device,
        &allocationInfo,
        nullptr,
        &m_memory
    );

    if (result != VK_SUCCESS)
    {
        std::cerr
            << "VulkanImage: vkAllocateMemory failed: "
            << result << '\n';

        Destroy();
        return false;
    }

    result = vkBindImageMemory(
        m_device,
        m_image,
        m_memory,
        0
    );

    if (result != VK_SUCCESS)
    {
        std::cerr
            << "VulkanImage: vkBindImageMemory failed: "
            << result << '\n';

        Destroy();
        return false;
    }

    return true;
}

void VulkanImage::Destroy()
{
    if (m_device != VK_NULL_HANDLE)
    {
        if (m_image != VK_NULL_HANDLE)
        {
            vkDestroyImage(
                m_device,
                m_image,
                nullptr
            );
        }

        if (m_memory != VK_NULL_HANDLE)
        {
            vkFreeMemory(
                m_device,
                m_memory,
                nullptr
            );
        }
    }

    m_device = VK_NULL_HANDLE;
    m_image = VK_NULL_HANDLE;
    m_memory = VK_NULL_HANDLE;

    m_format = VK_FORMAT_UNDEFINED;

    m_width = 0;
    m_height = 0;
}
