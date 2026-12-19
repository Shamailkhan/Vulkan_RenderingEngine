#include "VulkanSingleTimeCommand.h"
#include <iostream>
VulkanSingleTimeCommand::~VulkanSingleTimeCommand()
{
    if (m_state == SingleTimeCommandState::PendingCompletion)
    {
        // Before releasing the pool, establish that the GPU
        // is no longer using its command buffer.
        VkResult result = vkDeviceWaitIdle(m_device);

        if (result != VK_SUCCESS)
        {
            std::cerr
                << "VulkanSingleTimeCommand: "
                << "Device wait failed during destruction. "
                << "VkResult = " << result << '\n';

            // Do not manually free a potentially pending buffer.
            // The Vulkan device must now follow its device-lost
            // or shutdown recovery path.
            return;
        }
    }

    CleanUp();
}

bool VulkanSingleTimeCommand::Begin(
    VkDevice device,
    std::shared_ptr<VulkanCommandPool> commandPool)
{
    if (m_state != SingleTimeCommandState::Idle)
    {
        std::cerr
            << "VulkanSingleTimeCommand: "
            << "A command is already active.\n";

        return false;
    }

    if (device == VK_NULL_HANDLE)
    {
        std::cerr
            << "VulkanSingleTimeCommand: Invalid VkDevice.\n";

        return false;
    }

    if (!commandPool || !commandPool->InInitialized())
    {
        std::cerr
            << "VulkanSingleTimeCommand: "
            << "Invalid or uninitialized command pool.\n";

        return false;
    }

    if (!commandPool->AcquireUse())
        return false;

    m_device = device;
    m_commandPool = std::move(commandPool);

    VkCommandBufferAllocateInfo allocateInfo{};

    allocateInfo.sType =
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;

    allocateInfo.commandPool =
        m_commandPool->GetHandle();

    allocateInfo.level =
        VK_COMMAND_BUFFER_LEVEL_PRIMARY;

    allocateInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;

    VkResult result = vkAllocateCommandBuffers(
        m_device,
        &allocateInfo,
        &commandBuffer
    );

    if (result != VK_SUCCESS)
    {
        std::cerr
            << "VulkanSingleTimeCommand: "
            << "Failed to allocate command buffer. "
            << "VkResult = " << result << '\n';

        CleanUp();
        return false;
    }

    m_Commandbuffer.SetHandle(
        commandBuffer,
        VK_COMMAND_BUFFER_LEVEL_PRIMARY
    );

    if (!m_Commandbuffer.Begin(
        VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT))
    {
        // Allocation succeeded, but recording failed.
        // No submission occurred, so freeing is safe.
        CleanUp();
        return false;
    }

    m_state = SingleTimeCommandState::Recording;

    return true;
}
bool VulkanSingleTimeCommand::EndAndSubmit(VkQueue queue)
{
    if (m_state != SingleTimeCommandState::Recording)
    {
        std::cerr
            << "VulkanSingleTimeCommand: "
            << "Command is not recording.\n";

        return false;
    }

    if (queue == VK_NULL_HANDLE)
    {
        std::cerr
            << "VulkanSingleTimeCommand: Invalid VkQueue.\n";

        return false;
    }

    // -------------------------------------------------
    // 1. Finish recording
    // -------------------------------------------------

    if (!m_Commandbuffer.End())
    {
        // Recording failed. Nothing was submitted.
        CleanUp();
        return false;
    }

    m_state = SingleTimeCommandState::Executable;

    VkCommandBuffer commandBuffer =
        m_Commandbuffer.getHandle();

    VkSubmitInfo submitInfo{};

    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    submitInfo.commandBufferCount = 1;

    submitInfo.pCommandBuffers = &commandBuffer;

    // -------------------------------------------------
    // 2. Submit command buffer
    // -------------------------------------------------

    VkResult result = vkQueueSubmit(
        queue,
        1,
        &submitInfo,
        VK_NULL_HANDLE
    );

    if (result != VK_SUCCESS)
    {
        std::cerr
            << "VulkanSingleTimeCommand: "
            << "Submission failed. VkResult = "
            << result << '\n';

        // Submission failed; GPU did not accept this submission.
        CleanUp();
        return false;
    }

    // Submission succeeded.
    // The GPU may now be using this command buffer.

    m_state = SingleTimeCommandState::PendingCompletion;

    // -------------------------------------------------
    // 3. Wait for GPU completion
    // -------------------------------------------------

    return WaitForCompletion(queue);
}
bool VulkanSingleTimeCommand::WaitForCompletion(VkQueue queue)
{
    if (m_state != SingleTimeCommandState::PendingCompletion)
    {
        std::cerr
            << "VulkanSingleTimeCommand: "
            << "No pending submission to wait for.\n";

        return false;
    }

    if (queue == VK_NULL_HANDLE)
    {
        std::cerr
            << "VulkanSingleTimeCommand: Invalid VkQueue.\n";

        return false;
    }

    VkResult result = vkQueueWaitIdle(queue);

    if (result != VK_SUCCESS)
    {
        std::cerr
            << "VulkanSingleTimeCommand: "
            << "GPU completion wait failed. "
            << "VkResult = " << result << '\n';

        // CRITICAL:
        // Do not free the command buffer.
        // Do not release the command pool.
        // Do not reset the state to Idle.

        return false;
    }

    // GPU completion is now established.
    m_state = SingleTimeCommandState::Completed;

    CleanUp();

    return true;
}

VulkanCommandBuffer& VulkanSingleTimeCommand::GetCommandBuffer()
{
    return m_Commandbuffer;
}

const VulkanCommandBuffer& VulkanSingleTimeCommand::GetCommandBuffer() const
{
    return m_Commandbuffer;
}

void VulkanSingleTimeCommand::CleanUp()
{
    VkCommandBuffer commandBuffer =
        m_Commandbuffer.getHandle();

    // Free only when a valid command buffer and pool exist.
    if (m_device != VK_NULL_HANDLE &&
        m_commandPool &&
        commandBuffer != VK_NULL_HANDLE)
    {
        vkFreeCommandBuffers(
            m_device,
            m_commandPool->GetHandle(),
            1,
            &commandBuffer
        );
    }

    m_Commandbuffer.Clear();

    if (m_commandPool)
    {
        m_commandPool->ReleaseUse();
        m_commandPool.reset();
    }

    m_device = VK_NULL_HANDLE;

    m_state = SingleTimeCommandState::Idle;
}

