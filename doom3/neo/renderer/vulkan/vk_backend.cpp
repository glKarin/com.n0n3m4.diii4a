#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"

#define VKPIPELINE_CACHE_FILE "vulkan_pipeline.cache.bin"

#define GLOBAL_UBO_PTR(location) ((char *)&globalUBO + (location))
#define GLOBAL_UBO_PTR_T(T, location) ((T *)GLOBAL_UBO_PTR(location))
#define GLOBAL_UBO_PTR_FLOAT(location) GLOBAL_UBO_PTR_T(float, location)
#define GLOBAL_UBO_PTR_INT(location) GLOBAL_UBO_PTR_T(int, location)

#define GLOBAL_UBO_STATE_PTR(location) (((char *)&globalUBOState) + (location))
#define GLOBAL_UBO_STATE_VALUE(location) (*((int *)GLOBAL_UBO_STATE_PTR(location)))
#define GLOBAL_UBO_STATE_MOD(location) GLOBAL_UBO_STATE_VALUE(location)++

#define SHADER_UBO_PTR(ptr, location) ((char *)(ptr) + (location))
#define SHADER_UBO_PTR_T(T, ptr, location) ((T *)SHADER_UBO_PTR(ptr, location))
#define SHADER_UBO_PTR_FLOAT(ptr, location) SHADER_UBO_PTR_T(float, ptr, location)
#define SHADER_UBO_PTR_INT(ptr, location) SHADER_UBO_PTR_T(int, ptr, location)

#if IDVK_CONTAINER_SIZE_CONFIG

#define IDVK_SAMPLER_INIT_SIZE ( r_vkBackendSamplerSize.GetInteger() )
#define IDVK_SAMPLER_GRANULARITY ( r_vkBackendSamplerGranularity.GetInteger() )

#define IDVK_FREE_BUFFER_INIT_SIZE ( r_vkBackendFreeBufferSize.GetInteger() )
#define IDVK_FREE_BUFFER_GRANULARITY ( r_vkBackendFreeBufferGranularity.GetInteger() )

#define IDVK_PURGE_IMAGE_INIT_SIZE ( r_vkBackendPurgeImageSize.GetInteger() )
#define IDVK_PURGE_IMAGE_GRANULARITY ( r_vkBackendPurgeImageGranularity.GetInteger() )

#define IDVK_PILELINE_LAYOUT_INIT_SIZE ( r_vkBackendPipelineLayoutSize.GetInteger() )
#define IDVK_PILELINE_LAYOUT_GRANULARITY ( r_vkBackendPipelineLayoutGranularity.GetInteger() )

#else

#define IDVK_SAMPLER_INIT_SIZE 128
#define IDVK_SAMPLER_GRANULARITY 128

#define IDVK_FREE_BUFFER_INIT_SIZE 1024
#define IDVK_FREE_BUFFER_GRANULARITY 1024

#define IDVK_PURGE_IMAGE_INIT_SIZE 512
#define IDVK_PURGE_IMAGE_GRANULARITY 512

#define IDVK_PILELINE_LAYOUT_INIT_SIZE 64
#define IDVK_PILELINE_LAYOUT_GRANULARITY 64

#endif

VKBackEnd_t vk_backend;

#define globalUBOState (vk_backend.uboState)

#define VKSTATE1_CLEAR(x) vk_backend.state.st1 &= ~(globalState_t)(x);
#define VKSTATE2_CLEAR(x) vk_backend.state.st2 &= ~(globalState_t)(x);

/**
 * 读取本地渲染通道缓存
 */
static void R_VK_LoadPipelineCache(void)
{
	if (!r_vkUsePipelineCache.GetBool())
		return;

	uint8_t *data = NULL;
	int length = fileSystem->ReadFile(VKPIPELINE_CACHE_FILE, (void **)&data, NULL);

	if(length < 0)
		length = 0;

	VK_CreatePipelineCache(data, length);

	if(length > 0)
	{
		common->Printf("[Vulkan]: Using pipeline cache: %d\n", length);
	}

	if (data)
		fileSystem->FreeFile(data);
}

/**
 * 保存渲染通道缓存到本地
 */
static void R_VK_SavePipelineCache(void)
{
	if (!r_vkUsePipelineCache.GetBool())
		return;

	uint8_t *data = NULL;
	int length = VK_GetPipelineCacheData((void **)&data);
	if(length > 0)
	{
		common->Printf("[Vulkan]: Dump pipeline cache: %d\n", length);
		fileSystem->WriteFile(VKPIPELINE_CACHE_FILE, data, length);
	}
	VKFREE(data);
}

/**
 * 设置当前全局Uniform变量, 并记录该变量已变更
 * @param location 相对偏移字节数
 * @param value 值
 */
void R_VK_Uniform1f(int location, float value)
{
	VKASSERT(location >= 0);
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 4 );
	*GLOBAL_UBO_PTR_FLOAT(location) = value;
	GLOBAL_UBO_STATE_MOD(location);
}

void R_VK_Uniform4f(int location, float x, float y, float z, float w)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 16 );
	VKASSERT(location >= 0);
	float *ptr = GLOBAL_UBO_PTR_FLOAT(location);
	ptr[0] = x;
	ptr[1] = y;
	ptr[2] = z;
	ptr[3] = w;
	GLOBAL_UBO_STATE_MOD(location);
}

void R_VK_Uniform4fv(int location, const vec4 arr)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 16 );
	VKASSERT(location >= 0);
	VEC4CPY(GLOBAL_UBO_PTR_FLOAT(location), arr);
	GLOBAL_UBO_STATE_MOD(location);
}

void R_VK_UniformMatrix4fv(int location, const mat4 mat)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 64 );
	VKASSERT(location >= 0);
	MAT4CPY(GLOBAL_UBO_PTR(location), mat);
	GLOBAL_UBO_STATE_MOD(location);
}

void R_VK_UniformMatrix4fv(int location, const float mat[4][4])
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 64 );
	VKASSERT(location >= 0);
	MAT4CPY(GLOBAL_UBO_PTR(location), mat);
	GLOBAL_UBO_STATE_MOD(location);
}

void R_VK_Uniform1i(int location, int value)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 4 );
	VKASSERT(location >= 0);
	*GLOBAL_UBO_PTR_INT(location) = value;
	GLOBAL_UBO_STATE_MOD(location);
}

void R_VK_Uniform2fv(int location, const vec2 arr)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 16 );
	VKASSERT(location >= 0);
	VEC2CPY(GLOBAL_UBO_PTR_FLOAT(location), arr);
	GLOBAL_UBO_STATE_MOD(location);
}

void R_VK_Uniform3fv(int location, const vec3 arr)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 16 );
	VKASSERT(location >= 0);
	VEC3CPY(GLOBAL_UBO_PTR_FLOAT(location), arr);
	GLOBAL_UBO_STATE_MOD(location);
}

void R_VK_UniformMatrix4fv(int location, const mat4 mat, int n)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 64*n );
	VKASSERT(location >= 0);
	memcpy(GLOBAL_UBO_PTR(location), mat, sizeof(float) * 16 * n);
	GLOBAL_UBO_STATE_MOD(location);
}

#define SHADER_UBOX_LOC_PTR(stage, location) (((char *)(&vk_backend.currentProgram->uboLocation_##stage)) + (location))
#define SHADER_UBOX_LOC(stage, location) (*(int *)SHADER_UBOX_LOC_PTR(stage, location))
#define SHADER_UBOX_LOC_PTR_FLOAT(stage, location) SHADER_UBO_PTR_FLOAT(vk_backend.currentProgram->ubo_##stage, location)
#define SHADER_UBOX_LOC_PTR_INT(stage, location) SHADER_UBO_PTR_INT(vk_backend.currentProgram->ubo_##stage, location)

#define SHADER_UBO0_LOC_PTR(location) SHADER_UBOX_LOC_PTR(vertex, location)
#define SHADER_UBO0_LOC(location) SHADER_UBOX_LOC(vertex, location)
#define SHADER_UBO0_LOC_PTR_FLOAT(location) SHADER_UBOX_LOC_PTR_FLOAT(vertex, location)
#define SHADER_UBO0_LOC_PTR_INT(location) SHADER_UBOX_LOC_PTR_INT(vertex, location)

#define SHADER_UBO1_LOC_PTR(location) SHADER_UBOX_LOC_PTR(fragment, location)
#define SHADER_UBO1_LOC(location) SHADER_UBOX_LOC(fragment, location)
#define SHADER_UBO1_LOC_PTR_FLOAT(location) SHADER_UBOX_LOC_PTR_FLOAT(fragment, location)
#define SHADER_UBO1_LOC_PTR_INT(location) SHADER_UBOX_LOC_PTR_INT(fragment, location)

#define SHADER_UBO_STATE_PTR(location) (((char *)&vk_backend.currentProgram->uboState) + (location))
#define SHADER_UBO_STATE_VALUE(location) (*((int *)SHADER_UBO_STATE_PTR(location)))
#define SHADER_UBO_STATE_MOD(location) SHADER_UBO_STATE_VALUE(location)++
/**
 * 设置当前全局Uniform变量, 并记录该变量已变更
 * @param location 相对偏移字节数
 * @param value 值
 */
void R_VK_ProgramUniform1f(int location, float value)
{
	VKASSERT(location >= 0);
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 4 );
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			*SHADER_UBO0_LOC_PTR_FLOAT(loc) = value;
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			*SHADER_UBO1_LOC_PTR_FLOAT(loc) = value;
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

void R_VK_ProgramUniform4f(int location, float x, float y, float z, float w)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 16 );
	VKASSERT(location >= 0);
	float *ptr;
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			ptr = SHADER_UBO0_LOC_PTR_FLOAT(loc);
			ptr[0] = x;
			ptr[1] = y;
			ptr[2] = z;
			ptr[3] = w;
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			ptr = SHADER_UBO1_LOC_PTR_FLOAT(loc);
			ptr[0] = x;
			ptr[1] = y;
			ptr[2] = z;
			ptr[3] = w;
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

void R_VK_ProgramUniform4fv(int location, const vec4 arr)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 16 );
	VKASSERT(location >= 0);
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			VEC4CPY(SHADER_UBO0_LOC_PTR_FLOAT(loc), arr);
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			VEC4CPY(SHADER_UBO1_LOC_PTR_FLOAT(loc), arr);
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

void R_VK_ProgramUniformMatrix4fv(int location, const mat4 mat)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 64 );
	VKASSERT(location >= 0);
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			MAT4CPY(SHADER_UBO0_LOC_PTR_FLOAT(loc), mat);
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			MAT4CPY(SHADER_UBO1_LOC_PTR_FLOAT(loc), mat);
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

void R_VK_ProgramUniformMatrix4fv(int location, const float mat[4][4])
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 64 );
	VKASSERT(location >= 0);
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			MAT4CPY(SHADER_UBO0_LOC_PTR_FLOAT(loc), mat);
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			MAT4CPY(SHADER_UBO1_LOC_PTR_FLOAT(loc), mat);
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

void R_VK_ProgramUniform1i(int location, int value)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 4 );
	VKASSERT(location >= 0);
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			*SHADER_UBO0_LOC_PTR_INT(loc) = value;
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			*SHADER_UBO1_LOC_PTR_INT(loc) = value;
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

void R_VK_ProgramUniform2fv(int location, const vec2 arr)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 16 );
	VKASSERT(location >= 0);
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			VEC2CPY(SHADER_UBO0_LOC_PTR_FLOAT(loc), arr);
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			VEC2CPY(SHADER_UBO1_LOC_PTR_FLOAT(loc), arr);
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

void R_VK_ProgramUniform3fv(int location, const vec3 arr)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 16 );
	VKASSERT(location >= 0);
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			VEC3CPY(SHADER_UBO0_LOC_PTR_FLOAT(loc), arr);
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			VEC3CPY(SHADER_UBO1_LOC_PTR_FLOAT(loc), arr);
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

void R_VK_ProgramUniformMatrix4fv(int location, const mat4 mat, int n)
{
	VKASSERT(sizeof(VKGlobalUniformObject_t) >= location + 64*n );
	VKASSERT(location >= 0);
	int loc;
	if(vk_backend.currentProgram)
	{
		loc = SHADER_UBO0_LOC(location);
		if(loc >= 0)
		{
			memcpy(SHADER_UBO0_LOC_PTR_FLOAT(loc), mat, sizeof(float) * 16 * n);
			SHADER_UBO_STATE_MOD(location);
		}

		loc = SHADER_UBO1_LOC(location);
		if(loc >= 0)
		{
			memcpy(SHADER_UBO1_LOC_PTR_FLOAT(loc), mat, sizeof(float) * 16 * n);
			SHADER_UBO_STATE_MOD(location);
		}
	}
}

#define SHADER_UBO_STATE_PTR(location) (((char *)&vk_backend.currentProgram->uboState) + (location))
#define SHADER_UBO_STATE_VALUE(location) (*((int *)SHADER_UBO_STATE_PTR(location)))

#if 0
#define SHADER_UBO_STATE_HAS_UPDATE(location) \
	{ \
		if(vk_backend.frameCount != vk_backend.currentProgram->frameCount && vk_backend.frameCount != vk_backend.currentProgram->frameCount) \
			Sys_Printf("%s update:frame(%d != %d) || counter(%d != %d)\n", __func__, vk_backend.frameCount, vk_backend.currentProgram->frameCount, GLOBAL_UBO_STATE_VALUE(location), SHADER_UBO_STATE_VALUE(location)); \
		else if(vk_backend.frameCount != vk_backend.currentProgram->frameCount) \
			Sys_Printf("%s update: frame(%d != %d)\n", __func__, vk_backend.frameCount, vk_backend.currentProgram->frameCount); \
		else if(vk_backend.frameCount != vk_backend.currentProgram->frameCount) \
			Sys_Printf("%s update: counter(%d != %d)\n", __func__, GLOBAL_UBO_STATE_VALUE(location), SHADER_UBO_STATE_VALUE(location)); \
	}
#define SHADER_UBO_STATE_NOT_UPDATE else { Sys_Printf("%s not update\n", __func__); }
#else
#define SHADER_UBO_STATE_HAS_UPDATE(location)
#define SHADER_UBO_STATE_NOT_UPDATE
#endif

#define SHADER_UBO_STATE_IS_DIRTY(location) (GLOBAL_UBO_STATE_VALUE(location) != SHADER_UBO_STATE_VALUE(location) || vk_backend.frameCount != vk_backend.currentProgram->frameCount)
#define SHADER_UBO_STATE_CLEAR_DIRTY(location) { SHADER_UBO_STATE_HAS_UPDATE(location) SHADER_UBO_STATE_VALUE(location) = GLOBAL_UBO_STATE_VALUE(location); }
#define SHADER_UBO_STATE_MARK_UPDATE(location) { SHADER_UBO_STATE_HAS_UPDATE(location) vk_backend.currentProgram->uboUpdate = true; }


/**
 * 拷贝当前全局Uniform变量到当前使用的渲染管线的Uniform变量中, 如果该变量未变更则跳过
 * @param dst 全局Uniform变量偏移字节数
 * @param src 当前使用的渲染管线的Uniform变量偏移字节数
 * @param to 当前使用的渲染管线的Uniform变量起始地址
 * @param size 大小
 */
void R_VK_TransformUniform(int dst, int src, void *to, int size)
{
	if (SHADER_UBO_STATE_IS_DIRTY(src))
	{
		memcpy(SHADER_UBO_PTR(to, dst), GLOBAL_UBO_PTR(src), size);
		SHADER_UBO_STATE_MARK_UPDATE(src);
	}
	SHADER_UBO_STATE_NOT_UPDATE
}

void R_VK_TransformUniform1i(int dst, int src, void *to)
{
	if (SHADER_UBO_STATE_IS_DIRTY(src))
	{
		*SHADER_UBO_PTR_INT(to, dst) = *GLOBAL_UBO_PTR_INT(src);
		SHADER_UBO_STATE_MARK_UPDATE(src);
	}
	SHADER_UBO_STATE_NOT_UPDATE
}

void R_VK_TransformUniform1f(int dst, int src, void *to)
{
	if (SHADER_UBO_STATE_IS_DIRTY(src))
	{
		*SHADER_UBO_PTR_FLOAT(to, dst) = *GLOBAL_UBO_PTR_FLOAT(src);
		SHADER_UBO_STATE_MARK_UPDATE(src);
	}
	SHADER_UBO_STATE_NOT_UPDATE
}

void R_VK_TransformUniform4f(int dst, int src, void *to)
{
	if (SHADER_UBO_STATE_IS_DIRTY(src))
	{
		VEC4CPY(SHADER_UBO_PTR(to, dst), GLOBAL_UBO_PTR(src));
		SHADER_UBO_STATE_MARK_UPDATE(src);
	}
	SHADER_UBO_STATE_NOT_UPDATE
}

void R_VK_TransformUniform2f(int dst, int src, void *to)
{
	if (SHADER_UBO_STATE_IS_DIRTY(src))
	{
		VEC2CPY(SHADER_UBO_PTR(to, dst), GLOBAL_UBO_PTR(src));
		SHADER_UBO_STATE_MARK_UPDATE(src);
	}
	SHADER_UBO_STATE_NOT_UPDATE
}

void R_VK_TransformUniformMatrix4f(int dst, int src, void *to)
{
	if (SHADER_UBO_STATE_IS_DIRTY(src))
	{
		MAT4CPY(SHADER_UBO_PTR(to, dst), GLOBAL_UBO_PTR(src));
		SHADER_UBO_STATE_MARK_UPDATE(src);
	}
	SHADER_UBO_STATE_NOT_UPDATE
}

/**
 * Check uniform state is dirty
 * @param src offset
 */
void R_VK_CheckUniform(int src)
{
	if (SHADER_UBO_STATE_IS_DIRTY(src))
	{
		SHADER_UBO_STATE_MARK_UPDATE(src);
	}
	SHADER_UBO_STATE_NOT_UPDATE
}

/**
 * Clear uniform dirty state
 * @param src offset
 */
void R_VK_ClearUniform(int src)
{
	if (SHADER_UBO_STATE_IS_DIRTY(src))
	{
		SHADER_UBO_STATE_CLEAR_DIRTY(src);
	}
	SHADER_UBO_STATE_NOT_UPDATE
}

/**
 * 创建渲染管线
 * @param program 渲染管线配置
 */
void R_VK_CreatePipeline(VKShaderProgram_t *program)
{
	VkResult result;

	VKASSERT(VKDYNAMIC_RENDERING_ENABLED || VK_NULL_HANDLE != program->currentState.renderPass);

	const VkRenderPass pipelineRenderPass = VKDYNAMIC_RENDERING_ENABLED ? VK_NULL_HANDLE : program->currentState.renderPass;
	const int colorAttachmentCount = vk_backend.currentRenderPass->colorAttachments;
	const VkSampleCountFlagBits sampleCount = vk_backend.currentRenderPass->sampleCount;

	VkCompareOp depthCompareOp = R_VK_GetDepthCompareOp(program->currentState.st1);
	VkPrimitiveTopology primitiveTopology = R_VK_GetPrimitiveTopology(program->currentState.st1);
	VkBool32 depthTestEnable = VKBACKEND_STATE1_BOOL(ST_DEPTH_TEST_BIT);
	VkBool32 stencilTestEnable = VKBACKEND_STATE1_BOOL(ST_STENCIL_TEST_BIT);
	VkBool32 blendEnable = VKBACKEND_STATE1_BOOL(ST_BLEND_BIT);
	VkBool32 depthBiasEnable = VKBACKEND_STATE1_BOOL(ST_POLYGON_OFFSET_BIT);
	VkBlendFactor srcBlendFactor = R_VK_GetSrcBlendFactor(program->currentState.st1);
	VkBlendFactor dstBlendFactor = R_VK_GetDstBlendFactor(program->currentState.st1);
	VkBool32 depthWriteEnable = R_VK_GetDepthWriteEnable(program->currentState.st1);
	VkColorComponentFlags colorWriteMask = R_VK_GetColorWriteMask(program->currentState.st1);
	VkPolygonMode polygonMode = R_VK_GetPolygonMode(program->currentState.st1);
	VkCullModeFlags cullMode = R_VK_GetCullMode(program->currentState.st1, false);
	VkFrontFace frontFace = R_VK_GetFrontFace(program->currentState.st1);

	VkStencilOp frontFailOp = R_VK_GetStencilFrontFailOp(program->currentState.st2);
	VkStencilOp frontPassOp = R_VK_GetStencilFrontPassOp(program->currentState.st2);
	VkStencilOp frontDepthFailOp = R_VK_GetStencilFrontDepthFailOp(program->currentState.st2);
	VkCompareOp frontCompareOp = R_VK_GetStencilFrontCompareOp(program->currentState.st2);
	VkStencilOp backFailOp = R_VK_GetStencilBackFailOp(program->currentState.st2);
	VkStencilOp backPassOp = R_VK_GetStencilBackPassOp(program->currentState.st2);
	VkStencilOp backDepthFailOp = R_VK_GetStencilBackDepthFailOp(program->currentState.st2);
	VkCompareOp backCompareOp = R_VK_GetStencilBackCompareOp(program->currentState.st2);

	VkPipelineShaderStageCreateInfo vertexShaderCreateInfo;
	VKZERO(vertexShaderCreateInfo);
    R_VK_CreateVertexShader(&vertexShaderCreateInfo, program->pipelineLayout->vertexShader);

	VkPipelineShaderStageCreateInfo fragmentShaderCreateInfo;
	VKZERO(fragmentShaderCreateInfo);
    R_VK_CreateFragmentShader(&fragmentShaderCreateInfo, program->pipelineLayout->fragmentShader);

    VkPipelineShaderStageCreateInfo createInfos[] = {
            vertexShaderCreateInfo,
            fragmentShaderCreateInfo,
    };

    // 配置顶点数组参数输入: 顶点着色器
	VkVertexInputBindingDescription vertexInputBindingDescription;
	VKZERO(vertexInputBindingDescription);
    vertexInputBindingDescription.binding = 0;
	if(program->vertexInputAttribute & VIA_VERTEX4_BIT)
		vertexInputBindingDescription.stride = sizeof(shadowCache_t);
	else // VIA_VERTEX2_BIT
		vertexInputBindingDescription.stride = sizeof(idDrawVert);
    vertexInputBindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    // 配置顶点数组参数输入绑定位置
    VkVertexInputAttributeDescription vertexInputAttributeDescriptions[VIA_TOTAL];
    int vertexInputAttributeCount = R_VK_MakeVertexInputAttributes(program->vertexInputAttribute, vertexInputBindingDescription.binding, vertexInputAttributeDescriptions);

	// 管线顶点输入参数
	VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo;
	VKZERO(vertexInputStateCreateInfo);
    vertexInputStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputStateCreateInfo.pVertexAttributeDescriptions = vertexInputAttributeDescriptions;
    vertexInputStateCreateInfo.vertexAttributeDescriptionCount = vertexInputAttributeCount;
    vertexInputStateCreateInfo.pVertexBindingDescriptions = &vertexInputBindingDescription;
    vertexInputStateCreateInfo.vertexBindingDescriptionCount = 1;

    // 管线图元拓扑参数
	VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo;
	VKZERO(inputAssemblyStateCreateInfo);
    inputAssemblyStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssemblyStateCreateInfo.topology = primitiveTopology;
    inputAssemblyStateCreateInfo.primitiveRestartEnable = VK_FALSE;

	// 管线视口和裁剪参数
    VkRect2D scissor;
	//VKZERO(scissor);
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent.width = vk_context.swapchain.width;
    scissor.extent.height = vk_context.swapchain.height;
    VkViewport viewportState;
	//VKZERO(viewportState);
    viewportState.x = 0.0f;
    viewportState.y = 0.0f;
    viewportState.width = (float)vk_context.swapchain.width;
    viewportState.height = (float)vk_context.swapchain.height;
    viewportState.minDepth = 0.0f;
    viewportState.maxDepth = 1.0f;
	VkPipelineViewportStateCreateInfo viewportStateCreateInfo;
	VKZERO(viewportStateCreateInfo);
    viewportStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportStateCreateInfo.scissorCount = 1;
    viewportStateCreateInfo.pScissors = &scissor;
    viewportStateCreateInfo.viewportCount = 1;
    viewportStateCreateInfo.pViewports = &viewportState;

    // 光栅化参数
	VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo;
	VKZERO(rasterizationStateCreateInfo);
    rasterizationStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizationStateCreateInfo.depthBiasEnable = depthBiasEnable;
    rasterizationStateCreateInfo.rasterizerDiscardEnable = VK_FALSE;
    rasterizationStateCreateInfo.polygonMode = polygonMode;
    rasterizationStateCreateInfo.lineWidth = 1.0f;
    rasterizationStateCreateInfo.cullMode = cullMode;
    rasterizationStateCreateInfo.frontFace = frontFace;
    rasterizationStateCreateInfo.depthBiasConstantFactor = 0.0f;
    rasterizationStateCreateInfo.depthBiasClamp = 0.0f;
    rasterizationStateCreateInfo.depthBiasSlopeFactor = 0.0f;

	// 管线多重采样参数
	VkPipelineMultisampleStateCreateInfo multisampleStateCreateInfo;
	VKZERO(multisampleStateCreateInfo);
    multisampleStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampleStateCreateInfo.sampleShadingEnable = VK_FALSE;
    multisampleStateCreateInfo.rasterizationSamples = sampleCount;
    multisampleStateCreateInfo.minSampleShading = 1.0f;
    multisampleStateCreateInfo.pSampleMask = NULL;
    multisampleStateCreateInfo.alphaToCoverageEnable = VK_FALSE;
    multisampleStateCreateInfo.alphaToOneEnable = VK_FALSE;

	// 管线深度模版测试参数
	VkPipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo;
	VKZERO(depthStencilStateCreateInfo);
    depthStencilStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencilStateCreateInfo.depthBoundsTestEnable = VK_FALSE;
    depthStencilStateCreateInfo.depthCompareOp = depthCompareOp;
    depthStencilStateCreateInfo.depthTestEnable = depthTestEnable;
    depthStencilStateCreateInfo.depthWriteEnable = depthWriteEnable;
    depthStencilStateCreateInfo.minDepthBounds = 0.0f;
    depthStencilStateCreateInfo.maxDepthBounds = 1.0f;
	depthStencilStateCreateInfo.stencilTestEnable = stencilTestEnable;
	depthStencilStateCreateInfo.front.failOp = frontFailOp;
	depthStencilStateCreateInfo.front.passOp = frontPassOp;
	depthStencilStateCreateInfo.front.depthFailOp = frontDepthFailOp;
	depthStencilStateCreateInfo.front.compareOp = frontCompareOp;
	depthStencilStateCreateInfo.back.failOp = backFailOp;
	depthStencilStateCreateInfo.back.passOp = backPassOp;
	depthStencilStateCreateInfo.back.depthFailOp = backDepthFailOp;
	depthStencilStateCreateInfo.back.compareOp = backCompareOp;

	// 关联颜色混合参数
	VkPipelineColorBlendAttachmentState colorBlendAttachmentState;
	VKZERO(colorBlendAttachmentState);
    colorBlendAttachmentState.colorWriteMask = colorWriteMask;
    colorBlendAttachmentState.blendEnable = blendEnable;
    colorBlendAttachmentState.srcColorBlendFactor = srcBlendFactor;
    colorBlendAttachmentState.srcAlphaBlendFactor = srcBlendFactor;
    colorBlendAttachmentState.colorBlendOp = VK_BLEND_OP_ADD;
    colorBlendAttachmentState.dstColorBlendFactor = dstBlendFactor;
    colorBlendAttachmentState.dstAlphaBlendFactor = dstBlendFactor;
	colorBlendAttachmentState.alphaBlendOp = VK_BLEND_OP_ADD;

	VkPipelineColorBlendStateCreateInfo colorBlendStateCreateInfo;
	VKZERO(colorBlendStateCreateInfo);
    colorBlendStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlendStateCreateInfo.pAttachments = &colorBlendAttachmentState;
    colorBlendStateCreateInfo.attachmentCount = colorAttachmentCount;
    colorBlendStateCreateInfo.logicOpEnable = VK_FALSE;
    colorBlendStateCreateInfo.logicOp = VK_LOGIC_OP_COPY;
    colorBlendStateCreateInfo.blendConstants[0] = 0.0f;
    colorBlendStateCreateInfo.blendConstants[1] = 0.0f;
    colorBlendStateCreateInfo.blendConstants[2] = 0.0f;
    colorBlendStateCreateInfo.blendConstants[3] = 0.0f;

	// 管线动态参数
    const VkDynamicState dynamicStates[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
    	VK_DYNAMIC_STATE_LINE_WIDTH,
    	VK_DYNAMIC_STATE_DEPTH_BIAS,
    	VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
    	VK_DYNAMIC_STATE_STENCIL_WRITE_MASK,
    	VK_DYNAMIC_STATE_STENCIL_REFERENCE,
    };
	VkPipelineDynamicStateCreateInfo dynamicStateCreateInfo;
	VKZERO(dynamicStateCreateInfo);
    dynamicStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicStateCreateInfo.dynamicStateCount = COUNT_OF(dynamicStates);
    dynamicStateCreateInfo.pDynamicStates = dynamicStates;

	// 动态渲染
	VkPipelineRenderingCreateInfo dynamicRenderingCreateInfo;

	// 创建渲染管线
	VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo;
	VKZERO(graphicsPipelineCreateInfo);
    graphicsPipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    graphicsPipelineCreateInfo.stageCount = COUNT_OF(createInfos);
    graphicsPipelineCreateInfo.pStages = createInfos;
    graphicsPipelineCreateInfo.pVertexInputState = &vertexInputStateCreateInfo;
    graphicsPipelineCreateInfo.pInputAssemblyState = &inputAssemblyStateCreateInfo;
    graphicsPipelineCreateInfo.pViewportState = &viewportStateCreateInfo;
    graphicsPipelineCreateInfo.pRasterizationState = &rasterizationStateCreateInfo;
    graphicsPipelineCreateInfo.pMultisampleState = &multisampleStateCreateInfo;
    graphicsPipelineCreateInfo.pDepthStencilState = &depthStencilStateCreateInfo;
    graphicsPipelineCreateInfo.pColorBlendState = &colorBlendStateCreateInfo;
    graphicsPipelineCreateInfo.pDynamicState = &dynamicStateCreateInfo;
    graphicsPipelineCreateInfo.renderPass = pipelineRenderPass;
    graphicsPipelineCreateInfo.layout = program->pipelineLayout->pipelineLayout;
    graphicsPipelineCreateInfo.subpass = 0;
    graphicsPipelineCreateInfo.basePipelineHandle = VK_NULL_HANDLE;
	graphicsPipelineCreateInfo.basePipelineIndex = -1;

	if (VKDYNAMIC_RENDERING_ENABLED) {
		VKZERO(dynamicRenderingCreateInfo);
		dynamicRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		dynamicRenderingCreateInfo.viewMask = 0;
		dynamicRenderingCreateInfo.colorAttachmentCount = colorAttachmentCount;
		dynamicRenderingCreateInfo.pColorAttachmentFormats = &vk_context.swapchain.format;
		dynamicRenderingCreateInfo.depthAttachmentFormat = vk_context.swapchain.depthStencilFormat;
		dynamicRenderingCreateInfo.stencilAttachmentFormat = vk_context.swapchain.depthStencilFormat;

		graphicsPipelineCreateInfo.pNext = &dynamicRenderingCreateInfo;
	}

    VKPipeline_t *pipeline;
	VKHandle_t handle = VK_AllocPipeline(&pipeline);
    result = vkCreateGraphicsPipelines(vk_context.device, vk_context.pipelineCache, 1, &graphicsPipelineCreateInfo, NULL, &pipeline->pipeline);
	HANDLE_VK_ERROR_EXIT(result, "vkCreateGraphicsPipelines");

	program->pipeline = pipeline;
	program->pipeline->pipelineLayout = *program->pipelineLayout;
	program->currentState = vk_backend.state;

	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_PIPELINE, (uint64_t)pipeline->pipeline, "pipeline::%d::%s", handle, program->name);

	const char *stStr = R_VK_StateStr(program->currentState);
	Sys_Printf("[Vulkan] Create new pipeline: %s, state=0x%llx|%llx = %s\n", program->name, (unsigned long long)program->currentState.st1, (unsigned long long)program->currentState.st2, stStr);
}

/**
 * 获取渲染管线(会自动根据渲染管线的固定状态变化时创建对应的渲染管线)
 */
static void R_VK_FindProgram(VKShaderProgram_t *program)
{
	VKMAP_FINDINDEX(VKPipeline_t *, VKPipelineStateSet_t, program->pipelinePool, vk_backend.state, GLOBAL_ST_EQUALS);
	program->currentState = vk_backend.state;
	if (_vkc_index >= 0 && _vkc_index < program->pipelinePool.num)
	{
		program->pipeline = program->pipelinePool.list[_vkc_index];
	}
	else
	{
		R_VK_CreatePipeline(program);
		VKMAP_ALLOC(VKPipeline_t *, VKPipelineStateSet_t, program->pipelinePool);
		*_vkc_value = program->pipeline;
		*_vkc_key = vk_backend.state;
	}
}

/**
 * 执行设置渲染管线可变的状态的命令
 */
static void R_VK_ExecuteVariableCmd()
{
	VK_Viewport(vk_backend.dynamicState.viewport[0], vk_backend.dynamicState.viewport[1], vk_backend.dynamicState.viewport[2], vk_backend.dynamicState.viewport[3], vk_backend.dynamicState.depthRanges[0], vk_backend.dynamicState.depthRanges[1]);
	if(VKSTATE1_BIT(vk_backend.state, ST_SCISSOR_TEST_BIT))
		VK_Scissor(vk_backend.dynamicState.scissor[0], vk_backend.dynamicState.scissor[1], vk_backend.dynamicState.scissor[2], vk_backend.dynamicState.scissor[3]);
	else
		VK_Scissor(0, 0, vk_backend.dynamicState.renderWidth, vk_backend.dynamicState.renderHeight);
	VK_LineWidth(vk_backend.dynamicState.lineWidth);
	VK_PolygonOffset(vk_backend.dynamicState.polygonFactor, vk_backend.dynamicState.polygonUnits);
	VK_StencilFuncSeparate(VK_STENCIL_FACE_FRONT_BIT, vk_backend.dynamicState.stencilReference[0], vk_backend.dynamicState.stencilMask[0]);
	VK_StencilFuncSeparate(VK_STENCIL_FACE_BACK_BIT, vk_backend.dynamicState.stencilReference[1], vk_backend.dynamicState.stencilMask[1]);
	VK_StencilMaskSeparate(VK_STENCIL_FACE_FRONT_BIT, vk_backend.dynamicState.stencilWriteMask[0]);
	VK_StencilMaskSeparate(VK_STENCIL_FACE_BACK_BIT, vk_backend.dynamicState.stencilWriteMask[1]);
}

/**
 * 绑定当前渲染管线
 */
static void R_VK_BindPipeline()
{
	vkCmdBindPipeline(vk_context.currentFrameCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk_backend.currentProgram->pipeline->pipeline);
	//R_VK_ExecuteVariableCmd();
}

/**
 * 获取并绑定当前渲染管线(会自动根据渲染管线的固定状态变化时创建对应的渲染管线)
 */
static void R_VK_SyncPipelineState()
{
	ASSERT_PROGRAM;

	VKASSERT((VKDYNAMIC_RENDERING_ENABLED) || VK_NULL_HANDLE != vk_backend.state.renderPass);

	if (GLOBAL_ST_EQUALS(vk_backend.currentProgram->currentState, vk_backend.state) && vk_backend.currentPipeline && vk_backend.currentProgram->pipeline == vk_backend.currentPipeline) {
		return;
	}

	R_VK_FindProgram(vk_backend.currentProgram);

	if(vk_backend.currentProgram->pipeline != vk_backend.currentPipeline)
	{
		vk_backend.currentPipeline = vk_backend.currentProgram->pipeline;
		R_VK_BindPipeline();
	}

	//VKZERO(vk_backend.currentProgram->uboState);
}

/**
 * 设置当前渲染管线(现在不会立即绑定, 也不会立即创建渲染管线)
 */
void R_VK_UseProgram(VKShaderProgram_t *program)
{
	if (program)
	{
		if (vk_backend.currentProgram != program)
		{
			vk_backend.currentProgram = program;
			vk_backend.currentPipeline = NULL;
		}
	}
	else
	{
		vk_backend.currentProgram = NULL;
	}
}

/**
 * 绑定当前渲染管线
 */
void R_VK_BindProgram()
{
	if (vk_backend.currentProgram)
	{
		R_VK_BindPipeline();
	}
}

/**
 * 创建渲染管线布局
 */
void R_VK_CreatePipelineLayout(VKShaderProgram_t *program)
{
    VkResult result;

    VkShaderModule vertexModule = program->vertexShader;
    VkShaderModule fragmentModule = program->fragmentShader;
    VKPipelineLayout_t *pipelineLayout;
	VKHandle_t handle = VK_AllocPipelineLayout(&pipelineLayout);

	VkPipelineShaderStageCreateInfo vertexShaderCreateInfo;
	VKZERO(vertexShaderCreateInfo);
    R_VK_CreateVertexShader(&vertexShaderCreateInfo, vertexModule);

	VkPipelineShaderStageCreateInfo fragmentShaderCreateInfo;
	VKZERO(fragmentShaderCreateInfo);
    R_VK_CreateFragmentShader(&fragmentShaderCreateInfo, fragmentModule);

	// set 0
    VkDescriptorSetLayoutBinding descriptorSetLayoutBindings[VKBINDING_UBO_NUM];
	VKARRZERO(descriptorSetLayoutBindings);
	int numDescriptorSetLayoutBindings = 0;

	// set 1
	VkDescriptorSetLayoutBinding samplerDescriptorSetLayoutBindings[VKBINDING_NUM];
	VKARRZERO(samplerDescriptorSetLayoutBindings);
	int numSamplerDescriptorSetLayoutBindings = 0;

	if (program->ubo_vertex)
	{
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].binding = LB_VERTEX_UNIFORM; // 0
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].descriptorCount = 1;
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC; // dynamic offset
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].pImmutableSamplers = NULL;
		numDescriptorSetLayoutBindings++;
	}

	if (program->ubo_fragment)
	{
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].binding = LB_FRAGMENT_UNIFORM;
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].descriptorCount = 1;
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC; // dynamic offset
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		descriptorSetLayoutBindings[numDescriptorSetLayoutBindings].pImmutableSamplers = NULL;
		numDescriptorSetLayoutBindings++;
	}

	if (program->numTextureUnits > 0)
	{
		for (int i = 0; i < program->numTextureUnits; i++)
		{
			samplerDescriptorSetLayoutBindings[numSamplerDescriptorSetLayoutBindings].binding = VKBINDING_TRXTURES_SLOT(i);
			samplerDescriptorSetLayoutBindings[numSamplerDescriptorSetLayoutBindings].descriptorCount = 1;
			samplerDescriptorSetLayoutBindings[numSamplerDescriptorSetLayoutBindings].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			samplerDescriptorSetLayoutBindings[numSamplerDescriptorSetLayoutBindings].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
			samplerDescriptorSetLayoutBindings[numSamplerDescriptorSetLayoutBindings].pImmutableSamplers = NULL;
			numSamplerDescriptorSetLayoutBindings++;
		}
	}

	VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
	VkDescriptorSetLayout samplerDescriptorSetLayout = VK_NULL_HANDLE;
	VkDescriptorSetLayout descriptorSetLayouts[LS_TOTAL];
	int numDescriptorSetLayouts = 0;
	VKARRZERO(descriptorSetLayouts);
	
	VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo;
	if (numDescriptorSetLayoutBindings > 0)
	{
		VKZERO(descriptorSetLayoutCreateInfo);
		descriptorSetLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		descriptorSetLayoutCreateInfo.bindingCount = numDescriptorSetLayoutBindings;
		descriptorSetLayoutCreateInfo.pBindings = descriptorSetLayoutBindings;

		result = vkCreateDescriptorSetLayout(vk_context.device, &descriptorSetLayoutCreateInfo, NULL, &descriptorSetLayout);
		HANDLE_VK_ERROR_EXIT(result, "vkCreateDescriptorSetLayout");
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, (uint64_t)descriptorSetLayout, "descriptorSetLayout::%d::%s", handle, program->name);
		descriptorSetLayouts[numDescriptorSetLayouts++] = descriptorSetLayout;
	}
	if (numSamplerDescriptorSetLayoutBindings > 0)
	{
		VKZERO(descriptorSetLayoutCreateInfo);
		descriptorSetLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		descriptorSetLayoutCreateInfo.bindingCount = numSamplerDescriptorSetLayoutBindings;
		descriptorSetLayoutCreateInfo.pBindings = samplerDescriptorSetLayoutBindings;

		result = vkCreateDescriptorSetLayout(vk_context.device, &descriptorSetLayoutCreateInfo, NULL, &samplerDescriptorSetLayout);
		HANDLE_VK_ERROR_EXIT(result, "vkCreateDescriptorSetLayout");
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, (uint64_t)samplerDescriptorSetLayout, "descriptorSetLayout_sampler::%d::%s", handle, program->name);
		descriptorSetLayouts[numDescriptorSetLayouts++] = samplerDescriptorSetLayout;
	}

	VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo;
	VKZERO(pipelineLayoutCreateInfo);
    pipelineLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutCreateInfo.pPushConstantRanges = NULL;
    pipelineLayoutCreateInfo.pushConstantRangeCount = 0;
    pipelineLayoutCreateInfo.setLayoutCount = numDescriptorSetLayouts;
    pipelineLayoutCreateInfo.pSetLayouts = descriptorSetLayouts;
    result = vkCreatePipelineLayout(vk_context.device, &pipelineLayoutCreateInfo, NULL, &pipelineLayout->pipelineLayout);
    HANDLE_VK_ERROR_EXIT(result, "vkCreatePipelineLayout");

	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_PIPELINE_LAYOUT, (uint64_t)pipelineLayout->pipelineLayout, "pipelineLayout::%d::%s", handle, program->name);

    pipelineLayout->vertexShader = vertexModule;
    pipelineLayout->fragmentShader = fragmentModule;
    pipelineLayout->descriptorSetLayout[LS_UNIFORM] = descriptorSetLayout;
    pipelineLayout->descriptorSetLayout[LS_SAMPLER] = samplerDescriptorSetLayout;

    program->pipelineLayout = pipelineLayout;
}

/**
 * 初始化渲染后端
 */
static void R_VK_InitBackend()
{
	VKZERO(vk_backend);

	vk_backend.state = ST_DEFAULT_BITS;

	VKZERO(vk_backend.samplerPool);
	VKMAP_INIT(VkSampler, int, vk_backend.samplerPool, IDVK_SAMPLER_INIT_SIZE, IDVK_SAMPLER_GRANULARITY);
	VKLIST_INIT(VKShaderProgram_t *, vk_backend.programs, IDVK_PILELINE_LAYOUT_INIT_SIZE, IDVK_PILELINE_LAYOUT_GRANULARITY);

	for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		VKLIST_INIT(VKHandle_t, vk_backend.purgeBuffers[i], IDVK_FREE_BUFFER_INIT_SIZE, IDVK_FREE_BUFFER_GRANULARITY);

		VKLIST_INIT(VKHandle_t, vk_backend.purgeImages[i], IDVK_PURGE_IMAGE_INIT_SIZE, IDVK_PURGE_IMAGE_GRANULARITY);
	}

	vk_backend.dynamicState.renderWidth = vk_context.swapchain.width;
	vk_backend.dynamicState.renderHeight = vk_context.swapchain.height;
	vk_backend.dynamicState.viewport[0] = 0;
	vk_backend.dynamicState.viewport[1] = 0;
	vk_backend.dynamicState.viewport[2] = vk_context.swapchain.width;
	vk_backend.dynamicState.viewport[3] = vk_context.swapchain.height;
	vk_backend.dynamicState.depthRanges[0] = 0.0f;
	vk_backend.dynamicState.depthRanges[1] = 1.0f;
	vk_backend.dynamicState.scissor[0] = 0;
	vk_backend.dynamicState.scissor[1] = 0;
	vk_backend.dynamicState.scissor[2] = vk_context.swapchain.width;
	vk_backend.dynamicState.scissor[3] = vk_context.swapchain.height;
	vk_backend.dynamicState.lineWidth = 1.0f;
	vk_backend.dynamicState.clearColor[0] = 0.0f;
	vk_backend.dynamicState.clearColor[1] = 0.0f;
	vk_backend.dynamicState.clearColor[2] = 0.0f;
	vk_backend.dynamicState.clearColor[3] = 0.0f;
	vk_backend.dynamicState.clearDepth = 1.0f;
	vk_backend.dynamicState.clearStencil = 0;
	vk_backend.dynamicState.polygonFactor = 0.0f;
	vk_backend.dynamicState.polygonUnits = 0.0f;
    vk_backend.dynamicState.cullFace = ST_CULL_NONE;
    vk_backend.dynamicState.stencilReference[0] = vk_backend.dynamicState.stencilReference[1] = 0;
    vk_backend.dynamicState.stencilMask[0] = vk_backend.dynamicState.stencilMask[1] = 0xFFFFFFFFu;
    vk_backend.dynamicState.stencilWriteMask[0] = vk_backend.dynamicState.stencilWriteMask[1] = 0xFFFFFFFFu;

	R_VK_GetRenderPass(RST_MAIN_CLEAR);
	R_VK_GetRenderPass(RST_MAIN_LOAD);
}

/**
 * 将vk_context创建的Vulkan对象命名
 */
static void R_VK_DebugObjects()
{
	if (r_vkSetDebugInfo.GetBool() && VK_IsInstanceExtensionSupported(VK_EXT_DEBUG_UTILS_EXTENSION_NAME))
	{
		VK_DebugObjects();
	}
}

/**
 * 初始化渲染器
 */
void R_VK_Init()
{
	if (vk_backend.initialized)
		return;

	R_VK_InitBackend();
	R_VK_DebugObjects();
	R_VK_InitGlobalUBO();
	R_VK_InitBuffer();
	R_VK_LoadPipelineCache();
	R_VK_InitQuery();
	R_VK_AddCommands();

	if (r_vkEnableValidationLayer.GetBool() && r_vkDebugMessageUtils.GetBool())
		R_VK_SetupDebugUtilsMessenger(r_vkDebugMessageUtils.GetInteger());

	vk_backend.initialized = true;
}

/**
 * 终止渲染后端
 */
void R_VK_ShutdownBackend()
{
	if (!vk_backend.initialized)
		return;

	for(int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		VKARRAY_FREE(uint64_t, vk_backend.query.queryResult[i]);
		VKLIST_FREE(VKHandle_t, vk_backend.purgeBuffers[i]);
		VKLIST_FREE(VKHandle_t, vk_backend.purgeImages[i]);
	}

	VKMAP_FREE(VkSampler, int, vk_backend.samplerPool);

	VKLIST_FOREACH(VKShaderProgram_t *, vk_backend.programs, i)
	{
		R_VK_FreeShaderProgram(vk_backend.programs.list[i]);
	}
	VKLIST_FREE(VKShaderProgram_t *, vk_backend.programs);

	R_VK_SavePipelineCache();

	VKZERO(vk_backend);

	vk_backend.initialized = false;
}

/**
 * 终止渲染器
 */
void R_VK_Shutdown()
{
	R_VK_ShutdownBuffer();
	R_VK_ShutdownBackend();

	VK_Destroy();

#ifdef _VULKAN_MEM_H
	VK_ListMemory(true);
#endif
}

/**
 * 使用staging缓冲区上传缓冲区的GPU内存
 */
void R_VK_UploadBufferData(VKBuffer_t *dstBuffer, int size, const void *data, int dstOffset)
{
	VKASSERT_THREAD;
	if(!data)
		return;

	VKBufferMap_t map;
	VKZERO(map);

	R_VK_AllocStagingWriteBuffer(size, &map);
	//printf("BBB %d %d %d %d %d %d\n", vk_backend.frameCount, vk_context.frameIndex, tyui++,size, tyu+=size, vk_buffer.stagingUploadBuffer.currentStagingBuffer.blocks.num);
	//VK_WriteBuffer(map.buffer, data, map.offset, size, map.ptr);
	memcpy(map.ptr, data, size);

	VK_CopyBufferToBuffer(dstBuffer, map.buffer, dstOffset, map.offset, size, vk_buffer.currentStagingWriteCommandBuffer);
}

/**
 * 使用staging缓冲区上传图像的GPU内存
 */
void R_VK_UploadImageData(VKImage_t *image, int totalSize, const byte *totalData, int offsets[], int sizes[])
{
	if(!totalData)
		return;

	VKBufferMap_t map;
	VKZERO(map);

	//printf("III %d %d %d %d %d %d\n", vk_backend.frameCount, vk_context.frameIndex, tyui++, totalSize, tyu+=totalSize, vk_buffer.stagingUploadBuffer.currentStagingBuffer.blocks.num);
	R_VK_AllocStagingWriteBuffer(totalSize, &map);
    //VK_WriteBuffer(map.buffer, totalData, map.offset, totalSize, map.ptr);
	memcpy(map.ptr, totalData, totalSize);

	VK_WriteImageBuffer(image, map.buffer, map.offset, offsets, sizes, vk_buffer.currentStagingWriteCommandBuffer);
}

/**
 * 使用staging缓冲区上传图像的GPU内存(指定层数)
 */
void R_VK_UploadImageSubData(VKImage_t *image, int totalSize, const byte *totalData, int level, int offsets[], int sizes[])
{
	if(!totalData)
		return;

	VKBufferMap_t map;
	VKZERO(map);

	R_VK_AllocStagingWriteBuffer(totalSize, &map);
	//printf("JJJ %d %d %d %d %d %d\n", vk_backend.frameCount, vk_context.frameIndex,totalSize, tyui++, tyu+=totalSize, vk_buffer.stagingUploadBuffer.currentStagingBuffer.blocks.num);
    //VK_WriteBuffer(map.buffer, totalData, map.offset, totalSize, map.ptr);
	memcpy(map.ptr, totalData, totalSize);

	VK_CopyBufferToImage(image, map.buffer, map.offset, 1, sizes, offsets, vk_buffer.currentStagingWriteCommandBuffer);
}

/**
 * 绑定图像到当前图像单元
 */
void R_VK_Bind(VKImage_t *image)
{
	VKASSERT(vk_backend.currenttmu >= 0 && vk_backend.currenttmu < VKBINDING_MAX_TRXTURE_UNITS);
	if(image)
	{
		if(image->cubeMap)
			vk_backend.tmu[TUT_CUBEMAP][vk_backend.currenttmu] = image;
		else if(image->layers > 1)
			vk_backend.tmu[TUT_2D_ARRAY][vk_backend.currenttmu] = image;
		else
			vk_backend.tmu[TUT_2D][vk_backend.currenttmu] = image;
	}
	else
	{
		vk_backend.tmu[TUT_2D][vk_backend.currenttmu] = NULL;
		vk_backend.tmu[TUT_CUBEMAP][vk_backend.currenttmu] = NULL;
		vk_backend.tmu[TUT_2D_ARRAY][vk_backend.currenttmu] = NULL;
	}
}

/**
 * 绑定图像到当前对应的类型的图像单元
 */
void R_VK_BindType(int tut, VKImage_t *image)
{
	VKASSERT(tut >= TUT_2D && tut < TUT_TOTAL);
	VKASSERT(vk_backend.currenttmu >= 0 && vk_backend.currenttmu < VKBINDING_MAX_TRXTURE_UNITS);

	vk_backend.tmu[tut][vk_backend.currenttmu] = image;
}

/**
 * 选择当前图像单元
 */
void R_VK_SelectTexture(int unit)
{
	VKASSERT(unit >= 0 && unit < VKBINDING_MAX_TRXTURE_UNITS);
	vk_backend.currenttmu = unit;
}

/**
 * 绑定图像到图像单元
 */
void R_VK_BindTexture(int unit, VKImage_t *image)
{
	VKASSERT(unit >= 0 && unit < VKBINDING_MAX_TRXTURE_UNITS);
	vk_backend.currenttmu = unit;
	R_VK_Bind(image);
}

/**
 * 绑定图像到指定对应的类型的图像单元
 */
void R_VK_BindTextureType(int unit, int tut, VKImage_t *image)
{
	VKASSERT(unit >= 0 && unit < VKBINDING_MAX_TRXTURE_UNITS);
	VKASSERT(tut >= TUT_2D && tut < TUT_TOTAL);
	vk_backend.currenttmu = unit;
	R_VK_BindType(tut, image);
}

ID_INLINE static bool R_VK_CopyVertexUniform()
{
#if VKUSING_PRECOMPILED_SHADER_INFO
	if(vk_backend.currentProgram->copyUniform_vertex)
	{
		vk_backend.currentProgram->copyUniform_vertex();
		return true;
	}
#else
	if (vk_backend.currentProgram->shaderUBO_vertex)
	{
		R_VK_TransformVertexUniformDynamic(vk_backend.currentProgram);
		return true;
	}
#endif
	return false;
}

ID_INLINE static bool R_VK_CopyFragmentUniform()
{
#if VKUSING_PRECOMPILED_SHADER_INFO
	if(vk_backend.currentProgram->copyUniform_fragment)
	{
		vk_backend.currentProgram->copyUniform_fragment();
		return true;
	}
#else
	if (vk_backend.currentProgram->shaderUBO_fragment)
	{
		R_VK_TransformFragmentUniformDynamic(vk_backend.currentProgram);
		return true;
	}
#endif
	return false;
}

ID_INLINE static void R_VK_ClearVertexUniform()
{
#if VKUSING_PRECOMPILED_SHADER_INFO
	vk_backend.currentProgram->clearUniformState_vertex();
#else
	R_VK_ClearVertexUniformDynamic(vk_backend.currentProgram);
#endif
}

ID_INLINE static void R_VK_ClearFragmentUniform()
{
#if VKUSING_PRECOMPILED_SHADER_INFO
	vk_backend.currentProgram->clearUniformState_fragment();
#else
	R_VK_ClearFragmentUniformDynamic(vk_backend.currentProgram);
#endif
}

ID_INLINE static bool R_VK_CheckVertexUniform()
{
#if VKUSING_PRECOMPILED_SHADER_INFO
	if(vk_backend.currentProgram->checkUniformState_vertex)
	{
		vk_backend.currentProgram->checkUniformState_vertex();
		return true;
	}
#else
	if (vk_backend.currentProgram->shaderUBO_vertex)
	{
		R_VK_CheckVertexUniformDynamic(vk_backend.currentProgram);
		return true;
	}
#endif
	return false;
}

ID_INLINE static bool R_VK_CheckFragmentUniform()
{
#if VKUSING_PRECOMPILED_SHADER_INFO
	if(vk_backend.currentProgram->checkUniformState_fragment)
	{
		vk_backend.currentProgram->checkUniformState_fragment();
		return true;
	}
#else
	if (vk_backend.currentProgram->shaderUBO_fragment)
	{
		R_VK_CheckFragmentUniformDynamic(vk_backend.currentProgram);
		return true;
	}
#endif
	return false;
}

/**
 * 从全局uniform拷贝到当前将要渲染的渲染管线的uniform
 */
static int R_VK_CopyAllUniforms()
{
	ASSERT_PROGRAM;

	int uboUpdateMask = 0;

	vk_backend.currentProgram->uboUpdate = false;
	if (R_VK_CopyVertexUniform())
	{
		if (vk_backend.currentProgram->uboUpdate)
		{
			uboUpdateMask |= UTM_VERTEX;
			vk_backend.currentProgram->uboUpdate = false;
		}
	}

	if (R_VK_CopyFragmentUniform())
	{
		if (vk_backend.currentProgram->uboUpdate)
		{
			uboUpdateMask |= UTM_FRAGMENT;
			vk_backend.currentProgram->uboUpdate = false;
		}
	}

	if(vk_backend.currentProgram->numTextureUnits > 0)
	{
		//memcpy(vk_backend.currentProgram->textures, vk_backend.tmu, vk_backend.currentProgram->numTextureUnits * sizeof(VKImage_t *));
		for (int i = 0; i < vk_backend.currentProgram->numTextureUnits; i++)
		{
			const int textureType = vk_backend.currentProgram->textureTypes[i];
			if(textureType != TUT_NONE)
			{
				if (vk_backend.tmu[textureType][i]) // has binding
				{
					if (vk_backend.currentProgram->textures[i] != vk_backend.tmu[textureType][i]
							|| (vk_backend.currentProgram->textures[i] && vk_backend.currentProgram->textures[i]->image != vk_backend.tmu[textureType][i]->image)
					   )
					{
						vk_backend.currentProgram->textures[i] = vk_backend.tmu[textureType][i];
						uboUpdateMask |= (UTM_IMAGE << i);
					}
				}
				else // not binding
				{
					if (vk_backend.currentProgram->textures[i])
					{
						vk_backend.currentProgram->textures[i] = NULL;
						uboUpdateMask |= (UTM_IMAGE << i);
					}
				}
			}
		}
	}

	if(uboUpdateMask & UTM_VERTEX)
	{
		R_VK_ClearVertexUniform();
	}
	if(uboUpdateMask & UTM_FRAGMENT)
	{
		R_VK_ClearFragmentUniform();
	}

	vk_backend.currentProgram->frameCount = vk_backend.frameCount;

	return uboUpdateMask;
}

static int R_VK_CheckAllUniforms()
{
	ASSERT_PROGRAM;

	int uboUpdateMask = 0;

	vk_backend.currentProgram->uboUpdate = false;
	if(R_VK_CheckVertexUniform())
	{
		if (vk_backend.currentProgram->uboUpdate)
		{
			uboUpdateMask |= UTM_VERTEX;
			vk_backend.currentProgram->uboUpdate = false;
		}
	}

	if(R_VK_CheckFragmentUniform())
	{
		if (vk_backend.currentProgram->uboUpdate)
		{
			uboUpdateMask |= UTM_FRAGMENT;
			vk_backend.currentProgram->uboUpdate = false;
		}
	}

	if(vk_backend.currentProgram->numTextureUnits > 0)
	{
		//memcpy(vk_backend.currentProgram->textures, vk_backend.tmu, vk_backend.currentProgram->numTextureUnits * sizeof(VKImage_t *));
		for (int i = 0; i < vk_backend.currentProgram->numTextureUnits; i++)
		{
			const int textureType = vk_backend.currentProgram->textureTypes[i];
			if(textureType != TUT_NONE)
			{
				if (vk_backend.tmu[textureType][i]) // has binding
				{
					if (vk_backend.currentProgram->textures[i] != vk_backend.tmu[textureType][i]
							|| (vk_backend.currentProgram->textures[i] && vk_backend.currentProgram->textures[i]->image != vk_backend.tmu[textureType][i]->image)
					   )
					{
						vk_backend.currentProgram->textures[i] = vk_backend.tmu[textureType][i];
						uboUpdateMask |= (UTM_IMAGE << i);
					}
				}
				else // not binding
				{
					if (vk_backend.currentProgram->textures[i])
					{
						vk_backend.currentProgram->textures[i] = NULL;
						uboUpdateMask |= (UTM_IMAGE << i);
					}
				}
			}
		}
	}

	if(uboUpdateMask & UTM_VERTEX)
	{
		R_VK_ClearVertexUniform();
	}
	if(uboUpdateMask & UTM_FRAGMENT)
	{
		R_VK_ClearFragmentUniform();
	}

	vk_backend.currentProgram->frameCount = vk_backend.frameCount;

	return uboUpdateMask;
}

/**
 * 实际销毁当前帧待销毁的图像
 */
static void R_VK_DestroyPurgeImages()
{
	VKLIST_FOREACH(VKHandle_t, vk_backend.purgeImages[vk_context.frameIndex], i)
	{
		VK_FreeImage(vk_backend.purgeImages[vk_context.frameIndex].list[i]);
	}
	vk_backend.purgeImages[vk_context.frameIndex].num = 0;
}

static void R_VK_ProgramsUnbind(VKImage_t *image)
{
	VKLIST_FOREACH(VKShaderProgram_t *, vk_backend.programs, i)
	{
		for (int m = 0; m < vk_backend.programs.list[i]->numTextureUnits; m++)
		{
			if (vk_backend.programs.list[i]->textures[m] == image)
			{
				vk_backend.programs.list[i]->textures[m] = NULL;
			}
		}
	}
}

/**
 * 如果图像被当前绑定, 则解绑
 * @param image 图像
 */
void R_VK_Unbind(VKImage_t *image)
{
	for(int m = TUT_2D; m < TUT_TOTAL; m++)
	{
		for(int i = 0; i < VKBINDING_MAX_TRXTURE_UNITS; i++)
		{
			if(image == vk_backend.tmu[m][i])
				vk_backend.tmu[m][i] = NULL;
		}
	}

	R_VK_ProgramsUnbind(image);
}

/**
 * 将当前帧待销毁的图像追加到图像销毁队列
 */
void R_VK_DestroyImage(VKHandle_t handle)
{
	VKASSERT_THREAD;
	if (!vk_backend.initialized)
		return;

	if (handle == VKHANDLE_INVALID)
		return;

	VKImage_t *image = vk_context.images.list[handle];
	if(!image)
		return;
	R_VK_Unbind(image);

	// 如果不在主渲染上下文中, 则追加到下一帧的延迟销毁队列. 否则会在R_VK_BeginFrame开始时直接删除被上一帧引用的对象
	const uint32_t frame = vk_context.inRenderFrame ? vk_context.frameIndex : ((vk_context.frameIndex + 1) % NUM_INFLIGHT_FRAME);

	VKLIST_FOREACH(VKHandle_t, vk_backend.purgeImages[frame], i)
	{
		if(vk_backend.purgeImages[frame].list[i] == handle)
			return;
	}
	VKLIST_ALLOC(VKHandle_t, vk_backend.purgeImages[frame]);
	*_vkc_value = handle;
}

/**
 * 使用当前的渲染管线布局的描述符布局分配新的Uniform描述符集
 */
static VkDescriptorSet R_VK_CreateUniformDescriptorSetForUpdate()
{
	VkDescriptorSet *descriptorSet;
	VkDescriptorPool descriptorPool;
	VKHandle_t handle = VK_AllocDescriptorSet(&descriptorSet, &descriptorPool, vk_backend.currentProgram->numUBO, 0);

	VK_CreateDescriptorSet(&descriptorSet, &descriptorPool, &vk_backend.currentProgram->pipelineLayout->descriptorSetLayout[LS_UNIFORM], 1, vk_backend.currentProgram->numUBO, 0);
	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_DESCRIPTOR_SET, (uint64_t)*descriptorSet, "descriptorSet_uniform::%d::%s_%d_%d", handle, vk_backend.currentProgram->name, vk_backend.currentProgram->numUBO, vk_backend.currentProgram->numTextureUnits);

	return *descriptorSet;
}

/**
 * 使用当前的渲染管线布局的描述符布局分配新的采样器描述符集
 */
static VkDescriptorSet R_VK_CreateSamplerDescriptorSetForUpdate()
{
	VkDescriptorSet *descriptorSet;
	VkDescriptorPool descriptorPool;
	VKHandle_t handle = VK_AllocDescriptorSet(&descriptorSet, &descriptorPool, 0, vk_backend.currentProgram->numTextureUnits);

	VK_CreateDescriptorSet(&descriptorSet, &descriptorPool, &vk_backend.currentProgram->pipelineLayout->descriptorSetLayout[LS_SAMPLER], 1, 0, vk_backend.currentProgram->numTextureUnits);
	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_DESCRIPTOR_SET, (uint64_t)*descriptorSet, "descriptorSet_sampler::%d::%s_%d_%d", handle, vk_backend.currentProgram->name, vk_backend.currentProgram->numUBO, vk_backend.currentProgram->numTextureUnits);

	return *descriptorSet;
}

/**
 * 写入当前渲染管线的UBO到当前帧的UBO
 */
static void R_VK_WriteUniformBufferObject(const void *data, int size, VKBufferMap_t *map)
{
	VKBufferQueue_t *cache = &vk_buffer.currentUniformBuffer;
	R_VK_AllocBufferQueue(cache, size, map);
	//void *ptr = R_VK_MapBufferQueue(cache, map);
	memcpy(map->ptr, data, size);
	//R_VK_UnmapBufferQueue(cache);
}

/**
 * 分配临时顶点缓冲区Host内存
 */
void R_VK_AllocVertexBuffer(const void *data, int size, VKBufferMap_t *map)
{
	VKASSERT_THREAD;
	VKBufferQueue_t *cache = &vk_buffer.currentVertexBuffer;
	R_VK_AllocBufferQueue(cache, size, map);
	//void *ptr = R_VK_MapBufferQueue(cache, map);
	memcpy(map->ptr, data, size);
	//R_VK_UnmapBufferQueue(cache);
}

/**
 * 分配临时索引缓冲区Host内存
 */
void R_VK_AllocIndexBuffer(const void *data, int size, VKBufferMap_t *map)
{
	VKASSERT_THREAD;
	VKBufferQueue_t *cache = &vk_buffer.currentIndexBuffer;
	R_VK_AllocBufferQueue(cache, size, map);
	//void *ptr = R_VK_MapBufferQueue(cache, map);
	memcpy(map->ptr, data, size);
	//R_VK_UnmapBufferQueue(cache);
}

/**
 * 实际销毁当前帧待销毁的缓冲区
 */
static void R_VK_DestroyPurgeBuffers()
{
	VKLIST_FOREACH(VKHandle_t, vk_backend.purgeBuffers[vk_context.frameIndex], i)
	{
		VK_FreeBuffer(vk_backend.purgeBuffers[vk_context.frameIndex].list[i]);
	}
	vk_backend.purgeBuffers[vk_context.frameIndex].num = 0;
}

/**
 * 将当前帧待销毁的缓冲区追加到缓冲区销毁队列
 */
void R_VK_DestroyBuffer(VKHandle_t handle)
{
	VKASSERT_THREAD;
	if (!vk_backend.initialized)
		return;

	if (handle == VKHANDLE_INVALID)
		return;

	// 如果不在主渲染上下文中, 则追加到下一帧的延迟销毁队列. 否则会在R_VK_BeginFrame开始时直接删除被上一帧引用的对象
	const uint32_t frame = vk_context.inRenderFrame ? vk_context.frameIndex : ((vk_context.frameIndex + 1) % NUM_INFLIGHT_FRAME);

	VKLIST_FOREACH(VKHandle_t, vk_backend.purgeBuffers[frame], i)
	{
		if(vk_backend.purgeBuffers[frame].list[i] == handle)
			return;
	}
	VKLIST_ALLOC(VKHandle_t, vk_backend.purgeBuffers[frame]);
	*_vkc_value = handle;
}

void R_VK_BeginRenderPass()
{
	if(VKDYNAMIC_RENDERING_ENABLED)
		VK_BeginRendering();
	else
		VK_BeginRenderPass();
}

void R_VK_EndRenderPass()
{
	if(VKDYNAMIC_RENDERING_ENABLED)
		VK_EndRendering();
	else
		VK_EndRenderPass();
}

static void R_VK_ResetGlobalState()
{
	VKARRZERO(vk_backend.tmu);
	vk_backend.frameCount++;
	vk_backend.currentDescriptorSet[LS_UNIFORM] = VK_NULL_HANDLE;
	vk_backend.currentDescriptorSet[LS_SAMPLER] = VK_NULL_HANDLE;
	for(int i = 0; i < vk_backend.programs.num; i++)
	{
		R_VK_ResetShaderProgram(vk_backend.programs.list[i]);
	}
	R_VK_SetRenderPass(VK_GetCurrentRenderPass(), 0, 0);
}

/**
 * 开始渲染新帧
 */
void R_VK_BeginFrame(bool acquireImage)
{
	if(vk_backend.inBackendFrame)
		return;

	vk_backend.inBackendFrame = true;
	if(acquireImage)
	{
		if(vk_context.swapchainImageAcquired)
			acquireImage = false;
	}
	else
	{
		if(!vk_context.swapchainImageAcquired)
			acquireImage = true;
	}

    // 上下文开始下一帧
    VK_BeginFrame(acquireImage);
	// 重置该帧要用到的临时缓冲区
	R_VK_VertexCacheBeginFrame();
	// 销毁上一次该帧的要释放的缓冲区
	R_VK_DestroyPurgeBuffers();
	// 销毁上一次该帧的要释放的图像
	R_VK_DestroyPurgeImages();
	// 获取上一次该帧的查询的结果
	R_VK_GetQueryResult();
	// 重置上一次该帧的进行的查询(必须在渲染通道未开始前执行)
	R_VK_ResetQuery();

	// 上传缓冲区
	R_VK_HandleLoadBufferList();
	// 上传图像缓冲区
	R_VK_HandleLoadImageList();

	// 启用动态渲染
	VK_EnableDynamicRendering(r_vkUseDynamicRendering.GetBool());
    // 发送开始主渲染通道的命令
	R_VK_BeginRenderPass();
	// 后端记录帧数+1
	R_VK_ResetGlobalState();
	// 重置渲染管线绑定
	//R_VK_UseProgram(NULL);

	// 执行管线可变的状态
	R_VK_ExecuteVariableCmd();
}

/**
 * 结束渲染当前帧
 */
void R_VK_EndFrame(bool present)
{
	if(!vk_backend.inBackendFrame)
		return;

    // 发送结束主渲染通道命令
    R_VK_EndRenderPass();
	R_VK_SetRenderPass(NULL, 0, 0);

	// 上传图像缓冲区
	R_VK_HandleLoadImageList();

	// 提交该帧要用到的临时缓冲区
	R_VK_VertexCacheEndFrame();

	// 上下文结束本帧
	VK_EndFrame(present);

#ifdef _VULKAN_MEM_H
	//VK_ListMemory(false);
#endif
	vk_backend.inBackendFrame = false;
}

/**
 * 更新当前渲染管线的uniform数据, 绑定描述符集, 准备发送绘制命令
 * Uniform描述符集: 缓冲区变更时Update一次, 之后使用动态偏移
 * Sampler描述符集: 图像绑定变更时Update一次
 */
void R_VK_UpdateUniformBufferObject()
{
	R_VK_SyncPipelineState();

	int uboUpdateMask = r_vkUseGlobalUniform.GetBool() ? R_VK_CopyAllUniforms() : R_VK_CheckAllUniforms();

	VkWriteDescriptorSet writeDescriptorSets[VKBINDING_UBO_NUM];
	VKARRZERO(writeDescriptorSets);
	int numWriteDescriptorSets = 0;
	VkDescriptorBufferInfo descriptorBufferInfo0;
	VkDescriptorBufferInfo descriptorBufferInfo1;

	uint32_t dynamicOffsets[VKBINDING_UBO_NUM];
	VKARRZERO(dynamicOffsets);
	int numDynamicOffsets = 0;

	VkWriteDescriptorSet writeSamplerDescriptorSets[VKBINDING_NUM];
	VKARRZERO(writeSamplerDescriptorSets);
	int numWriteSamplerDescriptorSets = 0;

	VkDescriptorImageInfo descriptorImageInfos[VKBINDING_MAX_TRXTURE_UNITS];

	VkDescriptorSet descriptorSets[LS_TOTAL];
	int numDescriptorSets = 0;

	VkDescriptorSet uniformDescriptorSet = VK_NULL_HANDLE;
	VkDescriptorSet samplerDescriptorSet = VK_NULL_HANDLE;

	const bool uniformNotSet = (vk_backend.currentProgram->ubo_vertex || vk_backend.currentProgram->ubo_fragment) && VK_NULL_HANDLE == vk_backend.currentProgram->descriptorSet[LS_UNIFORM];
	const bool samplerNotSet = vk_backend.currentProgram->numTextureUnits > 0 && VK_NULL_HANDLE == vk_backend.currentProgram->descriptorSet[LS_SAMPLER];


	if (uboUpdateMask == 0 && !uniformNotSet && !samplerNotSet) // if uniforms and textures are not changed
	{
		if (vk_backend.currentDescriptorSet[LS_UNIFORM] != vk_backend.currentProgram->descriptorSet[LS_UNIFORM]
				|| vk_backend.currentDescriptorSet[LS_SAMPLER] != vk_backend.currentProgram->descriptorSet[LS_SAMPLER]) // if current global descript set bindings are changed
		{
			if (VK_NULL_HANDLE != vk_backend.currentProgram->descriptorSet[LS_UNIFORM]) // re-binding uniform descript set
			{
				if(vk_backend.currentProgram->ubo_vertex)
				{
					dynamicOffsets[numDynamicOffsets] = vk_backend.currentProgram->uniformBuffer_vertex.offset;
					numDynamicOffsets++;
				}
				if(vk_backend.currentProgram->ubo_fragment)
				{
					dynamicOffsets[numDynamicOffsets] = vk_backend.currentProgram->uniformBuffer_fragment.offset;
					numDynamicOffsets++;
				}
				descriptorSets[numDescriptorSets++] = vk_backend.currentProgram->descriptorSet[LS_UNIFORM];
			}

			if (VK_NULL_HANDLE != vk_backend.currentProgram->descriptorSet[LS_SAMPLER]) // re-binding sampler descript set
			{
				descriptorSets[numDescriptorSets++] = vk_backend.currentProgram->descriptorSet[LS_SAMPLER];
			}

			vk_backend.currentDescriptorSet[LS_UNIFORM] = vk_backend.currentProgram->descriptorSet[LS_UNIFORM];
			vk_backend.currentDescriptorSet[LS_SAMPLER] = vk_backend.currentProgram->descriptorSet[LS_SAMPLER];

			vkCmdBindDescriptorSets(vk_context.currentFrameCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk_backend.currentProgram->pipelineLayout->pipelineLayout, 0, numDescriptorSets, descriptorSets, numDynamicOffsets, dynamicOffsets);
		}
		return;
	}

	vk_backend.currentProgram->uboUpdate = false;


	const bool vertexUniformChanged = (uboUpdateMask & UTM_VERTEX) || uniformNotSet;
	const bool fragmentUniformChanged = (uboUpdateMask & UTM_FRAGMENT) || uniformNotSet;

	if(vertexUniformChanged || fragmentUniformChanged)
	{
		if(vk_backend.currentProgram->ubo_vertex && vertexUniformChanged)
		{
			VKBufferMap_t vertexMap;

			// update UBO data
			R_VK_WriteUniformBufferObject(vk_backend.currentProgram->ubo_vertex, vk_backend.currentProgram->uboSize_vertex, &vertexMap);

			// if pipeline not update descriptor sets in this frame, or last buffer is full
			if (!vk_backend.currentProgram->uniformBuffer_vertex.buffer || vk_backend.currentProgram->uniformBuffer_vertex.buffer->buffer != vertexMap.buffer->buffer)
			{
				vk_backend.currentProgram->uniformBuffer_vertex = vertexMap;
				if (VK_NULL_HANDLE == uniformDescriptorSet)
					uniformDescriptorSet = R_VK_CreateUniformDescriptorSetForUpdate();
			}
			else
				vk_backend.currentProgram->uniformBuffer_vertex.offset = vertexMap.offset;
		}

		if(vk_backend.currentProgram->ubo_fragment && fragmentUniformChanged)
		{
			VKBufferMap_t fragmentMap;

			// update UBO data
			R_VK_WriteUniformBufferObject(vk_backend.currentProgram->ubo_fragment, vk_backend.currentProgram->uboSize_fragment, &fragmentMap);

			// if pipeline not update descriptor sets in this frame, or last buffer is full
			if (!vk_backend.currentProgram->uniformBuffer_fragment.buffer || vk_backend.currentProgram->uniformBuffer_fragment.buffer->buffer != fragmentMap.buffer->buffer)
			{
				vk_backend.currentProgram->uniformBuffer_fragment = fragmentMap;
				if (VK_NULL_HANDLE == uniformDescriptorSet)
					uniformDescriptorSet = R_VK_CreateUniformDescriptorSetForUpdate();
			}
			else
				vk_backend.currentProgram->uniformBuffer_fragment.offset = fragmentMap.offset;
		}
	}

	if (VK_NULL_HANDLE != uniformDescriptorSet) // update all uniform bindings
	{
		if (vk_backend.currentProgram->ubo_vertex)
		{
			VKZERO(descriptorBufferInfo0);
			descriptorBufferInfo0.buffer = vk_backend.currentProgram->uniformBuffer_vertex.buffer->buffer;
			descriptorBufferInfo0.offset = 0;
			descriptorBufferInfo0.range = vk_backend.currentProgram->uboSize_vertex;

			writeDescriptorSets[numWriteDescriptorSets].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writeDescriptorSets[numWriteDescriptorSets].dstSet = uniformDescriptorSet;
			writeDescriptorSets[numWriteDescriptorSets].dstBinding = 0;
			writeDescriptorSets[numWriteDescriptorSets].dstArrayElement = 0;
			writeDescriptorSets[numWriteDescriptorSets].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
			writeDescriptorSets[numWriteDescriptorSets].descriptorCount = 1;
			writeDescriptorSets[numWriteDescriptorSets].pBufferInfo = &descriptorBufferInfo0;
			writeDescriptorSets[numWriteDescriptorSets].pImageInfo = NULL;
			writeDescriptorSets[numWriteDescriptorSets].pTexelBufferView = NULL;

			numWriteDescriptorSets++;
		}

		if (vk_backend.currentProgram->ubo_fragment)
		{
			VKZERO(descriptorBufferInfo1);
			descriptorBufferInfo1.buffer = vk_backend.currentProgram->uniformBuffer_fragment.buffer->buffer;
			descriptorBufferInfo1.offset = 0;
			descriptorBufferInfo1.range = vk_backend.currentProgram->uboSize_fragment;

			writeDescriptorSets[numWriteDescriptorSets].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writeDescriptorSets[numWriteDescriptorSets].dstSet = uniformDescriptorSet;
			writeDescriptorSets[numWriteDescriptorSets].dstBinding = 1;
			writeDescriptorSets[numWriteDescriptorSets].dstArrayElement = 0;
			writeDescriptorSets[numWriteDescriptorSets].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
			writeDescriptorSets[numWriteDescriptorSets].descriptorCount = 1;
			writeDescriptorSets[numWriteDescriptorSets].pBufferInfo = &descriptorBufferInfo1;
			writeDescriptorSets[numWriteDescriptorSets].pImageInfo = NULL;
			writeDescriptorSets[numWriteDescriptorSets].pTexelBufferView = NULL;

			numWriteDescriptorSets++;
		}
	}
	// update uniform offsets
	if (vk_backend.currentProgram->ubo_vertex)
		dynamicOffsets[numDynamicOffsets++] = vk_backend.currentProgram->uniformBuffer_vertex.offset;
	if (vk_backend.currentProgram->ubo_fragment)
		dynamicOffsets[numDynamicOffsets++] = vk_backend.currentProgram->uniformBuffer_fragment.offset;


	if (vk_backend.currentProgram->numTextureUnits > 0 && ((uboUpdateMask >= UTM_IMAGE) || VK_NULL_HANDLE == vk_backend.currentProgram->descriptorSet[LS_SAMPLER]))
	{
		VKARRZERO(descriptorImageInfos);

		if (VK_NULL_HANDLE == samplerDescriptorSet)
			samplerDescriptorSet = R_VK_CreateSamplerDescriptorSetForUpdate();
		for (int i = 0; i < vk_backend.currentProgram->numTextureUnits; i++)
		{
			//if (uboUpdateMask & (UTM_IMAGE << i))
			if(vk_backend.currentProgram->textureTypes[i] != TUT_NONE)
			{
				VKImage_t *image = vk_backend.currentProgram->textures[i];
				if (!image) // always binding one
				 	image = vk_backend.currentProgram->textureTypes[i] == TUT_CUBEMAP ? globalImages->defaultCubeMapImage->vk_image : globalImages->defaultImage->vk_image;

				descriptorImageInfos[i].imageLayout = image->samplerLayout;
				descriptorImageInfos[i].imageView = image->imageView;
				descriptorImageInfos[i].sampler = image->sampler;

				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].dstSet = samplerDescriptorSet;
				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].dstBinding = VKBINDING_TRXTURES_SLOT(i);
				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].dstArrayElement = 0;
				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].descriptorCount = 1;
				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].pBufferInfo = NULL;
				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].pImageInfo = &descriptorImageInfos[i];
				writeSamplerDescriptorSets[numWriteSamplerDescriptorSets].pTexelBufferView = NULL;
				numWriteSamplerDescriptorSets++;
			}
		}
	}

	if (uniformDescriptorSet) // update and cache new uniform descript set
	{
		vkUpdateDescriptorSets(vk_context.device, numWriteDescriptorSets, writeDescriptorSets, 0, NULL);
		vk_backend.currentProgram->descriptorSet[LS_UNIFORM] = uniformDescriptorSet;
	}
	else // using old uniform descript set
		uniformDescriptorSet = vk_backend.currentProgram->descriptorSet[LS_UNIFORM];

	if (samplerDescriptorSet) // update and cache new sampler descript set to program
	{
		vkUpdateDescriptorSets(vk_context.device, numWriteSamplerDescriptorSets, writeSamplerDescriptorSets, 0, NULL);
		vk_backend.currentProgram->descriptorSet[LS_SAMPLER] = samplerDescriptorSet;
	}
	else // using old sampler descript set
		samplerDescriptorSet = vk_backend.currentProgram->descriptorSet[LS_SAMPLER];

	if (VK_NULL_HANDLE != uniformDescriptorSet) // check uniform descript set required to program
	{
		descriptorSets[numDescriptorSets] = uniformDescriptorSet;
		numDescriptorSets++;
	}
	if (VK_NULL_HANDLE != samplerDescriptorSet) // check sampler descript set required
	{
		descriptorSets[numDescriptorSets] = samplerDescriptorSet;
		numDescriptorSets++;
	}

	vkCmdBindDescriptorSets(vk_context.currentFrameCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk_backend.currentProgram->pipelineLayout->pipelineLayout, 0, numDescriptorSets, descriptorSets, numDynamicOffsets, dynamicOffsets);

	// sync to global
	vk_backend.currentDescriptorSet[LS_UNIFORM] = vk_backend.currentProgram->descriptorSet[LS_UNIFORM];
	vk_backend.currentDescriptorSet[LS_SAMPLER] = vk_backend.currentProgram->descriptorSet[LS_SAMPLER];
}

void R_VK_CmdDraw(int vertexCount, int firstVertex)
{
	R_VK_UpdateUniformBufferObject();
	vkCmdDraw(vk_context.currentFrameCommandBuffer, vertexCount, 1, firstVertex, 0);
}

void R_VK_CmdDrawInstance(int vertexCount, int instanceCount, int firstVertex, int firstInstance)
{
	R_VK_UpdateUniformBufferObject();
	vkCmdDraw(vk_context.currentFrameCommandBuffer, vertexCount, instanceCount, firstVertex, firstInstance);
}

void R_VK_CmdDrawIndexed(int indexCount, int firstIndex, int vertexOffset)
{
	R_VK_UpdateUniformBufferObject();
	vkCmdDrawIndexed(vk_context.currentFrameCommandBuffer, indexCount, 1, firstIndex, vertexOffset, 0);
}

void R_VK_CmdDrawIndexedInstance(int indexCount, int instanceCount, int firstIndex, int vertexOffset, int firstInstance)
{
	R_VK_UpdateUniformBufferObject();
	vkCmdDrawIndexed(vk_context.currentFrameCommandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}

void R_VK_CmdBindIndexBuffer(VkBuffer buffer, int offset)
{
	vkCmdBindIndexBuffer(vk_context.currentFrameCommandBuffer, buffer, offset, VK_INDEX_TYPE_UINT32);
}

void R_VK_CmdBindVertexBuffer(VkBuffer pBuffer, VkDeviceSize offset)
{
	vkCmdBindVertexBuffers(vk_context.currentFrameCommandBuffer, 0, 1, &pBuffer, &offset);
}

void R_VK_CmdBindVertexBuffers(int bindingCount, const VkBuffer* pBuffers, const VkDeviceSize* pOffsets)
{
	vkCmdBindVertexBuffers(vk_context.currentFrameCommandBuffer, 0, bindingCount, pBuffers, pOffsets);
}

#define VKSTATE1_SET_BOOL(b, x) if(b) { vk_backend.state.st1 |= (x); } else { vk_backend.state.st1 &= ~(globalState_t)(x); }
#define VKSTATE1_UNSET_BOOL(b, x) if(b) { vk_backend.state.st1 &= ~(globalState_t)(x); } else { vk_backend.state.st1 |= (x); }
#define VKSTATE1_SET(x) if((x) > 0) { vk_backend.state.st1 |= HIGHI_BIT(x); }

#define VKSTATE2_SET_BOOL(b, x) if(b) { vk_backend.state.st2 |= (x); } else { vk_backend.state.st2 &= ~(globalState_t)(x); }
#define VKSTATE2_UNSET_BOOL(b, x) if(b) { vk_backend.state.st2 &= ~(globalState_t)(x); } else { vk_backend.state.st2 |= (x); }
#define VKSTATE2_SET(x) if((x) > 0) { vk_backend.state.st2 |= HIGHI_BIT(x); }

#define VKSTATE1_IS_TRUE(x) (vk_backend.state.st1 & (x))
#define VKSTATE2_IS_TRUE(x) (vk_backend.state.st2 & (x))

/**
 * 渲染管线固定状态: 变更时创建新的渲染管线, 主要是针对状态开关类型的状态
 * 深度测试
 * 模版测试
 * 混合
 * 裁剪测试
 * 写入深度
 * 写入颜色
 * 多边形模式
 * 图元类型
 * 多边形环绕模式
 * 裁剪面
 * 深度比较方法
 * 源/目标混合方法
*/

/**
 * 渲染管线可变状态: 绑定管线时动态重新设置, 必须先开启命令缓冲区, 主要是针对具体数值类型的状态
 * 视口大小
 * 裁剪框大小
 * 线宽度
 * 模版正反面参考值/写入掩码
 */

void R_VK_EnableDepthTest(bool enabled)
{
	VKSTATE1_SET_BOOL(enabled, ST_DEPTH_TEST_BIT);
}

void R_VK_EnableStencilTest(bool enabled)
{
	VKSTATE1_SET_BOOL(enabled, ST_STENCIL_TEST_BIT);
}

void R_VK_EnableBlend(bool enabled)
{
	VKSTATE1_SET_BOOL(enabled, ST_BLEND_BIT);
}

void R_VK_EnableScissorTest(bool enabled)
{
	VKSTATE1_SET_BOOL(enabled, ST_SCISSOR_TEST_BIT);
	if (vk_context.inCommandRecording)
	{
		if(enabled)
			VK_Scissor(vk_backend.dynamicState.scissor[0], vk_backend.dynamicState.scissor[1], vk_backend.dynamicState.scissor[2], vk_backend.dynamicState.scissor[3]);
		else
			VK_Scissor(0, 0, vk_backend.dynamicState.renderWidth, vk_backend.dynamicState.renderHeight);
	}
}

bool R_VK_IsDepthTestEnabled()
{
	return VKSTATE1_IS_TRUE(ST_DEPTH_TEST_BIT);
}

bool R_VK_IsStencilTestEnabled()
{
	return VKSTATE1_IS_TRUE(ST_STENCIL_TEST_BIT);
}

bool R_VK_IsBlendEnabled()
{
	return VKSTATE1_IS_TRUE(ST_BLEND_BIT);
}

bool R_VK_IsScissorTestEnabled()
{
	return VKSTATE1_IS_TRUE(ST_SCISSOR_TEST_BIT);
}

bool R_VK_IsCullFaceEnabled()
{
	return VKSTATE1_IS_TRUE(ST_CULL_FACE_BIT);
}

bool R_VK_IsPolygonOffsetEnabled()
{
	return VKSTATE1_IS_TRUE(ST_POLYGON_OFFSET_BIT);
}

void R_VK_DepthMask(bool write)
{
	VKSTATE1_UNSET_BOOL(write, ST_DEPTH_MASK_BIT);
}

void R_VK_ColorMask(bool r, bool g, bool b, bool a)
{
	VKSTATE1_UNSET_BOOL(r, ST_COLORMASK_R_BIT);
	VKSTATE1_UNSET_BOOL(g, ST_COLORMASK_G_BIT);
	VKSTATE1_UNSET_BOOL(b, ST_COLORMASK_B_BIT);
	VKSTATE1_UNSET_BOOL(a, ST_COLORMASK_A_BIT);
}

void R_VK_PolygonMode(int mode)
{
	VKSTATE1_CLEAR(ST_POLYGON_BITS);
	VKSTATE1_SET(mode);
}

void R_VK_Begin(int mode)
{
	VKSTATE1_CLEAR(ST_PRIMITIVE_BITS);
	VKSTATE1_SET(mode);
}

void R_VK_EnableCullFace(bool enabled)
{
    R_VK_CullFace(enabled ? vk_backend.dynamicState.cullFace : ST_CULL_NONE);
}

void R_VK_FrontFace(int mode)
{
	VKSTATE1_SET_BOOL(mode, ST_FRONT_CW_BIT);
}

void R_VK_CullFace(int face)
{
    vk_backend.dynamicState.cullFace = face;
	VKSTATE1_CLEAR(ST_CULL_BITS);
	if(face == ST_CULL_FRONT_AND_BACK)
	    vk_backend.state.st1 |= (ST_CULL_FRONT_BIT | ST_CULL_BACK_BIT);
	else
	    VKSTATE1_SET(face);
}

void R_VK_EnablePolygonOffset(bool enabled)
{
	VKSTATE1_SET_BOOL(enabled, ST_POLYGON_OFFSET_BIT);
}

void R_VK_DepthFunc(int func)
{
	VKSTATE1_CLEAR(ST_DEPTHFUNC_BITS);
	VKSTATE1_SET(func);
}

void R_VK_BlendFunc(int src, int dst)
{
	VKSTATE1_CLEAR(ST_BLEND_BITS);
	VKSTATE1_SET(src);
	VKSTATE1_SET(dst);
}

void R_VK_StencilOp(int sfail, int dpfail, int dppass)
{
	VKSTATE2_CLEAR(ST_STENCILOP_BITS);
	if (sfail)
	{
		VKSTATE2_SET(sfail);
		sfail += ST_STENCILOP_BACK_STRIDE;
		VKSTATE2_SET(sfail);
	}
	if (dppass)
	{
		dppass += ST_STENCILOP_PASS_STRIDE;
		VKSTATE2_SET(dppass);
		dppass += ST_STENCILOP_BACK_STRIDE;
		VKSTATE2_SET(dppass);
	}
	if (dpfail)
	{
		dpfail += ST_STENCILOP_DEPTHFAIL_STRIDE;
		VKSTATE2_SET(dpfail);
		dpfail += ST_STENCILOP_BACK_STRIDE;
		VKSTATE2_SET(dpfail);
	}
}

void R_VK_StencilOpSeparate(int face, int sfail, int dpfail, int dppass)
{
	if (face == ST_CULL_FRONT)
	{
		VKSTATE2_CLEAR(ST_STENCIL_FRONT_OP_BITS);
		if (sfail)
		{
			VKSTATE2_SET(sfail);
		}
		if (dppass)
		{
			dppass += ST_STENCILOP_PASS_STRIDE;
			VKSTATE2_SET(dppass);
		}
		if (dpfail)
		{
			dpfail += ST_STENCILOP_DEPTHFAIL_STRIDE;
			VKSTATE2_SET(dpfail);
		}
	}
	else if (face == ST_CULL_BACK)
	{
		VKSTATE2_CLEAR(ST_STENCIL_BACK_OP_BITS);
		if (sfail)
		{
			sfail += ST_STENCILOP_BACK_STRIDE;
			VKSTATE2_SET(sfail);
		}
		if (dppass)
		{
			dppass += ST_STENCILOP_PASS_STRIDE;
			dppass += ST_STENCILOP_BACK_STRIDE;
			VKSTATE2_SET(dppass);
		}
		if (dpfail)
		{
			dpfail += ST_STENCILOP_DEPTHFAIL_STRIDE;
			dpfail += ST_STENCILOP_BACK_STRIDE;
			VKSTATE2_SET(dpfail);
		}
	}
	else
	    R_VK_StencilOp(sfail, dpfail, dppass);
}

void R_VK_StencilMask(unsigned int mask)
{
	vk_backend.dynamicState.stencilWriteMask[0] = vk_backend.dynamicState.stencilWriteMask[1] = mask;

	if (vk_context.inCommandRecording)
		VK_StencilMask(mask);
}

void R_VK_StencilMaskSeparate(int face, unsigned int mask)
{
	if (face == ST_CULL_FRONT)
	{
		vk_backend.dynamicState.stencilWriteMask[0] = mask;

		if (vk_context.inCommandRecording)
			VK_StencilMaskSeparate(VK_STENCIL_FACE_FRONT_BIT, mask);
	}
	else if (face == ST_CULL_BACK)
	{
		vk_backend.dynamicState.stencilWriteMask[1] = mask;

		if (vk_context.inCommandRecording)
			VK_StencilMaskSeparate(VK_STENCIL_FACE_BACK_BIT, mask);
	}
	else
		R_VK_StencilMask(mask);
}

void R_VK_DrawArrays(int mode, int first, int count)
{
	globalState_t lastSt1 = vk_backend.state.st1;
	R_VK_Begin(mode);
	R_VK_CmdDraw(count, first);
	vk_backend.state.st1 = lastSt1;
}

void R_VK_Clear(bool color, bool depth, bool stencil)
{
	if (!vk_context.inCommandRecording)
		return;

    int mask = 0;
    if(color)
        mask |= VK_IMAGE_ASPECT_COLOR_BIT;
    if(depth)
        mask |= VK_IMAGE_ASPECT_DEPTH_BIT;
    if(stencil)
        mask |= VK_IMAGE_ASPECT_STENCIL_BIT;
    if(mask == 0)
        return;

    VK_Clear2(mask, vk_backend.dynamicState.clearColor[0], vk_backend.dynamicState.clearColor[1], vk_backend.dynamicState.clearColor[2], vk_backend.dynamicState.clearColor[3], vk_backend.dynamicState.clearDepth, vk_backend.dynamicState.clearStencil, 0, 0, vk_backend.dynamicState.renderWidth, vk_backend.dynamicState.renderHeight);
}

void R_VK_StencilFunc(int func, int ref, unsigned int mask)
{
	VKSTATE2_CLEAR(ST_STENCILFUNC_BITS);
	if(func)
	{
		VKSTATE2_SET(func);
		func += ST_STENCILFUNC_BACK_STRIDE;
		VKSTATE2_SET(func);
	}
	vk_backend.dynamicState.stencilReference[0] = vk_backend.dynamicState.stencilReference[1] = ref;
	vk_backend.dynamicState.stencilMask[0] = vk_backend.dynamicState.stencilMask[1] = mask;

	if (vk_context.inCommandRecording)
		VK_StencilFunc(ref, mask);
}

void R_VK_StencilFuncSeparate(int face, int func, int ref, unsigned int mask)
{
	if (face == ST_CULL_FRONT)
	{
		VKSTATE2_CLEAR(ST_STENCILFUNC_FRONT_BITS);
		if (func)
		{
			VKSTATE2_SET(func);
		}
		vk_backend.dynamicState.stencilReference[0] = ref;
		vk_backend.dynamicState.stencilMask[0] = mask;
		
		if (vk_context.inCommandRecording)
			VK_StencilFuncSeparate(VK_STENCIL_FACE_FRONT_BIT, ref, mask);
	}
	else if (face == ST_CULL_BACK)
	{
		VKSTATE2_CLEAR(ST_STENCILFUNC_BACK_BITS);
		if (func)
		{
			func += ST_STENCILFUNC_BACK_STRIDE;
			VKSTATE2_SET(func);
		}
		vk_backend.dynamicState.stencilReference[1] = ref;
		vk_backend.dynamicState.stencilMask[1] = mask;

		if (vk_context.inCommandRecording)
			VK_StencilFuncSeparate(VK_STENCIL_FACE_BACK_BIT, ref, mask);
	}
	else
	    R_VK_StencilFunc(func, ref, mask);
}

void R_VK_Viewport(int x, int y, int w, int h)
{
	vk_backend.dynamicState.viewport[0] = x;
	vk_backend.dynamicState.viewport[1] = y;
	vk_backend.dynamicState.viewport[2] = w;
	vk_backend.dynamicState.viewport[3] = h;

	if (vk_context.inCommandRecording)
		VK_Viewport(x, y, w, h, vk_backend.dynamicState.depthRanges[0], vk_backend.dynamicState.depthRanges[1]);
}

void R_VK_ViewportDepthRange(int x, int y, int w, int h, float minZ, float maxZ)
{
	vk_backend.dynamicState.viewport[0] = x;
	vk_backend.dynamicState.viewport[1] = y;
	vk_backend.dynamicState.viewport[2] = w;
	vk_backend.dynamicState.viewport[3] = h;
	vk_backend.dynamicState.depthRanges[0] = minZ;
	vk_backend.dynamicState.depthRanges[1] = maxZ;

	if (vk_context.inCommandRecording)
		VK_Viewport(x, y, w, h, minZ, maxZ);
}

void R_VK_DepthRange(float minZ, float maxZ)
{
	vk_backend.dynamicState.depthRanges[0] = minZ;
	vk_backend.dynamicState.depthRanges[1] = maxZ;

	if (vk_context.inCommandRecording)
		VK_Viewport(vk_backend.dynamicState.viewport[0], vk_backend.dynamicState.viewport[1], vk_backend.dynamicState.viewport[2], vk_backend.dynamicState.viewport[3], minZ, maxZ);
}

void R_VK_Scissor(int x, int y, int w, int h)
{
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (w < 0) w = idMath::Max(INT32_MAX - x, 0);
	if (h < 0) h = idMath::Max(INT32_MAX - y, 0);
	vk_backend.dynamicState.scissor[0] = x;
	vk_backend.dynamicState.scissor[1] = y;
	vk_backend.dynamicState.scissor[2] = w;
	vk_backend.dynamicState.scissor[3] = h;

	if (vk_context.inCommandRecording)
	{
		if(VKSTATE1_BIT(vk_backend.state, ST_SCISSOR_TEST_BIT))
			VK_Scissor(x, y, w, h);
		else
			VK_Scissor(0, 0, vk_backend.dynamicState.renderWidth, vk_backend.dynamicState.renderHeight);
	}
}

void R_VK_LineWidth(float width)
{
	vk_backend.dynamicState.lineWidth = width;

	if (vk_context.inCommandRecording)
		VK_LineWidth(width);
}

void R_VK_PolygonOffset(float factor, float units)
{
    vk_backend.dynamicState.polygonFactor = factor;
    vk_backend.dynamicState.polygonUnits = units;

	if (vk_context.inCommandRecording)
        VK_PolygonOffset(factor, units);
}

void R_VK_ClearColor(float r, float g, float b, float a)
{
	vk_backend.dynamicState.clearColor[0] = r;
	vk_backend.dynamicState.clearColor[1] = g;
	vk_backend.dynamicState.clearColor[2] = b;
	vk_backend.dynamicState.clearColor[3] = a;
}

void R_VK_ClearDepth(float depth)
{
	vk_backend.dynamicState.clearDepth = depth;
}

void R_VK_ClearStencil(int stencil)
{
	vk_backend.dynamicState.clearStencil = stencil;
}

void R_VK_Color4f(float r, float g, float b, float a)
{
	R_VK_Uniform4f(VKGLOBAL_PARM_OFFSET(glColor), r, g, b, a);
}

void R_VK_Color4fv(float color[4])
{
	R_VK_Uniform4fv(VKGLOBAL_PARM_OFFSET(glColor), color);
}

/**
 * 设置当前渲染宽高
 * @param w 宽度
 * @param h 高度
 */
void R_VK_SetRenderSize(int w, int h)
{
	vk_backend.dynamicState.renderWidth = w > 0 ? w : vk_context.swapchain.width;
	vk_backend.dynamicState.renderHeight = h > 0 ? h : vk_context.swapchain.height;
}

/**
 * 设置当前渲染通道信息
 * @param renderPass 渲染通道
 * @param w 宽度
 * @param h 高度
 */
void R_VK_SetRenderPass(VKRenderPass_t *renderPass, int w, int h)
{
	vk_backend.state.renderPass = VKDYNAMIC_RENDERING_DISABLED && renderPass ? renderPass->renderPass : VK_NULL_HANDLE;
	vk_backend.currentRenderPass = renderPass;
	R_VK_SetRenderSize(w, h);
}

void R_VK_BeginMainRenderPass()
{
	if (vk_context.inCommandRecording)
	{
		if (!vk_context.inRenderPass)
		{
			R_VK_BeginRenderPass();
			R_VK_SetRenderPass(VK_GetCurrentRenderPass(), 0, 0);
		}
	}
}

void R_VK_EndMainRenderPass()
{
	if (vk_context.inCommandRecording)
	{
		if (vk_context.inRenderPass)
		{
			R_VK_EndRenderPass();
			R_VK_SetRenderPass(NULL, 0, 0);
		}
	}
}

void R_VK_UseVertexColor(bool enable)
{
	static const float ColorModulate = 1.0f;

	if(enable)
	{
		R_VK_Uniform1f(VKGLOBAL_PARM_OFFSET(colorModulate), ColorModulate);
		R_VK_Uniform1f(VKGLOBAL_PARM_OFFSET(colorAdd), 0.0f);
	}
	else
	{
		R_VK_Uniform1f(VKGLOBAL_PARM_OFFSET(colorModulate), 0.0f);
		R_VK_Uniform1f(VKGLOBAL_PARM_OFFSET(colorAdd), 1.0f);
	}
}

static void R_VK_CopyImageBaseInfo(VKImage_t *dstImage, const VKImage_t *srcImage)
{
	dstImage->sampler = srcImage->sampler;
	dstImage->format = srcImage->format;
	dstImage->width = srcImage->width;
	dstImage->height = srcImage->height;
	dstImage->mipLevels = srcImage->mipLevels;
	dstImage->layers = srcImage->layers;
	dstImage->usage = srcImage->usage;
	dstImage->cubeMap = srcImage->cubeMap;
	dstImage->type = srcImage->type;
	dstImage->sampleCount = srcImage->sampleCount;
	dstImage->attachmentLayout = srcImage->attachmentLayout;
	dstImage->samplerLayout = srcImage->samplerLayout;
	dstImage->aspectFlags = srcImage->aspectFlags;
}

/**
 * 交换texnum指向的图像到新创建的临时的图像槽中, 新创建的图像将被延时销毁, 返回新的图像地址(texnum指向新的内存地址)
 * @param texnum
 */
void R_VK_CreateNewImage(VKHandle_t texnum, VKImage_t **image)
{
	VKImage_t *oldImage = vk_context.images.list[texnum];

	// Allocate new temp image slot
	VKImage_t *newImage;
	VKHandle_t newHandle = VK_AllocImage(&newImage);
	// Swap texnum and new temp image slot data
	VK_SwapImage(texnum, newHandle);
	// Copy image base info
	R_VK_CopyImageBaseInfo(newImage, oldImage);
	// Defer destroy the image by new temp handle
	R_VK_DestroyImage(newHandle);
	// return new image
	*image = newImage;
}

/**
 * 将texnum指向的图像移动到新创建的临时的图像槽中, 新创建的图像将被延时销毁(texnum指向的内存地址不变)
 * @param texnum
 */
void R_VK_ReCreateImage(VKHandle_t texnum)
{
	VKImage_t *image = vk_context.images.list[texnum];

	R_VK_ProgramsUnbind(image);
	// Allocate new temp image slot
	VKImage_t *newImage;
	VKHandle_t newHandle = VK_AllocImage(&newImage);
	// Move to new temp image slot
	VK_MoveImage(texnum, newHandle);
	// Copy image base info
	R_VK_CopyImageBaseInfo(image, newImage);
	// Defer destroy the image by new temp handle
	R_VK_DestroyImage(newHandle);
}

/**
 * 设置Vulkan对象名称
 * @param objType Vulkan对象类型
 * @param handle Vulkan对象句柄
 * @param name 名称
 * @param ...
 */
void R_VK_SetObjectName(int objType, uint64_t handle, const char *name, ...)
{
	if (!r_vkSetDebugInfo.GetBool()/* || !glConfig.debugOutput*/)
		return;

	if ((uint64_t)VK_NULL_HANDLE == handle)
		return;

	if (name)
	{
		char buffer[256];
		va_list ap;
		va_start(ap, name);
		vsprintf(buffer, name, ap);
		va_end(ap);
		VK_SetObjectName(objType, handle, buffer);
	}
	else
		VK_SetObjectName(objType, handle, "");
}

void R_VK_CopyColorAttachmentImage(VKImage_t *image, int x, int y, int width, int height, int dstX, int dstY, int dstWidth, int dstHeight, bool flipY)
{
	const bool inRenderPass = vk_context.inRenderPass;

	if(inRenderPass)
		R_VK_EndRenderPass();

#if 0
	if(width == dstWidth && height == dstHeight)
		VK_CopyColorAttachmentImage(image, x, y, width, height, dstX, dstY);
	else
#endif
	if(flipY)
		//VK_BlitColorAttachmentImage(image, x, y, width, height, dstX, dstY + dstHeight, dstWidth, dstY, false);
		VK_BlitColorAttachmentImage(image, x, y, width, height, dstX, dstY + dstHeight, dstWidth, -dstHeight, false);
	else
		VK_BlitColorAttachmentImage(image, x, y, width, height, dstX, dstY, dstWidth, dstHeight, false);

	/*
	if(flipY)
	printf("fff %d : %d %d %d %d | %d %d %d %d | %d %d | %d %d %d %d\n", vk_backend.frameCount, x, y, width, height, dstX, dstY + dstHeight, dstWidth, -dstHeight, vk_backend.dynamicState.renderWidth, vk_backend.dynamicState.renderHeight, vk_backend.dynamicState.viewport[0], vk_backend.dynamicState.viewport[1], vk_backend.dynamicState.viewport[2], vk_backend.dynamicState.viewport[3]);
	else
	printf("zzz %d : %d %d %d %d | %d %d %d %d | %d %d | %d %d %d %d\n", vk_backend.frameCount, x, y, width, height, dstX, dstY, dstWidth, dstHeight, vk_backend.dynamicState.renderWidth, vk_backend.dynamicState.renderHeight, vk_backend.dynamicState.viewport[0], vk_backend.dynamicState.viewport[1], vk_backend.dynamicState.viewport[2], vk_backend.dynamicState.viewport[3]);
	*/
	if(inRenderPass)
	{
		R_VK_BeginRenderPass();
		R_VK_SetRenderPass(VK_GetCurrentRenderPass(), 0, 0);
	}
}

void R_VK_CopyDepthStencilAttachmentImage(VKImage_t *image, int x, int y, int width, int height, int dstX, int dstY, int dstWidth, int dstHeight, int mask)
{
	const bool inRenderPass = vk_context.inRenderPass;

	if(inRenderPass)
		R_VK_EndRenderPass();

#if 0
	if(width == dstWidth && height == dstHeight)
		VK_CopyDepthStencilAttachmentImage(image, x, y, width, height, dstX, dstY, mask);
	else
		VK_BlitDepthStencilAttachmentImage(image, x, y, width, height, dstX, dstY, dstWidth, dstHeight, mask, false);
#endif
	VK_CopyDepthStencilAttachmentImage(image, x, y, width, height, dstX, dstY, mask);

	if(inRenderPass)
	{
		R_VK_BeginRenderPass();
		R_VK_SetRenderPass(VK_GetCurrentRenderPass(), 0, 0);
	}
}

void R_VK_DumpState(VKStateAttrib_t *ret, int mask)
{
	if (mask & SAT_STATIC)
	{
		ret->st1 = vk_backend.state.st1;
		ret->st2 = vk_backend.state.st2;
	}
	if (mask & SAT_DYNAMIC)
		ret->dynamicState = vk_backend.dynamicState;
	ret->mask = mask;
}

void R_VK_RestoreState(const VKStateAttrib_t *src, int mask)
{
#define VKCMP_NE4(a, b) ((a)[0] != (b)[0] || (a)[1] != (b)[1] || (a)[2] != (b)[2] || (a)[3] != (b)[3])
#define VKCMP_NE2(a, b) ((a)[0] != (b)[0] || (a)[1] != (b)[1])
#define VKCOPY_COMP4(a, b) { (a)[0] = (b)[0]; (a)[1] = (b)[1]; (a)[2] = (b)[2]; (a)[3] = (b)[3]; }
#define VKCOPY_COMP2(a, b) { (a)[0] = (b)[0]; (a)[1] = (b)[1]; }

	if (mask == SAT_NONE)
		mask = src->mask;

	if (mask & SAT_STATIC)
	{
		vk_backend.state.st1 = src->st1;
		vk_backend.state.st2 = src->st2;
	}

	if (mask & SAT_DYNAMIC)
	{
		if (VKCMP_NE4(vk_backend.dynamicState.viewport, src->dynamicState.viewport) || VKCMP_NE2(vk_backend.dynamicState.depthRanges, src->dynamicState.depthRanges))
		{
			R_VK_ViewportDepthRange(src->dynamicState.viewport[0], src->dynamicState.viewport[1], src->dynamicState.viewport[2], src->dynamicState.viewport[3], src->dynamicState.depthRanges[0], src->dynamicState.depthRanges[1]);
		}
		if (VKCMP_NE4(vk_backend.dynamicState.scissor, src->dynamicState.scissor))
		{
			R_VK_Scissor(src->dynamicState.scissor[0], src->dynamicState.scissor[1], src->dynamicState.scissor[2], src->dynamicState.scissor[3]);
		}
		if (vk_backend.dynamicState.lineWidth != src->dynamicState.lineWidth)
			R_VK_LineWidth(src->dynamicState.lineWidth);
		if (VKCMP_NE4(vk_backend.dynamicState.clearColor, src->dynamicState.clearColor))
		{
			R_VK_ClearColor(src->dynamicState.clearColor[0], src->dynamicState.clearColor[1], src->dynamicState.clearColor[2], src->dynamicState.clearColor[3]);
		}
		if (vk_backend.dynamicState.clearDepth != src->dynamicState.clearDepth)
			R_VK_ClearDepth(src->dynamicState.clearDepth);
		if (vk_backend.dynamicState.clearStencil != src->dynamicState.clearStencil)
			R_VK_ClearStencil(src->dynamicState.clearStencil);
		if (vk_backend.dynamicState.polygonFactor != src->dynamicState.polygonFactor || vk_backend.dynamicState.polygonUnits != src->dynamicState.polygonUnits)
			R_VK_PolygonOffset(src->dynamicState.polygonFactor, src->dynamicState.polygonUnits);
		if (vk_backend.dynamicState.cullFace != src->dynamicState.cullFace)
			R_VK_CullFace(src->dynamicState.cullFace);

		if (vk_backend.dynamicState.stencilReference[0] != src->dynamicState.stencilReference[0] || vk_backend.dynamicState.stencilMask[0] != src->dynamicState.stencilMask[0])
			VK_StencilFuncSeparate(VK_STENCIL_FACE_FRONT_BIT, vk_backend.dynamicState.stencilReference[0], vk_backend.dynamicState.stencilMask[0]);
		if (vk_backend.dynamicState.stencilReference[1] != src->dynamicState.stencilReference[1] || vk_backend.dynamicState.stencilMask[1] != src->dynamicState.stencilMask[1])
			VK_StencilFuncSeparate(VK_STENCIL_FACE_BACK_BIT, vk_backend.dynamicState.stencilReference[1], vk_backend.dynamicState.stencilMask[1]);
		if (vk_backend.dynamicState.stencilWriteMask[0] != src->dynamicState.stencilWriteMask[0])
			VK_StencilMaskSeparate(VK_STENCIL_FACE_FRONT_BIT, vk_backend.dynamicState.stencilWriteMask[0]);
		if (vk_backend.dynamicState.stencilWriteMask[1] != src->dynamicState.stencilWriteMask[1])
			VK_StencilMaskSeparate(VK_STENCIL_FACE_BACK_BIT, vk_backend.dynamicState.stencilWriteMask[1]);
	}
#undef VKCMP_NE4
#undef VKCMP_NE2
}

#ifdef _SHADOW_MAPPING
static VKRenderPass_t * R_VK_CreateShadowMappingRenderPass( int index )
{
	//const int index = load ? RST_SHADOW_MAPPING_LOAD : RST_SHADOW_MAPPING_CLEAR;
	const bool load = index == RST_SHADOW_MAPPING_LOAD;

	VkRenderPass renderPass;

    VkAttachmentDescription attachment;
    VKZERO(attachment);
    //附件
    attachment.samples = VK_SAMPLE_COUNT_1_BIT; // 采样数

	attachment.loadOp = load ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR; // 深度附件加载时执行操作
	attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE; // 深度附件存储时的操作
    attachment.format = SHADOW_MAPPING_ATTACHMENT_FORMAT; // 颜色图像格式
#if SHADOW_MAPPING_DEPTH_COMPONENT == 32
	attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // 如果无模版分量则必须VK_ATTACHMENT_LOAD_OP_DONT_CARE
	attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; // 如果无模版分量则必须VK_ATTACHMENT_LOAD_OP_DONT_CARE
#else
	attachment.stencilLoadOp = load ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR; // 模版附件加载时执行操作
	attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE; // 模版附件存储时执行操作
#endif
	attachment.initialLayout = /*load ? SHADOW_MAPPING_ATTACHMENT_LAYOUT : */SHADOW_MAPPING_ATTACHMENT_LAYOUT; // 图像附件初始布局
	attachment.finalLayout = SHADOW_MAPPING_ATTACHMENT_LAYOUT; // 图像附件最终布局

    // 附件
    VkAttachmentReference attachmentRef;
    VKZERO(attachmentRef);
    attachmentRef.attachment = 0; // 附件索引
    attachmentRef.layout = SHADOW_MAPPING_ATTACHMENT_LAYOUT;

    // 子通道
    VkSubpassDescription subpassDescription;
    VKZERO(subpassDescription);
	subpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpassDescription.colorAttachmentCount = 0; // 颜色附件数
	subpassDescription.pColorAttachments = NULL; // 颜色附件
	subpassDescription.pDepthStencilAttachment = &attachmentRef; // 深度模版附件

    // 子通道阶段依赖
    VkSubpassDependency subpassDependency;
    VKZERO(subpassDependency);
    // 颜色通道
    subpassDependency.srcSubpass = VK_SUBPASS_EXTERNAL; // 当前从子通道外部进入
    subpassDependency.dstSubpass = 0; // 进入子通道0
	if (load)
	{
		subpassDependency.srcStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT/* | VK_PIPELINE_STAGE_TRANSFER_BIT*/;
		subpassDependency.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT/* | VK_ACCESS_TRANSFER_WRITE_BIT*/;
		subpassDependency.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
	}
	else
	{
		subpassDependency.srcStageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
		subpassDependency.srcAccessMask = 0;
		subpassDependency.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
	}
	subpassDependency.dstStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;

    VkRenderPassCreateInfo createInfo;
    VKZERO(createInfo);
    createInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    createInfo.attachmentCount = 1; // 渲染通道附件数
    createInfo.pAttachments = &attachment; // 渲染通道附件
    createInfo.dependencyCount = 1; // 渲染子通道依赖数
    createInfo.pDependencies = &subpassDependency; // 渲染子通道依赖
    createInfo.subpassCount = 1; // 渲染子通道数量
    createInfo.pSubpasses = &subpassDescription; // 渲染子通道

    VkResult result = vkCreateRenderPass(vk_context.device, &createInfo, VK_GetAllocator(), &renderPass);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateRenderPass");
    VKDEBUG_SET_NAME(VK_OBJECT_TYPE_RENDER_PASS, (uint64_t)renderPass, "shadowMappingRenderPass_%d", index);

	VKRenderPass_t *renderPassRet;
	VK_AllocRenderPass(&renderPassRet);
	renderPassRet->renderPass = renderPass;
	renderPassRet->sampleCount = VK_SAMPLE_COUNT_1_BIT;
	renderPassRet->colorAttachments = 0;
	renderPassRet->start = false;

	return renderPassRet;
}
#endif

static VKRenderPass_t * R_VK_GetMainRenderPass(int rst)
{
	return rst == RST_MAIN_LOAD ? &vk_context.loadRenderPass : &vk_context.renderPass;
}

typedef VKRenderPass_t * (* createRenderPass_f)(int rst);

static createRenderPass_f renderPassLoadFuncs[RST_END] = {
	&R_VK_GetMainRenderPass, &R_VK_GetMainRenderPass,
	&R_VK_CreateShadowMappingRenderPass, &R_VK_CreateShadowMappingRenderPass,
};
static_assert(COUNT_OF(renderPassLoadFuncs) == RST_END, "");

VKRenderPass_t * R_VK_GetRenderPass(int rst)
{
	VKASSERT(rst >= RST_MAIN_CLEAR && rst < RST_END);

	if (vk_backend.stageRenderPasses[rst])
		return vk_backend.stageRenderPasses[rst];

	VKRenderPass_t *renderPass = renderPassLoadFuncs[rst](rst);
	vk_backend.stageRenderPasses[rst] = renderPass;
	return renderPass;
}

static VkBool32 R_VK_DebugUtilsMessengerCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageTypes, const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData, void *pUserData)
{
	const char *messageSeverityText = VK_BitToName_VkDebugUtilsMessageSeverityFlagBitsEXT(messageSeverity);
	const char *messageTypesText = VK_BitToName_VkDebugUtilsMessageTypeFlagBitsEXT(messageTypes);

	common->Printf("[%s-%s]: %d. %s\n", messageSeverityText, messageTypesText, vk_context.frameIndex, pCallbackData->pMessage);

	if ((r_vkDebugMessageUtils.GetInteger() & BIT(1)) && messageSeverity == VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT && messageTypes == VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)
	{
		VKASSERT(0);
	}

	return VK_FALSE;
}

void R_VK_SetupDebugUtilsMessenger(int mask)
{
	VK_WaitDeviceIdle();

	if (vk_context.debugMessenger)
	{
		VK_DestroyDebugUtilsMessenger();
		Sys_Printf("Destroy Vulkan Debug Utils Messenger\n");
	}

	if (mask)
	{
		Sys_Printf("Create Vulkan Debug Utils Messenger\n");
		VK_CreateDebugUtilsMessenger(0, 0, (void *)&R_VK_DebugUtilsMessengerCallback, NULL);
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_DEBUG_UTILS_MESSENGER_EXT, (uint64_t)vk_context.debugMessenger, "DebugUtilsMessenger");
	}
}

void R_VK_PrintContext()
{
    char *str = VK_DebugContext();

	common->Printf("%s", str);

	VKSTR_FREE(str);
}
