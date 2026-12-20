#pragma once
#include "VulkanCommandPool.h"
#include "VulkanCommandBuffer.h"
#include"vulkan/vulkan.h"
#include <memory>
enum class SingleTimeCommandState
	{
		Idle,
			Recording,
			Executable,
			PendingCompletion,
			Completed,
			Failed
	};

class   VulkanSingleTimeCommand
{
	

public:
	VulkanSingleTimeCommand() = default;
	~VulkanSingleTimeCommand();

	VulkanSingleTimeCommand(const VulkanSingleTimeCommand&) = delete;
	VulkanSingleTimeCommand& operator=(const VulkanSingleTimeCommand&) = delete;

	bool Begin(VkDevice device, std::shared_ptr<VulkanCommandPool> commandPool);
	bool EndAndSubmit(VkQueue queue);
	// Retry completion wait after an earlier failure.
	bool WaitForCompletion(VkQueue queue);

	VulkanCommandBuffer& GetCommandBuffer();
	const VulkanCommandBuffer& GetCommandBuffer()const;
	bool Active()const { return m_state != SingleTimeCommandState::Idle; }
	SingleTimeCommandState GetState() const
	{
		return m_state;
	}
private:
	void CleanUp();
	VkDevice m_device = VK_NULL_HANDLE;
	std::shared_ptr<VulkanCommandPool> m_commandPool;
	VulkanCommandBuffer m_Commandbuffer;

	SingleTimeCommandState m_state =
		SingleTimeCommandState::Idle;


};

