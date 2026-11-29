#include "VulkanShaderModule.h"
#include <fstream>
#include<iostream>
#include<iterator>
#include<utility>


VulkanShaderModule::~VulkanShaderModule()
{
    Destroy();
}

VulkanShaderModule::VulkanShaderModule(VulkanShaderModule&& other) noexcept
{
    m_device = other.m_device;
    m_shaderModule = other.m_shaderModule;
    m_Initialize = other.m_Initialize;

    other.m_device = VK_NULL_HANDLE;
    other.m_shaderModule = VK_NULL_HANDLE;
    other.m_Initialize = false;
}

VulkanShaderModule& VulkanShaderModule::operator=(VulkanShaderModule&& other) noexcept
{
    if (this != &other)
    {
        Destroy();

        m_device = other.m_device;
        m_shaderModule = other.m_shaderModule;
        m_Initialize = other.m_Initialize;

        other.m_device = VK_NULL_HANDLE;
        other.m_shaderModule = VK_NULL_HANDLE;
        other.m_Initialize = false;
    }

    return *this;
}

bool VulkanShaderModule::Create(VkDevice device, const std::string& filename)
{
    Destroy();

    if (device == VK_NULL_HANDLE)
        return false;

    std::vector<uint32_t> code;
    if(!LoadFile(filename,code))
        return false;

    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;

    createInfo.codeSize = code.size() * sizeof(uint32_t);
    createInfo.pCode = code.data();
    if (vkCreateShaderModule(device, &createInfo, nullptr, &m_shaderModule) != VK_SUCCESS)
    {
        std::cerr << "ShaderModule: vkCreateShaderModule failed.\n";
        return false;
    }

    m_device = device;
    m_Initialize = true;

    return true;
}

void VulkanShaderModule::Destroy()
{
    if(m_shaderModule!=VK_NULL_HANDLE&&m_device !=VK_NULL_HANDLE)
    { 
        vkDestroyShaderModule(m_device,m_shaderModule,nullptr);
    }
    m_shaderModule = VK_NULL_HANDLE;
    m_device = VK_NULL_HANDLE;
    m_Initialize = false;
}

bool VulkanShaderModule::LoadFile(const std::string& filename, std::vector<uint32_t>& code)
{
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open())
    {
        std::cerr << "ShaderModule: Cannot open " << filename << '\n';
        return false;

    }

    const std::streamsize fileSize = file.tellg();
    if (fileSize <= 0 || fileSize % sizeof(uint32_t) != 0)
    {

        std::cerr << "ShaderModule: Invalid SPIR-V file size.\n";
        return false;
    }

    code.resize(static_cast<size_t>(fileSize) / sizeof(uint32_t));

    file.seekg(0);
    if (!file.read(
        reinterpret_cast<char*>(code.data()),
        fileSize))
    {
        std::cerr << "ShaderModule: Failed to read shader.\n";
        return false;
    }

    return true;
}
