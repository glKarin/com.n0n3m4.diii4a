
#define PFN_vkGetBufferMemoryRequirements2KHR PFN_vkGetBufferMemoryRequirements2
#define PFN_vkGetImageMemoryRequirements2KHR PFN_vkGetImageMemoryRequirements2
#define PFN_vkBindBufferMemory2KHR PFN_vkBindBufferMemory2
#define PFN_vkGetPhysicalDeviceMemoryProperties2KHR PFN_vkGetPhysicalDeviceMemoryProperties2
#define PFN_vkBindImageMemory2KHR PFN_vkBindImageMemory2
#define PFN_vkGetPhysicalDeviceProperties2KHR PFN_vkGetPhysicalDeviceProperties2

typedef struct VkPhysicalDeviceProperties2 VkPhysicalDeviceProperties2KHR;
typedef struct VkMemoryDedicatedAllocateInfo VkMemoryDedicatedAllocateInfoKHR;
typedef struct VkMemoryAllocateFlagsInfo VkMemoryAllocateFlagsInfoKHR;
typedef struct VkBufferMemoryRequirementsInfo2 VkBufferMemoryRequirementsInfo2KHR;
typedef struct VkImageMemoryRequirementsInfo2 VkImageMemoryRequirementsInfo2KHR;
typedef struct VkBindImageMemoryInfo VkBindImageMemoryInfoKHR;
typedef struct VkPhysicalDeviceMemoryProperties2 VkPhysicalDeviceMemoryProperties2KHR;
typedef struct VkMemoryRequirements2 VkMemoryRequirements2KHR;
typedef struct VkBindBufferMemoryInfo VkBindBufferMemoryInfoKHR;
typedef struct VkMemoryDedicatedRequirements VkMemoryDedicatedRequirementsKHR;

//#define VMA_ASSERT(expr)         if(expr){printf("VMA_ASSERT(" #expr ") == true\n"); } else { printf("VMA_ASSERT(" #expr ") == false\n"); /*memcpy((void*)1,(void*)2,3);*/ }
#define VMA_STATIC_VULKAN_FUNCTIONS 1
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 0
#include "../Volk/volk.h"
#define VMA_VULKAN_VERSION 1000000
#include "vk_mem_alloc.h"

#define VMA_NEW 1

typedef struct VmaAllocationCreateInfo VmaMemoryRequirements;

//karin: add memory ranged mapping function
VkResult vmaMapMemory2(
	VmaAllocator allocator,
	VmaAllocation allocation,
	VkDeviceSize offset,
	VkDeviceSize size,
	void** ppData );

//karin: add get memory allocation info function
VkDeviceSize vmaGetAllocationSize(VmaAllocation allocation);
VkDeviceSize vmaGetAllocationAlignment(VmaAllocation allocation);

