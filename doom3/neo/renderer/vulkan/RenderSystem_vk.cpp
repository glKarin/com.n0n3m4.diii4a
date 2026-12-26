#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"

#if IDVK_CONTAINER_SIZE_CONFIG
idCVar r_vkUsePipelineCache("r_vkUsePipelineCache", "0", CVAR_BOOL | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: using pipeline cache");
idCVar r_vkSetDebugInfo("r_vkSetDebugInfo", "0", CVAR_INTEGER | CVAR_RENDERER, "[Vulkan]: setup object debug info", 0, 2, idCmdSystem::ArgCompletion_Integer<0, 2>);
idCVar r_vkEnableValidationLayer("r_vkEnableValidationLayer", "0", CVAR_BOOL | CVAR_RENDERER | CVAR_INIT, "[Vulkan]: enable validation layer");
idCVar r_vkUseGlobalUniform("r_vkUseGlobalUniform", "0", CVAR_BOOL | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: using global uniform");
idCVar r_vkShrinkStagingBuffer("r_vkShrinkStagingBuffer", "1", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: shrink staging buffer");
idCVar r_vkPhysicalDevice("r_vkPhysicalDevice", "-1", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: force select physical device");
idCVar r_vkUseDynamicRendering("r_vkUseDynamicRendering", "0", CVAR_BOOL | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: using dynamic rendering");
idCVar r_vkOptimizeSPIRV("r_vkOptimizeSPIRV", "1", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: enable SPIRV optimizer");
idCVar r_vkDebugMessageUtils("r_vkDebugMessageUtils", "0", CVAR_INTEGER | CVAR_RENDERER, "[Vulkan]: enable debug message utils", 0, 2, idCmdSystem::ArgCompletion_Integer<0, 2>);

#define VKCVAR_ELEMENT_RANGE , 1, (float)INT_MAX
#define VKCVAR_MEMORY_RANGE , 1, (float)INT_MAX

// vk_context
idCVar r_vkContextPipelineSize("r_vkContextPipelineSize", "128", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global pipeline list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextPipelineGranularity("r_vkContextPipelineGranularity", "128", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global pipeline list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextPipelineLayoutSize("r_vkContextPipelineLayoutSize", "64", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global pipeline layout list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextPipelineLayoutGranularity("r_vkContextPipelineLayoutGranularity", "64", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global pipeline layout list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextShaderSize("r_vkContextShaderSize", "128", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global shader list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextShaderGranularity("r_vkContextShaderGranularity", "128", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global shader list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextSamplerSize("r_vkContextSamplerSize", "128", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global sampler list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextSamplerGranularity("r_vkContextSamplerGranularity", "128", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global sampler list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextImageViewSize("r_vkContextImageViewSize", "6", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global image view list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextImageViewGranularity("r_vkContexImageViewGranularity", "6", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global image view list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextImageSize("r_vkContextImageSize", "2048", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global image list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextImageGranularity("r_vkContextImageGranularity", "2048", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global image list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextBufferSize("r_vkContextBufferSize", "2048", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global buffer list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkContextBufferGranularity("r_vkContextBufferGranularity", "2048", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: global buffer list allocation granularity" VKCVAR_ELEMENT_RANGE);

// vk_backend
idCVar r_vkBackendSamplerSize("r_vkBackendSamplerSize", "128", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: sampler list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkBackendSamplerGranularity("r_vkBackendSamplerGranularity", "128", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: sampler list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkBackendFreeBufferSize("r_vkBackendFreeBuffersSize", "1024", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: defer free buffers list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkBackendFreeBufferGranularity("r_vkBackendFreeBuffersGranularity", "1024", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: defer free buffers list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkBackendPurgeImageSize("r_vkBackendPurgeImagesSize", "512", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: defer purge images list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkBackendPurgeImageGranularity("r_vkBackendPurgeImagesGranularity", "512", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: defer purge images list allocation granularity" VKCVAR_ELEMENT_RANGE);
idCVar r_vkBackendPipelineLayoutSize("r_vkBackendPipelineLayoutSize", "64", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: pipeline layout list initialize size" VKCVAR_ELEMENT_RANGE);
idCVar r_vkBackendPipelineLayoutGranularity("r_vkBackendPipelineLayoutGranularity", "64", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: pipeline layout list allocation granularity" VKCVAR_ELEMENT_RANGE);

// vk_query
idCVar r_vkQueryFrameCount("r_vkQueryFrameCount", "256", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: query count in frame" VKCVAR_ELEMENT_RANGE);

// vk_buffer
idCVar r_vkStagingWriteBufferBlockSize("r_vkStagingWriteBufferBlockSize", "64", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: staging write buffer block size(Mb)" VKCVAR_MEMORY_RANGE);
idCVar r_vkStagingReadBufferBlockSize("r_vkStagingReadBufferBlockSize", "16", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: staging read buffer block size(Mb)" VKCVAR_MEMORY_RANGE);
idCVar r_vkUniformBufferBlockSize("r_vkUniformBufferBlockSize", "64", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: uniform buffer block size(Mb)" VKCVAR_MEMORY_RANGE);
idCVar r_vkVertexBufferBlockSize("r_vkVertexBufferBlockSize", "64", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: vertex buffer block size(Mb)" VKCVAR_MEMORY_RANGE);
idCVar r_vkIndexBufferBlockSize("r_vkIndexBufferBlockSize", "16", CVAR_INTEGER | CVAR_RENDERER | CVAR_ARCHIVE, "[Vulkan]: index buffer block size(Mb)" VKCVAR_MEMORY_RANGE);
#endif

void R_VK_CheckPortableExtensions(void)
{
	static char renderer_string[64];
	static char vendor_string[64];
	static char version_string[64];
	static idStr extensions;

	idStr::snPrintf(renderer_string, sizeof(renderer_string), "%s", vk_context.physicalDevice.properties.deviceName);
	idStr::snPrintf(vendor_string, sizeof(vendor_string), "0x%X", vk_context.physicalDevice.properties.vendorID);
	idStr::snPrintf(version_string, sizeof(version_string), "%d.%d.%d", VK_API_VERSION_MAJOR(vk_context.physicalDevice.properties.apiVersion), VK_API_VERSION_MINOR(vk_context.physicalDevice.properties.apiVersion), VK_API_VERSION_PATCH(vk_context.physicalDevice.properties.apiVersion));
	extensions.Clear();
	for (int i = 0; i < vk_context.physicalDevice.numExtensions; i++)
	{
		extensions.Append(vk_context.physicalDevice.extensions[i]);
		if (i < vk_context.physicalDevice.numExtensions - 1)
			extensions.Append(" ");
	}

	glConfig.renderer_string = renderer_string;
	glConfig.vendor_string = vendor_string;
	glConfig.version_string = version_string;
	glConfig.extensions_string = extensions.c_str();
	glConfig.shading_language_version_string = "GLSL 450";
	glConfig.glVersion = vk_context.physicalDevice.properties.apiVersion;

	glConfig.multitextureAvailable = true;
	glConfig.maxTextureUnits = vk_context.physicalDevice.properties.limits.maxPerStageDescriptorSampledImages;
	if (glConfig.maxTextureUnits > MAX_MULTITEXTURE_UNITS) {
		glConfig.maxTextureUnits = MAX_MULTITEXTURE_UNITS;
	}
	if (glConfig.maxTextureUnits < 2) {
		glConfig.multitextureAvailable = false;	// shouldn't ever happen
	}
	glConfig.maxTextureCoords = vk_context.physicalDevice.properties.limits.maxImageDimension2D;
	glConfig.maxTextureImageUnits = vk_context.physicalDevice.properties.limits.maxPerStageDescriptorSampledImages;

	glConfig.textureEnvCombineAvailable = false;
	glConfig.cubeMapAvailable = true;
	glConfig.envDot3Available = false;
	glConfig.textureEnvAddAvailable = false;
	glConfig.textureNonPowerOfTwoAvailable = true;

	glConfig.textureCompressionAvailable = vk_context.physicalDevice.features.textureCompressionBC;
	glConfig.maxTextureAnisotropy = vk_context.physicalDevice.properties.limits.maxSamplerAnisotropy;
	glConfig.anisotropicAvailable = vk_context.physicalDevice.properties.limits.maxSamplerAnisotropy > 1.0f;

	glConfig.anisotropicAvailable = false; // VK:TODO
	glConfig.textureLODBiasAvailable = true;

	glConfig.sharedTexturePaletteAvailable = false;
	glConfig.texture3DAvailable = true;

	// EXT_stencil_wrap
	tr.stencilIncr = GL_INCR_WRAP;
	tr.stencilDecr = GL_DECR_WRAP;

	glConfig.ARBVertexBufferObjectAvailable = true;
	glConfig.ARBVertexProgramAvailable = false;
	glConfig.ARBFragmentProgramAvailable = false;

	glConfig.depthBoundsTestAvailable = false; // vk_context.physicalDeviceFeatures.depthBounds;
	//qglDepthBoundsEXT = NULL;

	glConfig.GLSLAvailable = true;
	glConfig.framebufferObjectAvailable = true;
	glConfig.maxColorAttachments = vk_context.physicalDevice.properties.limits.maxColorAttachments;
	glConfig.maxRenderbufferSize = idMath::Min(vk_context.physicalDevice.properties.limits.maxFramebufferWidth, vk_context.physicalDevice.properties.limits.maxFramebufferHeight);

	glConfig.depthTextureAvailable = true;
	glConfig.depthTextureCubeMapAvailable = true;
	glConfig.depth24Available = true;
	glConfig.gl_FragDepthAvailable = true;

	glConfig.debugOutput = VK_IsInstanceExtensionSupported(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	glConfig.syncAvailable = true;

	glConfig.isVulkan = true;
}

void R_VK_ShowContext(const idCmdArgs &args)
{
	R_VK_PrintContext();
}

void R_VK_AddCommands()
{
	cmdSystem->AddCommand("vk_listSamplers", R_VK_ListSampler, CMD_FL_RENDERER, "List sampler pool");
	cmdSystem->AddCommand("vk_listPipelines", R_VK_ListPipeline, CMD_FL_RENDERER, "List pipeline pool");
	cmdSystem->AddCommand("vk_listBuffers", R_VK_ListBuffer, CMD_FL_RENDERER, "List buffer state");
	cmdSystem->AddCommand("vk_showContext", R_VK_ShowContext, CMD_FL_RENDERER, "Show context");
}

void R_VK_CheckCvars()
{
	if (r_vkDebugMessageUtils.IsModified())
	{
		if (r_vkEnableValidationLayer.GetBool())
			R_VK_SetupDebugUtilsMessenger(r_vkDebugMessageUtils.GetInteger());
		r_vkDebugMessageUtils.ClearModified();
	}
}
