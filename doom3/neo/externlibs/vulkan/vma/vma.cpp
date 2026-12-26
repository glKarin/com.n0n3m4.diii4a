#include "vma.h"

#define VMA_IMPLEMENTATION
#include "vk_mem_alloc.h"

/**
 * Map memory with range
 */
VkResult vmaMapMemory2(
	VmaAllocator allocator,
	VmaAllocation allocation,
	VkDeviceSize offset,
	VkDeviceSize size,
	void** ppData )
{
	VMA_ASSERT( allocator && allocation && ppData );

	VMA_DEBUG_GLOBAL_MUTEX_LOCK

    return allocator->Map(allocation, offset, size, ppData);
}

/**
 * Get memory allocation size
 */
VkDeviceSize vmaGetAllocationSize(VmaAllocation allocation)
{
	return allocation->GetSize();
}

/**
 * Get memory allocation alignment
 */
VkDeviceSize vmaGetAllocationAlignment(VmaAllocation allocation)
{
	return allocation->GetAlignment();
}

