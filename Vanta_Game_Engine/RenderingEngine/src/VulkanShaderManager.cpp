#include "VulkanShaderManager.h"
#include "VulkanLogicalDeviceProvider.h"

#include <iostream>
#include <utility>

VulkanShaderManager::~VulkanShaderManager()
{
	Destroy();
}



bool VulkanShaderManager::Initialize(
	const VulkanLogicalDeviceProvider& logicalDevice)
{
	if (logicalDevice.GetDevice() == VK_NULL_HANDLE)
	{
		std::cerr
			<< "VulkanShaderManager: Invalid logical device.\n";

		return false;
	}

	if (m_initialized)
	{
		return m_logicalDevice == &logicalDevice &&
			m_logicalDevice->GetDevice() ==
			logicalDevice.GetDevice();
	}

	m_logicalDevice = &logicalDevice;
	m_initialized = true;

	return true;
}

VulkanShaderModule* VulkanShaderManager::Create(const std::string& name, const std::string& filename)
{
	if (!m_initialized || m_logicalDevice == nullptr)
	{
		std::cerr
			<< "VulkanShaderManager: Manager is not initialized.\n";

		return nullptr;
	}

	if (name.empty() || filename.empty())
	{
		std::cerr
			<< "VulkanShaderManager: Invalid shader name or filename.\n";

		return nullptr;
	}

	if (Exists(name))
	{
		std::cerr
			<< "VulkanShaderManager: Shader already exists: "
			<< name << '\n';

		return nullptr;
	}

	auto shader = std::make_unique<VulkanShaderModule>();
	if (!shader->Create(m_logicalDevice->GetDevice(), filename))
	{
		std::cerr
			<< "VulkanShaderManager: Failed to create shader: "
			<< name << '\n';

		return nullptr;
	}

	VulkanShaderModule* result = shader.get();
	m_shaderModules.emplace(name, std::move(shader));
	
	return result;
}

VulkanShaderModule* VulkanShaderManager::Get(const std::string& name)
{

	auto it = m_shaderModules.find(name);

	if (it == m_shaderModules.end())
		return nullptr;

	return it->second.get();
}
const VulkanShaderModule* VulkanShaderManager::Get(
	const std::string& name) const
{
	auto it = m_shaderModules.find(name);

	if (it == m_shaderModules.end())
	{
		return nullptr;
	}

	return it->second.get();
}

bool VulkanShaderManager::Remove(
	const std::string& name)
{

	auto it = m_shaderModules.find(name);

	if (it == m_shaderModules.end())
	{
		return false;
	}

	m_shaderModules.erase(it);

	return true;

}
bool VulkanShaderManager::Exists(
	const std::string& name
) const
{
	return m_shaderModules.find(name) != m_shaderModules.end();
}

void VulkanShaderManager::DestroyAll()
{
	m_shaderModules.clear();
}

void VulkanShaderManager::Destroy()
{
	DestroyAll();

	m_logicalDevice = nullptr;

	m_initialized = false;
}

size_t VulkanShaderManager::Count() const
{
	return m_shaderModules.size();
}

bool VulkanShaderManager::IsInitialized() const
{
	return m_initialized;
}