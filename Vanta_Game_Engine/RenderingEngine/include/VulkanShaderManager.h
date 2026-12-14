#pragma once
#include "VulkanShaderModule.h"
#include <memory>
#include <string>
#include <unordered_map>

class VulkanLogicalDeviceProvider;

class VulkanShaderManager
{
public:
	VulkanShaderManager() = default;
	~VulkanShaderManager();

	VulkanShaderManager(const VulkanShaderManager&) = delete;
	VulkanShaderManager& operator=(const VulkanShaderManager&) = delete;

	bool Initialize(const VulkanLogicalDeviceProvider& logicalDevice);

	void Destroy();

	VulkanShaderModule* Create(const std::string& name,
		const std::string& filename);

	VulkanShaderModule* Get(const std::string& name);
	const VulkanShaderModule* Get(
		const std::string& name) const;
	bool Remove(const std::string& name);
	bool Exists(const std::string& name)const;

	void DestroyAll();

	size_t Count() const;

	bool IsInitialized() const;

private:
	const VulkanLogicalDeviceProvider* m_logicalDevice = nullptr;
	std::unordered_map<
		std::string,
		std::unique_ptr<VulkanShaderModule>> m_shaderModules;

	bool m_initialized = false;

};

