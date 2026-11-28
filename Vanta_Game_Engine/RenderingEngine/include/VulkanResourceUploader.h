#pragma once

#include "VulkanBufferManager.h"
#include "VulkanUploadManager.h"
#include <string>

class  VulkanResourceUploader
{

public:

	VulkanResourceUploader() = default;
	~VulkanResourceUploader() = default;


	VulkanResourceUploader(const VulkanResourceUploader&) = delete;
	VulkanResourceUploader& operator=(VulkanResourceUploader&) = delete;

	bool Initialize(VulkanBufferManager& bufferManager,
		VulkanUploadManager& uploadManager);

	VulkanBuffer* CreateDeviceLocalBuffer(const std::string& name, const void* data,
		VkDeviceSize size, VkBufferUsageFlags usage);


	VulkanBuffer* CreateVertexBuffer(const std::string& name, const void* vertices,
		VkDeviceSize size);

	VulkanBuffer* CreateIndexBuffer(const std::string& name, const void* indices
		, VkDeviceSize size);



	bool UploadToExisitBuffer(const void* data, VkDeviceSize size,
		VulkanBuffer& destinationBuffer, VkDeviceSize destinationOffset = 0);

	bool isInitialize() { return m_initialize; }

private:
	VulkanBufferManager* m_bufferManager = nullptr;

	VulkanUploadManager* m_uploadManager = nullptr;
	bool m_initialize = false;


};

