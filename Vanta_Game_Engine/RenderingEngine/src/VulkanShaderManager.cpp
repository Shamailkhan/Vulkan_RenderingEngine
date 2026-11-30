#include "VulkanShaderManager.h"

VulkanShaderManager::~VulkanShaderManager()
{
}

bool VulkanShaderManager::Initialize(const VulkanLogicalDeviceProvider& logicalDevice)
{
	return false;
}

VulkanShaderModule* VulkanShaderManager::Create(const std::string& name, const std::string& filename)
{
	return nullptr;
}

VulkanShaderModule* VulkanShaderManager::Get(const std::string& name)
{

}
const VulkanShaderModule* VulkanShaderManager::Get(
	const std::string& name) const
{

}
