#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"


#define IDVK_UNIFORM_BUFFER_CACHE_INIT_SIZE 1
#define IDVK_UNIFORM_BUFFER_CACHE_GRANULARITY 1

#define IDVK_VERTEX_BUFFER_CACHE_INIT_SIZE 1
#define IDVK_VERTEX_BUFFER_CACHE_GRANULARITY 1

#define IDVK_INDEX_BUFFER_CACHE_INIT_SIZE 1
#define IDVK_INDEX_BUFFER_CACHE_GRANULARITY 1

#define IDVK_BUFFER_BLOCK_SIZE_MB(x) ( (x) * 1024 * 1024 )

#if IDVK_CONTAINER_SIZE_CONFIG
#define IDVK_STAGING_WRITE_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(r_vkStagingWriteBufferBlockSize.GetInteger())
#define IDVK_STAGING_READ_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(r_vkStagingReadBufferBlockSize.GetInteger())
#define IDVK_UNIFORM_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(r_vkUniformBufferBlockSize.GetInteger())
#define IDVK_VERTEX_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(r_vkVertexBufferBlockSize.GetInteger())
#define IDVK_INDEX_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(r_vkIndexBufferBlockSize.GetInteger())
#else
#define IDVK_STAGING_WRITE_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(64)
#define IDVK_STAGING_READ_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(16)
#define IDVK_UNIFORM_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(64)
#define IDVK_VERTEX_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(64)
#define IDVK_INDEX_BUFFER_BLOCK_SIZE IDVK_BUFFER_BLOCK_SIZE_MB(16)
#endif

VKBufferObject_t vk_buffer;

static int R_VK_CalcBufferBlockSize(int type, int size, int *alignmentRet) {
	int alignment;

	switch(type)
	{
		case BT_VERTEX:
		case BT_VERTEX_DST:
			alignment = (int)vk_context.physicalDevice.properties.limits.minStorageBufferOffsetAlignment;
			break;
		case BT_INDEX:
		case BT_INDEX_DST:
			alignment = (int)vk_context.physicalDevice.properties.limits.minStorageBufferOffsetAlignment;
			break;
		case BT_UNIFORM:
		case BT_UNIFORM_DST:
			alignment = (int)vk_context.physicalDevice.properties.limits.minUniformBufferOffsetAlignment;
			break;
		case BT_TRANSFER:
		case BT_TRANSFER_DST:
			alignment = (int)vk_context.physicalDevice.properties.limits.optimalBufferCopyOffsetAlignment;
			break;
		default:
			Sys_Error("Unexpected buffer type: %d\n", type);
			return -1;
	}

	int bufSize = VKMEM_ALIGN(size, alignment);
	if(alignmentRet)
		*alignmentRet = alignment;

	return bufSize;
}

static void R_VK_InitBufferBlock(VKBufferBlock_t *block, int type, int size) {
	VKPTRZERO(block);
	const char *Names[] = {
		"vertex",
		"index",
		"uniform",
		"transfer",
		"transfer(GPU)",
		"vertex(GPU)",
		"index(GPU)",
		"uniform(GPU)",
	};

	int bufSize = R_VK_CalcBufferBlockSize(type, size, &block->alignment);
	Sys_Printf("[Vulkan] Create %s buffer block %d size: %d -> %d(alignment: %d)\n", Names[type], vk_context.frameIndex, size, bufSize, block->alignment);

	VKBuffer_t *buffer = NULL;
	VKHandle_t handle = VK_AllocBuffer(&buffer);
	switch(type)
	{
		case BT_VERTEX:
			VK_CreateVertexBuffer(buffer, bufSize, true, false);
			break;
		case BT_VERTEX_DST:
			VK_CreateVertexBuffer(buffer, bufSize, false, false);
			break;
		case BT_INDEX:
			VK_CreateIndexBuffer(buffer, bufSize, true, false);
			break;
		case BT_INDEX_DST:
			VK_CreateIndexBuffer(buffer, bufSize, false, false);
			break;
		case BT_UNIFORM:
			VK_CreateUniformBuffer(buffer, bufSize, true, false);
			break;
		case BT_UNIFORM_DST:
			VK_CreateUniformBuffer(buffer, bufSize, false, false);
			break;
		case BT_TRANSFER:
			VK_CreateTransferSrcBuffer(buffer, bufSize, true, false);
			break;
		case BT_TRANSFER_DST:
			VK_CreateTransferDstBuffer(buffer, bufSize, true, false);
			break;
		default:
			Sys_Error("Unexpected buffer type: %d\n", type);
			return;
	}
	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_BUFFER, (uint64_t)buffer->buffer, "tempBuffer::buffer%d_%d", handle, type);
	block->handle = handle;
	block->buffer = buffer;
	block->remain = block->buffer->size;
	block->type = type;

	//const bool mapping = type <= BT_TRANSFER_DST;
	if (block->buffer->map)
		block->ptr = VK_MapBuffer(block->buffer, 0, block->buffer->size);
	else
		block->ptr = NULL;
}

static bool R_VK_AllocBufferBlock(VKBufferBlock_t *block, int size, VKBufferMap_t *map) {
	if(size > block->buffer->size)
	{
		Sys_Error("[Vulkan] Allocate %d bytes memory must be less than %d bytes of block in one allocation\n", size, block->buffer->size);
		return false;
	}
	int offset = VKMEM_ALIGN(block->offset, block->alignment);
	int diff = offset - block->offset;
	//size = VKMEM_ALIGN(size, block->alignment);
	if (block->remain - diff < size)
		return false;

	block->offset = offset;
	block->offset += size;
	block->remain -= size + diff;
	map->offset = offset;
	map->size = size;
	map->buffer = block->buffer;
	map->handle = block->handle;
	map->ptr = (char *)block->ptr + offset;
	return true;
}

static void R_VK_FreeBufferBlock(VKBufferBlock_t *block) {
	if(block->ptr)
	{
		VK_UnmapBuffer(block->buffer);
	}
	VKPTRZERO(block);
}

static void R_VK_ResetBufferBlock(VKBufferBlock_t *block) {
	block->offset = 0;
	block->remain = block->buffer->size;
}

static void R_VK_FlushBufferBlock(VKBufferBlock_t *block) {
	if(block->ptr && block->offset > 0)
	{
		VkDeviceSize size = VKMEM_ALIGN(block->offset, vk_context.physicalDevice.properties.limits.nonCoherentAtomSize);
		if (size > block->buffer->size)
			size = VK_WHOLE_SIZE;
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
#ifdef VMA_NEW
		if (block->type == BT_TRANSFER_DST)
			vmaInvalidateAllocation(vk_context.vmaAllocator, block->buffer->vmaAllocation, 0, size);
		else
			vmaFlushAllocation(vk_context.vmaAllocator, block->buffer->vmaAllocation, 0, size);
#else
		VmaMappedMemoryRange mappedMemoryRange;
		VKZERO(mappedMemoryRange);
		mappedMemoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
		mappedMemoryRange.offset = 0;
		mappedMemoryRange.size = size;
		mappedMemoryRange.allocation = block->buffer->vmaAllocation;
		if (block->type == BT_TRANSFER_DST)
			vmaInvalidateMappedMemoryRanges(vk_context.vmaAllocator, 1, &mappedMemoryRange);
		else
			vmaFlushMappedMemoryRanges(vk_context.vmaAllocator, 1, &mappedMemoryRange);
#endif
#else
		VkMappedMemoryRange mappedMemoryRange;
		VKZERO(mappedMemoryRange);
		mappedMemoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
		mappedMemoryRange.offset = 0;
		mappedMemoryRange.size = size;
		mappedMemoryRange.memory = block->buffer->memory;
		vkFlushMappedMemoryRanges(vk_context.device, 1, &mappedMemoryRange);
#endif
	}
}

static void R_VK_InitBufferQueue(VKBufferQueue_t *cache, int type, int size, int granularity, int blockSize) {
	VKPTRZERO(cache);
	cache->size = size;
	cache->granularity = granularity;
	cache->blockSize = blockSize;
	cache->bufferType = type;
}

static VKBufferBlock_t * R_VK_CreateNewBufferBlock(VKBufferQueue_t *cache)
{
	VKBufferBlock_t *item;

	if (!cache->list) {
		cache->list = (VKBufferBlock_t *) VKMALLOCT(sizeof(*cache->list) * cache->size, VKBufferQueue_t::ALLOC);
		memset(cache->list, 0, sizeof(*cache->list) * cache->size);
	} else if (cache->num == cache->size) {
		VKBufferBlock_t *VKBufferBlock_t_oldData = cache->list;
		cache->size += cache->granularity;
		cache->list = (VKBufferBlock_t *) VKMALLOCT(sizeof(*cache->list) * cache->size, VKBufferQueue_t::RESIZE);
		memset(cache->list, 0, sizeof(*cache->list) * cache->size);
		memcpy(cache->list, VKBufferBlock_t_oldData, sizeof(*cache->list) * cache->num);
		VKFREE(VKBufferBlock_t_oldData);
	}
	int index = cache->num;
	item = &cache->list[index];
	cache->num++;

	return item;
}

void R_VK_AllocBufferQueue(VKBufferQueue_t *cache, int size, VKBufferMap_t *map)
{
	VKBufferBlock_t *item;

	if(size <= cache->blockSize)
	{
		item = cache->list;
		for (int i = 0; i < cache->num; i++, item++) {
			if(size <= item->buffer->size && R_VK_AllocBufferBlock(item, size, map))
			{
				return;
			}
		}
	}
	else
	{
		int bufSize = R_VK_CalcBufferBlockSize(cache->bufferType, size, NULL);

		common->Warning("[Vulkan] Allocate %d bytes memory greater than %d bytes of block in one allocation, resize block queue to %d bytes.", size, cache->blockSize, bufSize);

		cache->blockSize = bufSize;
	}

	item = R_VK_CreateNewBufferBlock(cache);
	R_VK_InitBufferBlock(item, cache->bufferType, cache->blockSize);
	R_VK_AllocBufferBlock(item, size, map);
}

static void R_VK_ResetBufferQueue(VKBufferQueue_t *cache) {
	VKBufferBlock_t *item = cache->list;
	for (int i = 0; i < cache->num; i++, item++) {
		R_VK_ResetBufferBlock(item);
	}
}

static void R_VK_FreeBufferQueue(VKBufferQueue_t *cache) {
	VKBufferBlock_t *item = cache->list;
	for (int i = 0; i < cache->num; i++, item++) {
		R_VK_FreeBufferBlock(item);
	}

	VKFREE(cache->list);
	VKPTRZERO(cache);
}

static void R_VK_ShrinkBufferQueue(VKBufferQueue_t *cache, int minNum) {
	if (cache->num > minNum)
	{
		for (int i = minNum; i < cache->num; i++) {
			const int handle = cache->list[i].handle;
			R_VK_FreeBufferBlock(&cache->list[i]);
			R_VK_DestroyBuffer(handle);
		}
		Sys_Printf("[Vulkan] Shrink staging buffer %d blocks: %d -> %d\n", cache->num - minNum, cache->num, minNum);
		cache->num = minNum;
	}
}

static bool R_VK_FlushBufferQueue(VKBufferQueue_t *cache) {
	int num = 0;
	cache->usedMemory = 0;
	VKBufferBlock_t *block = cache->list;
	VKBufferBlock_t *first = NULL;
	for (int i = 0; i < cache->num; i++, block++) {
		if(block->ptr && block->offset > 0)
		{
			cache->usedMemory += block->offset;
			num++;
			if(!first)
				first = block;
		}
	}

	if(num == 0)
		return false;
	else if(num == 1)
	{
		VkDeviceSize size = VKMEM_ALIGN(first->offset, vk_context.physicalDevice.properties.limits.nonCoherentAtomSize);
		if (size > first->buffer->size)
			size = VK_WHOLE_SIZE;

#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
#ifdef VMA_NEW
		if (block->type == BT_TRANSFER_DST)
			vmaInvalidateAllocation(vk_context.vmaAllocator, first->buffer->vmaAllocation, 0, size);
		else
			vmaFlushAllocation(vk_context.vmaAllocator, first->buffer->vmaAllocation, 0, size);
#else
		VmaMappedMemoryRange mappedMemoryRange;
		VKZERO(mappedMemoryRange);
		mappedMemoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
		mappedMemoryRange.offset = 0;
		mappedMemoryRange.size = size;
		mappedMemoryRange.allocation = first->buffer->vmaAllocation;

		if (cache->bufferType == BT_TRANSFER_DST)
			vmaInvalidateMappedMemoryRanges(vk_context.vmaAllocator, 1, &mappedMemoryRange);
		else
			vmaFlushMappedMemoryRanges(vk_context.vmaAllocator, 1, &mappedMemoryRange);
#endif
#else
		VkMappedMemoryRange mappedMemoryRange;
		VKZERO(mappedMemoryRange);
		mappedMemoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
		mappedMemoryRange.offset = 0;
		mappedMemoryRange.size = size;
		mappedMemoryRange.memory = first->buffer->memory;

		if (cache->bufferType == BT_TRANSFER_DST)
			vkInvalidateMappedMemoryRanges(vk_context.device, 1, &mappedMemoryRange);
		else
			vkFlushMappedMemoryRanges(vk_context.device, 1, &mappedMemoryRange);
#endif

		return true;
	}
	else
	{
		int numi = 0;
		block = cache->list;
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
#ifdef VMA_NEW
		const int allocationsSize = sizeof(VmaAllocation) * num;
		const int rangeSize = sizeof(VkDeviceSize) * num;
		const int totalSize = allocationsSize + rangeSize + rangeSize;
		char *mappedMemoryRanges = (char *)malloc(totalSize);
		memset(mappedMemoryRanges, 0, totalSize);
		VmaAllocation *allocations = (VmaAllocation *)mappedMemoryRanges;
		VkDeviceSize *offsets = (VkDeviceSize *)(mappedMemoryRanges + allocationsSize);
		VkDeviceSize *sizes = (VkDeviceSize *)(mappedMemoryRanges + allocationsSize + rangeSize);

		for (int i = 0; i < cache->num; i++, block++) {
			if(block->ptr && block->offset > 0)
			{
				VkDeviceSize size = VKMEM_ALIGN(block->offset, vk_context.physicalDevice.properties.limits.nonCoherentAtomSize);
				if (size > block->buffer->size)
					size = VK_WHOLE_SIZE;

				offsets[numi] = 0;
				sizes[numi] = size;
				allocations[numi] = block->buffer->vmaAllocation;

				numi++;
			}
		}

		if (block->type == BT_TRANSFER_DST)
			vmaInvalidateAllocations(vk_context.vmaAllocator, num, allocations, offsets, sizes);
		else
			vmaFlushAllocations(vk_context.vmaAllocator, num, allocations, offsets, sizes);
#else
		VmaMappedMemoryRange *mappedMemoryRanges = (VmaMappedMemoryRange *)VKMALLOCT(sizeof(*mappedMemoryRanges) * num, VKBufferQueue_t::VmaMappedMemoryRange);
		VKPTRNZERO(mappedMemoryRanges, num);
		for (int i = 0; i < cache->num; i++, block++) {
			if(block->ptr && block->offset > 0)
			{
				VkDeviceSize size = VKMEM_ALIGN(block->offset, vk_context.physicalDeviceProperties.limits.nonCoherentAtomSize);
				if (size > block->buffer->size)
					size = VK_WHOLE_SIZE;

				mappedMemoryRanges[numi].sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
				mappedMemoryRanges[numi].offset = 0;
				mappedMemoryRanges[numi].size = size;
				mappedMemoryRanges[numi].allocation = block->buffer->vmaAllocation;

				numi++;
			}
		}

		if (cache->bufferType == BT_TRANSFER_DST)
			vmaInvalidateMappedMemoryRanges(vk_context.vmaAllocator, num, mappedMemoryRanges);
		else
			vmaFlushMappedMemoryRanges(vk_context.vmaAllocator, num, mappedMemoryRanges);
#endif
#else
		VkMappedMemoryRange *mappedMemoryRanges = (VkMappedMemoryRange *)VKMALLOCT(sizeof(*mappedMemoryRanges) * num, VKBufferQueue_t::VmaMappedMemoryRange);
		VKPTRNZERO(mappedMemoryRanges, num);
		for (int i = 0; i < cache->num; i++, block++) {
			if(block->ptr && block->offset > 0)
			{
				VkDeviceSize size = VKMEM_ALIGN(block->offset, vk_context.physicalDeviceProperties.limits.nonCoherentAtomSize);
				if (size > block->buffer->size)
					size = VK_WHOLE_SIZE;

				mappedMemoryRanges[numi].sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
				mappedMemoryRanges[numi].offset = 0;
				mappedMemoryRanges[numi].size = size;
				mappedMemoryRanges[numi].memory = block->buffer->memory;

				numi++;
			}
		}

		if (cache->bufferType == BT_TRANSFER_DST)
			vkInvalidateMappedMemoryRanges(vk_context.device, num, mappedMemoryRanges);
		else
			vkFlushMappedMemoryRanges(vk_context.device, num, mappedMemoryRanges);
#endif

		VKFREE(mappedMemoryRanges);

		return true;
	}
}

void R_VK_InitBuffer()
{
	if (vk_buffer.initialized)
		return;

	VKZERO(vk_buffer);

	for(int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		R_VK_InitBufferQueue(&vk_buffer.vertexBuffers[i], BT_VERTEX, IDVK_VERTEX_BUFFER_CACHE_INIT_SIZE, IDVK_VERTEX_BUFFER_CACHE_GRANULARITY, IDVK_VERTEX_BUFFER_BLOCK_SIZE);
		R_VK_InitBufferQueue(&vk_buffer.indexBuffers[i], BT_INDEX, IDVK_INDEX_BUFFER_CACHE_INIT_SIZE, IDVK_INDEX_BUFFER_CACHE_GRANULARITY, IDVK_INDEX_BUFFER_BLOCK_SIZE);
		R_VK_InitBufferQueue(&vk_buffer.uniformBuffers[i], BT_UNIFORM, IDVK_UNIFORM_BUFFER_CACHE_INIT_SIZE, IDVK_UNIFORM_BUFFER_CACHE_GRANULARITY, IDVK_UNIFORM_BUFFER_BLOCK_SIZE);
	}

	VKCommandPool_t *commandPool;
	VKHandle_t handle = VK_AllocCommandPool(&commandPool);
	VK_CreateCommandPool(commandPool, CU_TRANSFER, true, true, SEMT_NONE);
	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_COMMAND_POOL, (uint64_t)commandPool->commandPool, "stagingUploadBuffer::%d::commandPool", handle);
	vk_buffer.stagingUploadBuffer.commandPool = commandPool;
	for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_COMMAND_BUFFER, (uint64_t)commandPool->commandBuffers[i].commandBuffer, "stagingUploadBuffer::%d::commandBuffer%d", handle, i);
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_FENCE, (uint64_t)commandPool->commandBuffers[i].fence.fence, "stagingUploadBuffer::%d::fence%d", handle, i);

		R_VK_InitBufferQueue(&vk_buffer.stagingUploadBuffer.buffers[i].blocks, BT_TRANSFER, 1, 1, IDVK_STAGING_WRITE_BUFFER_BLOCK_SIZE);
	}

	handle = VK_AllocCommandPool(&commandPool);
	VK_CreateCommandPool(commandPool, CU_TRANSFER, true, true, SEMT_NONE);
	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_COMMAND_POOL, (uint64_t)commandPool->commandPool, "stagingReadBuffer::%d::commandPool", handle);
	vk_buffer.stagingReadBuffer.commandPool = commandPool;
	for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_COMMAND_BUFFER, (uint64_t)commandPool->commandBuffers[i].commandBuffer, "stagingReadBuffer::%d::commandBuffer%d", handle, i);
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_FENCE, (uint64_t)commandPool->commandBuffers[i].fence.fence, "stagingReadBuffer::%d::fence%d", handle, i);
		R_VK_InitBufferQueue(&vk_buffer.stagingReadBuffer.buffers[i].blocks, BT_TRANSFER_DST, 1, 1, IDVK_STAGING_READ_BUFFER_BLOCK_SIZE);
	}

	vk_buffer.initialized = true;
}

static void R_VK_PrintBuffer(void)
{
	idStr str;

	str.AppendFormat("Vertex buffer max used memory=%d, max used block=%d\n", vk_buffer.counter.c_maxVertexAllocation, vk_buffer.counter.c_maxVertexBlock);
	str.AppendFormat("Index buffer max used memory=%d, max used block=%d\n", vk_buffer.counter.c_maxIndexAllocation, vk_buffer.counter.c_maxIndexBlock);
	str.AppendFormat("Uniform buffer max used memory=%d, max used block=%d\n", vk_buffer.counter.c_maxUniformAllocation, vk_buffer.counter.c_maxUniformBlock);
	str.AppendFormat("Write staging buffer max used memory=%d, max used block=%d\n", vk_buffer.counter.c_maxWriteStagingAllocation, vk_buffer.counter.c_maxWriteStagingBlock);
	str.AppendFormat("Read staging buffer max used memory=%d, max used block=%d\n", vk_buffer.counter.c_maxReadStagingAllocation, vk_buffer.counter.c_maxReadStagingBlock);

	for(int m = 0; m < NUM_INFLIGHT_FRAME; m++)
	{
		str.AppendFormat("Vertex buffer %d: used memory=%d, used block=%d\n", m, vk_buffer.vertexBuffers[m].usedMemory, vk_buffer.vertexBuffers[m].num);
		str.AppendFormat("Index buffer %d: used memory=%d, used block=%d\n", m, vk_buffer.indexBuffers[m].usedMemory, vk_buffer.indexBuffers[m].num);
		str.AppendFormat("Uniform buffer %d: used memory=%d, used block=%d\n", m, vk_buffer.uniformBuffers[m].usedMemory, vk_buffer.uniformBuffers[m].num);
		str.AppendFormat("Write staging %d: used memory=%d, used block=%d\n", m, vk_buffer.stagingUploadBuffer.buffers[m].blocks.usedMemory, vk_buffer.stagingUploadBuffer.buffers[m].blocks.num);
		str.AppendFormat("Read staging buffer %d: used memory=%d, used block=%d\n", m, vk_buffer.stagingReadBuffer.buffers[m].blocks.usedMemory, vk_buffer.stagingReadBuffer.buffers[m].blocks.num);
	}

	common->Printf("%s", str.c_str());
}

static void R_VK_FreeStagingBuffer(VKStagingBuffer_t *sbuffer)
{
	for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		R_VK_FreeBufferQueue(&sbuffer->buffers[i].blocks);
	}
	VKPTRZERO(sbuffer);
}

void R_VK_ShutdownBuffer()
{
	if (!vk_buffer.initialized)
		return;

	R_VK_PrintBuffer();

	for(int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		R_VK_FreeBufferQueue(&vk_buffer.vertexBuffers[i]);
		R_VK_FreeBufferQueue(&vk_buffer.indexBuffers[i]);
		R_VK_FreeBufferQueue(&vk_buffer.uniformBuffers[i]);
	}

	R_VK_FreeStagingBuffer(&vk_buffer.stagingUploadBuffer);
	R_VK_FreeStagingBuffer(&vk_buffer.stagingReadBuffer);

	VKZERO(vk_buffer);

	vk_buffer.initialized = false;
}

static void R_VK_WaitStagingFence(VKStagingBuffer_t *sbuffer)
{
	VKStagingBufferQueue_t *queue = &sbuffer->currentStagingBuffer;
	if(queue->submitted)
	{
		VK_WaitFence(&sbuffer->currentStagingFence);
		queue->submitted = false;
	}
}

static void R_VK_BeginStagingCommandBuffer(VKStagingBuffer_t *sbuffer)
{
	VKStagingBufferQueue_t *queue = &sbuffer->currentStagingBuffer;
	if (!queue->recording)
	{
		R_VK_WaitStagingFence(sbuffer);

		VK_BeginCommandBuffer(&sbuffer->currentStagingCommand, true);

		queue->recording = true;
	}
}

static void R_VK_SubmitStagingCommandBuffer(VKStagingBuffer_t *sbuffer)
{
	VKStagingBufferQueue_t *queue = &sbuffer->currentStagingBuffer;

	bool needSubmit = false;
	if (queue->recording)
	{
		needSubmit = R_VK_FlushBufferQueue(&queue->blocks);

		VK_EndCommandBuffer(&sbuffer->currentStagingCommand);
		queue->recording = false;
	}

	if (needSubmit)
	{
		VKASSERT(sbuffer->currentStagingCommand.state == CBS_END);

		int waitSemaphoreCount = 0;
		int signalSemaphoreCount = 0;
		VkSemaphore *waitSemaphores = NULL;
		VkPipelineStageFlags *waitStages = NULL;
		VkSemaphore *signalSemaphores = NULL;

		VK_QueueSubmit(&vk_context.transferQueue, &sbuffer->currentStagingCommand,
			waitSemaphoreCount, waitSemaphores, waitStages,
			signalSemaphoreCount, signalSemaphores,
			&sbuffer->currentStagingFence);

		queue->submitted = true;

		R_VK_ResetBufferQueue(&queue->blocks);
	}
}

static bool R_VK_AllocStagingBuffer(VKStagingBuffer_t *sbuffer, int size, VKBufferMap_t *map)
{
	VKStagingBufferQueue_t *queue = &sbuffer->currentStagingBuffer;

	R_VK_BeginStagingCommandBuffer(sbuffer);

	R_VK_AllocBufferQueue(&queue->blocks, size, map);

	return true;
}

bool R_VK_AllocStagingWriteBuffer(int size, VKBufferMap_t *map)
{
	return R_VK_AllocStagingBuffer(&vk_buffer.stagingUploadBuffer, size, map);
}

bool R_VK_AllocStagingReadBuffer(int size, VKBufferMap_t *map)
{
	return R_VK_AllocStagingBuffer(&vk_buffer.stagingReadBuffer, size, map);
}

static void R_VK_BeginStagingBuffer(VKStagingBuffer_t *sbuffer)
{
#if 0
	VKStagingBufferQueue_t *queue = &sbuffer->currentStagingBuffer;

	R_VK_ResetBufferQueue(&queue->blocks);
	queue->recording = false;
#endif
}

static void R_VK_BeginStagingBuffers()
{
	R_VK_BeginStagingBuffer(&vk_buffer.stagingUploadBuffer);
	R_VK_BeginStagingBuffer(&vk_buffer.stagingReadBuffer);
}

static void R_VK_EndStagingBuffer(VKStagingBuffer_t *sbuffer)
{
	VKStagingBufferQueue_t *queue = &sbuffer->currentStagingBuffer;

	if (r_vkShrinkStagingBuffer.GetBool())
	{
		if (queue->blocks.num > r_vkShrinkStagingBuffer.GetInteger())
		{
			for (int i = r_vkShrinkStagingBuffer.GetInteger(); i < queue->blocks.num; i++) {
				Sys_Printf("[Vulkan] Block %2d memory usage: %d - %d = %d\n", i, queue->blocks.list[i].offset, queue->blocks.list[i].buffer->size, queue->blocks.list[i].remain);
			}
		}
	}
	R_VK_SubmitStagingCommandBuffer(sbuffer);
	if (r_vkShrinkStagingBuffer.GetBool())
		R_VK_ShrinkBufferQueue(&queue->blocks, r_vkShrinkStagingBuffer.GetInteger());
}

static void R_VK_EndStagingBuffers()
{
	R_VK_EndStagingBuffer(&vk_buffer.stagingUploadBuffer);
	R_VK_EndStagingBuffer(&vk_buffer.stagingReadBuffer);
}

void R_VK_EndStagingReadBuffer(bool wait)
{
	R_VK_EndStagingBuffer(&vk_buffer.stagingReadBuffer);
	if(wait)
		R_VK_WaitStagingFence(&vk_buffer.stagingReadBuffer);
}

void R_VK_BeginStagingReadBuffer()
{
	R_VK_BeginStagingBuffer(&vk_buffer.stagingReadBuffer);
}

void R_VK_VertexCacheBeginFrame()
{
#if 0
	R_VK_ResetBufferQueue(&vk_buffer.vertexBuffers[vk_context.frameIndex]);
	R_VK_ResetBufferQueue(&vk_buffer.indexBuffers[vk_context.frameIndex]);
	R_VK_ResetBufferQueue(&vk_buffer.uniformBuffers[vk_context.frameIndex]);

	R_VK_BeginStagingBuffers();
#endif
}

void R_VK_VertexCacheEndFrame()
{
	R_VK_FlushBufferQueue(&vk_buffer.vertexBuffers[vk_context.frameIndex]);
	R_VK_FlushBufferQueue(&vk_buffer.indexBuffers[vk_context.frameIndex]);
	R_VK_FlushBufferQueue(&vk_buffer.uniformBuffers[vk_context.frameIndex]);

	vk_buffer.counter.c_maxVertexAllocation = idMath::Max(vk_buffer.counter.c_maxVertexAllocation, vk_buffer.vertexBuffers[vk_context.frameIndex].usedMemory);
	vk_buffer.counter.c_maxIndexAllocation = idMath::Max(vk_buffer.counter.c_maxIndexAllocation, vk_buffer.indexBuffers[vk_context.frameIndex].usedMemory);
	vk_buffer.counter.c_maxUniformAllocation = idMath::Max(vk_buffer.counter.c_maxUniformAllocation, vk_buffer.uniformBuffers[vk_context.frameIndex].usedMemory);
	vk_buffer.counter.c_maxWriteStagingAllocation = idMath::Max(vk_buffer.counter.c_maxWriteStagingAllocation, vk_buffer.currentStagingWriteBuffer.blocks.usedMemory);
	vk_buffer.counter.c_maxReadStagingAllocation = idMath::Max(vk_buffer.counter.c_maxReadStagingAllocation, vk_buffer.currentStagingReadBuffer.blocks.usedMemory);

	R_VK_ResetBufferQueue(&vk_buffer.vertexBuffers[vk_context.frameIndex]);
	R_VK_ResetBufferQueue(&vk_buffer.indexBuffers[vk_context.frameIndex]);
	R_VK_ResetBufferQueue(&vk_buffer.uniformBuffers[vk_context.frameIndex]);

	R_VK_EndStagingBuffers();

	vk_buffer.counter.c_maxVertexBlock = idMath::Max(vk_buffer.counter.c_maxVertexBlock, vk_buffer.vertexBuffers[vk_context.frameIndex].num);
	vk_buffer.counter.c_maxIndexBlock = idMath::Max(vk_buffer.counter.c_maxIndexBlock, vk_buffer.indexBuffers[vk_context.frameIndex].num);
	vk_buffer.counter.c_maxUniformBlock = idMath::Max(vk_buffer.counter.c_maxUniformBlock, vk_buffer.uniformBuffers[vk_context.frameIndex].num);
	vk_buffer.counter.c_maxWriteStagingBlock = idMath::Max(vk_buffer.counter.c_maxWriteStagingBlock, vk_buffer.currentStagingWriteBuffer.blocks.num);
	vk_buffer.counter.c_maxReadStagingBlock = idMath::Max(vk_buffer.counter.c_maxReadStagingBlock, vk_buffer.currentStagingReadBuffer.blocks.num);
}

static void * R_VK_MapBufferQueue(VKBufferQueue_t *cache, VKBufferMap_t *map) {
	VKASSERT(map->buffer);
	void *ptr = VK_MapBuffer(map->buffer, map->offset, map->size);
	map->ptr = ptr;
	return ptr;
}

static void R_VK_UnmapBufferQueue(VKBufferQueue_t *cache, const VKBufferMap_t *map) {
	if(map->ptr)
	{
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
		vmaUnmapMemory(vk_context.vmaAllocator, map->buffer->vmaAllocation);
#else
		vkUnmapMemory(vk_context.device, map->buffer->memory);
#endif
	}
}

void R_VK_ListBuffer(const idCmdArgs &args)
{
	R_VK_PrintBuffer();
}
