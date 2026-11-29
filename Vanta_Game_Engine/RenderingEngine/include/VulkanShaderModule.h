#pragma once
#include <vulkan/vulkan.h>
#include <string>
#include <vector>
#include<cstdint>


class VulkanShaderModule
{

public:
	VulkanShaderModule() = default;
	~VulkanShaderModule();

	VulkanShaderModule(const VulkanShaderModule&) = delete;
	VulkanShaderModule& operator=(const VulkanShaderModule&) = delete;

	VulkanShaderModule(VulkanShaderModule&& other) noexcept;
	VulkanShaderModule& operator=(VulkanShaderModule&& other) noexcept;

	bool Create(VkDevice device, const std::string& filename);
	void Destroy();


	VkShaderModule GetHandle()const { return m_shaderModule; }
	bool isCreated()const { return m_Initialize; }

private:
	bool LoadFile(const std::string& filename, std::vector<uint32_t>& code);

private:
	VkDevice m_device = VK_NULL_HANDLE;
	VkShaderModule m_shaderModule = VK_NULL_HANDLE;
	bool m_Initialize = false;




};

