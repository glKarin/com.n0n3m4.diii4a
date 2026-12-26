#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"

#ifdef __ANDROID__
#else
#include <windows.h>
#endif

#define VKCONTEXT_ALLOCATOR vk_context.allocator

#define VKSWAPCHAIN_DEPTHSTENCIL_FORMAT VK_FORMAT_D24_UNORM_S8_UINT

#define IDVK_QUEUE_SUBMIT_SIZE 3

#if IDVK_CONTAINER_SIZE_CONFIG

#define IDVK_PILELINE_INIT_SIZE ( r_vkContextPipelineSize.GetInteger() )
#define IDVK_PIPELINE_GRANULARITY ( r_vkContextPipelineGranularity.GetInteger() )
#define IDVK_PIPELINE_LAYOUT_INIT_SIZE ( r_vkContextPipelineLayoutSize.GetInteger() )
#define IDVK_PIPELINE_LAYOUT_GRANULARITY ( r_vkContextPipelineLayoutGranularity.GetInteger() )
#define IDVK_SHADER_INIT_SIZE ( r_vkContextShaderSize.GetInteger() )
#define IDVK_SHADER_GRANULARITY ( r_vkContextShaderGranularity.GetInteger() )
#define IDVK_SAMPLER_INIT_SIZE ( r_vkContextSamplerSize.GetInteger() )
#define IDVK_SAMPLER_GRANULARITY ( r_vkContextSamplerGranularity.GetInteger() )
#define IDVK_IMAGEVIEW_INIT_SIZE ( r_vkContextImageViewSize.GetInteger() )
#define IDVK_IMAGEVIEW_GRANULARITY ( r_vkContextImageViewGranularity.GetInteger() )
#define IDVK_IMAGE_INIT_SIZE ( r_vkContextImageSize.GetInteger() )
#define IDVK_IMAGE_GRANULARITY ( r_vkContextImageGranularity.GetInteger() )
#define IDVK_BUFFER_INIT_SIZE ( r_vkContextBufferSize.GetInteger() )
#define IDVK_BUFFER_GRANULARITY ( r_vkContextBufferGranularity.GetInteger() )
#define IDVK_COMMANDPOOL_INIT_SIZE 1
#define IDVK_COMMANDPOOL_GRANULARITY 1
#define IDVK_FENCE_INIT_SIZE 2
#define IDVK_FENCE_GRANULARITY 2
#define IDVK_RENDERPASS_INIT_SIZE 1
#define IDVK_RENDERPASS_GRANULARITY 1
#define IDVK_QUERYPOOL_INIT_SIZE 1
#define IDVK_QUERYPOOL_GRANULARITY 1
#define IDVK_DESCRIPTORPOOL_INIT_SIZE 1
#define IDVK_DESCRIPTORPOOL_GRANULARITY 1
#define IDVK_FRAMEBUFFER_INIT_SIZE 1
#define IDVK_FRAMEBUFFER_GRANULARITY 1

#else

#define IDVK_PILELINE_INIT_SIZE 64
#define IDVK_PIPELINE_GRANULARITY 64
#define IDVK_PIPELINE_LAYOUT_INIT_SIZE 64
#define IDVK_PIPELINE_LAYOUT_GRANULARITY 64
#define IDVK_DESCRIPTOR_POOL_SIZE_UBO (IDVK_MAX_DESCRIPTOR_POOL_SETS * 2) // vertex shader + fragment shader
#define IDVK_DESCRIPTOR_POOL_SIZE_SAMPLER (IDVK_MAX_DESCRIPTOR_POOL_SETS * 8) // max texture units in fragment shader
#define IDVK_SHADER_INIT_SIZE 128
#define IDVK_SHADER_GRANULARITY 128
#define IDVK_SAMPLER_INIT_SIZE 128
#define IDVK_SAMPLER_GRANULARITY 128
#define IDVK_IMAGEVIEW_INIT_SIZE 6
#define IDVK_IMAGEVIEW_GRANULARITY 6
#define IDVK_IMAGE_INIT_SIZE 2048
#define IDVK_IMAGE_GRANULARITY 2048
#define IDVK_BUFFER_INIT_SIZE 2048
#define IDVK_BUFFER_GRANULARITY 2048
#define IDVK_COMMANDPOOL_INIT_SIZE 1
#define IDVK_COMMANDPOOL_GRANULARITY 1
#define IDVK_FENCE_INIT_SIZE 2
#define IDVK_FENCE_GRANULARITY 1
#define IDVK_RENDERPASS_INIT_SIZE 1
#define IDVK_RENDERPASS_GRANULARITY 1
#define IDVK_RENDERPASS_INIT_SIZE 1
#define IDVK_RENDERPASS_GRANULARITY 1
#define IDVK_QUERYPOOL_INIT_SIZE 1
#define IDVK_QUERYPOOL_GRANULARITY 1
#define IDVK_DESCRIPTORPOOL_INIT_SIZE 1
#define IDVK_DESCRIPTORPOOL_GRANULARITY 1

#endif

//#define loadFramebuffers framebuffers

#define currentSwapchainMSAAImage swapchain.framebuffers[vk_context.swapchain.imageIndex].msaaImage
#define currentSwapchainMSAADepthStencilImage swapchain.framebuffers[vk_context.swapchain.imageIndex].msaaDepthStencilImage

#define currentFrameImageAvailableSemaphore imageAvailableSemaphores[vk_context.frameIndex] // 使用当前飞行帧索引访问
#define currentFrameRenderFinishedSemaphore renderFinishedSemaphores[vk_context.swapchain.imageIndex] // 使用当前交换链图像索引访问
#define currentFrameInFlightFence inFlightFences[vk_context.frameIndex]
#define currentDescriptorPool descriptorPools[vk_context.frameIndex]
//#define currentStaticDescriptorPool staticDescriptorPools[vk_context.frameIndex]

#define IDVK_CHECK_RENDERPASS_IDLE() VKASSERT(!vk_context.inRenderPass)

#define ASSERT_VKCONTEXT_INITIALIZED VKASSERT(vk_context.initialized);
#define ASSERT_VKCONTEXT_NOT_INITIALIZED VKASSERT(!vk_context.initialized);

#define CHECK_VKCONTEXT_NOT_INITIALIZED(...) \
    if(vk_context.initialized) { \
        Sys_Printf("[Vulkan] Vulkan context has initialized\n"); \
        return __VA_ARGS__; \
    }

#ifdef snprintf
#undef snprintf
#endif

#define VKMSAA_ENABLED (vk_context.multiSample > 1)
#define VKMSAA_DISABLED (vk_context.multiSample <= 1)

#ifdef _WIN32
typedef HWND WindowHandle_t;
#else
typedef void * WindowHandle_t;
#endif

typedef enum VKPhysicalDeviceScore_s
{
	PDS_INVALID = -1,
	PDS_BASE = 0,
	PDS_GRAPHICS_QUEUE = 1000000000,
	PDS_REQUIRED_EXTERNSIONS = 100000000,
	PDS_EXTRAS_EXTERNSIONS = 1000000,
	PDS_GPU_EXT = 90000000,
	PDS_GPU_INT = 80000000,
	PDS_GPU_VIR = 70000000,
	PDS_GPU_CPU = 60000000,
	PDS_GPU_OTHER = 50000000,
	PDS_MEMORY = 1,
	PDS_REQUIRED = PDS_GRAPHICS_QUEUE + PDS_REQUIRED_EXTERNSIONS,
} VKPhysicalDeviceScore_t;

static VKInitParm_t vk_initParms;

VKContext_t vk_context;

#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
static void VMA_CreatrAlloctor()
{
    VmaAllocatorCreateInfo allocatorInfo;
	VKZERO(allocatorInfo);
    allocatorInfo.physicalDevice = vk_context.physicalDevice.physicalDevice;
    allocatorInfo.device = vk_context.device;
#if VMA_NEW
    allocatorInfo.instance = vk_context.instance.instance;
    //allocatorInfo.vulkanApiVersion = vk_context.physicalDeviceProperties.apiVersion;
#endif

    vmaCreateAllocator(&allocatorInfo, &vk_context.vmaAllocator);
}

static void VMA_DestroyAllocator()
{
    vmaDestroyAllocator(vk_context.vmaAllocator);
}
#endif

/**
 * 加载全部Vulkan函数符号地址
 */
void VK_PreInit()
{
	volkInitialize();

    if(!vkCreateInstance)
    {
        Sys_Error("[Vulkan] Can't load Vulkan symbols by Volk");
    }
}

/**
 * 枚举Vulkan实例的扩展
 * @return 扩展数量
 */
static int VK_EnumerateInstanceExtensions()
{
    uint32_t num;
    VkExtensionProperties *props;

    VkResult result = vkEnumerateInstanceExtensionProperties(NULL, &num, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vkEnumerateInstanceExtensionProperties");
    Sys_Printf("Enumerate Vulkan extensions: %d\n", num);

    vk_context.instance.numExtensions = (int)num;
    if(num > 0)
    {
        VKARRAY_ALLOC2(VkExtensionProperties, props, num);
        vkEnumerateInstanceExtensionProperties(NULL, &num, props);
        VKARRAY_ALLOC2(char *, vk_context.instance.extensions, vk_context.instance.numExtensions);
        for (uint32_t i = 0; i < num; i++) {
            VkExtensionProperties *prop = props + i;
            vk_context.instance.extensions[i] = VKSTRDUP(prop->extensionName);
            Sys_Printf("%3u: %s(%x)\n", i + 1, prop->extensionName, prop->specVersion);
        }
        VKFREE(props);
    }

    return (int)num;
}

/**
 * 枚举物理设备的验证层
 * @param pd 物理设备
 * @param ret 返回验证层名称列表
 * @return 验证层数量
 */
static int VK_EnumeratePhysicalDeviceValidationLayers(VkPhysicalDevice pd, char ***ret)
{
    uint32_t num;
    VkLayerProperties *supportValidationLayers;

    VkResult result = vkEnumerateDeviceLayerProperties(pd, &num, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vkEnumerateDeviceLayerProperties");
    Sys_Printf("Enumerate Vulkan device validation layers: %d\n", num);

    if(num == 0)
        return 0;

    if(ret)
    {
        VKARRAY_ALLOC2(VkLayerProperties, supportValidationLayers, num);
        vkEnumerateDeviceLayerProperties(pd, &num, supportValidationLayers);
        VKARRAY_ALLOC2(char *, *ret, num);
        for (uint32_t i = 0; i < num; i++) {
            VkLayerProperties *layer = supportValidationLayers + i;
            (*ret)[i] = VKSTRDUP(layer->layerName);
            Sys_Printf("%3u: %s: %s\n", i + 1, layer->layerName, layer->description);
        }
        VKFREE(supportValidationLayers);
    }

    return (int)num;
}

/**
 * 枚举物理设备的扩展
 * @param pd 物理设备
 * @param ret 返回扩展的名称列表
 * @return 扩展数量
 */
static int VK_EnumeratePhysicalDeviceExtensions(VkPhysicalDevice pd, char ***ret)
{
    uint32_t num;
    VkExtensionProperties *supportExtensions;

    VkResult result = vkEnumerateDeviceExtensionProperties(pd, NULL, &num, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vkEnumerateDeviceExtensionProperties");
    Sys_Printf("Enumerate Vulkan device extensions: %d\n", num);

    if(num == 0)
        return 0;

    if(ret)
    {
        VKARRAY_ALLOC2(VkExtensionProperties, supportExtensions, num);
        vkEnumerateDeviceExtensionProperties(pd, NULL, &num, supportExtensions);
        VKARRAY_ALLOC2(char *, *ret, num);
        for (uint32_t i = 0; i < num; i++) {
            VkExtensionProperties *extension = supportExtensions + i;
            (*ret)[i] = VKSTRDUP(extension->extensionName);
            Sys_Printf("%3u: %s(%u)\n", i, extension->extensionName, extension->specVersion);
        }
        VKFREE(supportExtensions);
    }

    return (int)num;
}

/**
 * 获取物理设备的队列族
 * @param pd 物理设备
 * @param ret 返回队列族索引数组
 * @return 队列族数量
 */
static int VK_EnumeratePhysicalQueueFamilyProperties(VkPhysicalDevice pd, VkQueueFamilyProperties **ret)
{
	uint32_t num;
	VkQueueFamilyProperties *queueFamilyProperties;

	vkGetPhysicalDeviceQueueFamilyProperties(pd, &num, NULL);
	Sys_Printf("Enumerate Vulkan physics device queue family: %d\n", num);

	if(num == 0)
		return 0;

	VKARRAY_ALLOC2(VkQueueFamilyProperties, queueFamilyProperties, num);
	vkGetPhysicalDeviceQueueFamilyProperties(pd, &num, queueFamilyProperties);
	for (uint32_t i = 0; i < num; i++) {
		VkQueueFamilyProperties *queueFamily = queueFamilyProperties + i;
		Sys_Printf("%2u: queue count=%d, flags=%s\n", i + 1, queueFamily->queueCount, VK_BitToName_VkQueueFlagBits(queueFamily->queueFlags));
	}

	*ret = queueFamilyProperties;

	return (int)num;
}

/**
 * 获取物理设备属性和特性
 * @param physicalDevice 物理设备
 */
static void VK_GetPhysicalDeviceInfo(VKPhysicalDevice_t *physicalDevice)
{
    vkGetPhysicalDeviceProperties(physicalDevice->physicalDevice, &physicalDevice->properties);
    vkGetPhysicalDeviceFeatures(physicalDevice->physicalDevice, &physicalDevice->features);

    Sys_Printf("Physics device properties: Api version=%d.%d.%d, Driver version=%x, Vendor ID=%x, Device ID=%x, Device type=%s, Device name=%s\n",
            VK_VERSION_MAJOR(physicalDevice->properties.apiVersion), VK_VERSION_MINOR(physicalDevice->properties.apiVersion), VK_VERSION_PATCH(physicalDevice->properties.apiVersion),
            physicalDevice->properties.driverVersion,
            physicalDevice->properties.vendorID,
            physicalDevice->properties.deviceID,
            VK_EnumToName_VkPhysicalDeviceType(physicalDevice->properties.deviceType),
            physicalDevice->properties.deviceName
            );

#define SUPPORT_BOOL(x, name) Sys_Printf(name "......%s\n", physicalDevice->features.x ? "support" : "missing");
    Sys_Printf("Check features: \n");
    SUPPORT_BOOL(depthBounds, "Depth bounds");
    SUPPORT_BOOL(textureCompressionETC2, "ETC2 compression texture");
    SUPPORT_BOOL(textureCompressionBC, "BC compression texture");
    SUPPORT_BOOL(tessellationShader, "Tessellation shader");
    SUPPORT_BOOL(samplerAnisotropy, "Anisotropy sampler");
    SUPPORT_BOOL(geometryShader, "Geometry shader");
    SUPPORT_BOOL(tessellationShader, "Tessellation shader");

    Sys_Printf("\n");
    Sys_Printf("Check shader features: \n");
    SUPPORT_BOOL(shaderClipDistance, "Clip distance");
    SUPPORT_BOOL(shaderCullDistance, "Cull distance");
    SUPPORT_BOOL(shaderFloat64, "64bit-float");
#undef SUPPORT_BOOL

#define SUPPORT_LIMIT(x, name, fmt) Sys_Printf(name " = " fmt "\n", physicalDevice->properties.limits.x);
#define SUPPORT_LIMIT_T(x, name, fmt, T) Sys_Printf(name " = " fmt "\n", (T)physicalDevice->properties.limits.x);
    Sys_Printf("\n");
    Sys_Printf("Check limits: \n");
    SUPPORT_LIMIT(maxImageDimension2D, "Maximum 2D image dimension", "%u");
    SUPPORT_LIMIT(maxImageDimension3D, "Maximum 3D image dimension", "%u");
    SUPPORT_LIMIT(maxImageDimensionCube, "Maximum cube image dimension", "%u");
    SUPPORT_LIMIT(maxImageArrayLayers, "Maximum image array layers", "%u");
    SUPPORT_LIMIT(maxMemoryAllocationCount, "Maximum memory allocation count", "%u");
    SUPPORT_LIMIT(maxSamplerAllocationCount, "Maximum sampler allocation count", "%u");
    SUPPORT_LIMIT(maxBoundDescriptorSets, "Maximum bound descriptor sets", "%u");
    SUPPORT_LIMIT(maxColorAttachments, "Maximum color attachments", "%u");
    SUPPORT_LIMIT(maxSamplerAnisotropy, "Maximum sampler anisotropy", "%f");
    SUPPORT_LIMIT(minMemoryMapAlignment, "Minimum memory alignment", "%zu");
    SUPPORT_LIMIT_T(minTexelBufferOffsetAlignment, "Minimum texel buffer offset alignment", "%llu", unsigned long long);
    SUPPORT_LIMIT_T(minUniformBufferOffsetAlignment, "Minimum uniform buffer offset alignment", "%llu", unsigned long long);
    SUPPORT_LIMIT_T(minStorageBufferOffsetAlignment, "Minimum storage buffer offset alignment", "%llu", unsigned long long);
    SUPPORT_LIMIT_T(optimalBufferCopyOffsetAlignment, "Optimal buffer copy offset alignment", "%llu", unsigned long long);
    SUPPORT_LIMIT_T(optimalBufferCopyRowPitchAlignment, "Optimal buffer copy row pitch alignment", "%llu", unsigned long long);
#undef SUPPORT_LIMIT
#undef SUPPORT_LIMIT_T
    Sys_Printf("Maximum framebuffer size = %u x %u x %u\n", physicalDevice->properties.limits.maxFramebufferWidth, physicalDevice->properties.limits.maxFramebufferHeight, physicalDevice->properties.limits.maxFramebufferLayers);
    Sys_Printf("Point size range = %f - %f, granularity = %f\n", physicalDevice->properties.limits.pointSizeRange[0], physicalDevice->properties.limits.pointSizeRange[1], physicalDevice->properties.limits.pointSizeGranularity);
    Sys_Printf("Line width range = %f - %f, granularity = %f\n", physicalDevice->properties.limits.lineWidthRange[0], physicalDevice->properties.limits.lineWidthRange[1], physicalDevice->properties.limits.lineWidthGranularity);
    Sys_Printf("Color sample counts = %s\n", VK_BitToName_VkSampleCountFlagBits(physicalDevice->properties.limits.framebufferColorSampleCounts));
    Sys_Printf("Depth sample counts = %s\n", VK_BitToName_VkSampleCountFlagBits(physicalDevice->properties.limits.framebufferDepthSampleCounts));
    Sys_Printf("Stencil sample counts = %s\n", VK_BitToName_VkSampleCountFlagBits(physicalDevice->properties.limits.framebufferStencilSampleCounts));

    vkGetPhysicalDeviceMemoryProperties(physicalDevice->physicalDevice, &physicalDevice->memoryProperties);
    Sys_Printf("Check memory features: %u\n", physicalDevice->memoryProperties.memoryTypeCount);
    for (uint32_t i = 0; i < physicalDevice->memoryProperties.memoryTypeCount; i++) {
        Sys_Printf("%2u: %s, %llu, %s\n", i, VK_BitToName_VkMemoryPropertyFlagBits(physicalDevice->memoryProperties.memoryTypes[i].propertyFlags), (unsigned long long)physicalDevice->memoryProperties.memoryHeaps[physicalDevice->memoryProperties.memoryTypes[i].heapIndex].size, VK_BitToName_VkMemoryHeapFlagBits(physicalDevice->memoryProperties.memoryHeaps[physicalDevice->memoryProperties.memoryTypes[i].heapIndex].flags));
    }

	physicalDevice->numExtensions = VK_EnumeratePhysicalDeviceExtensions(physicalDevice->physicalDevice, &physicalDevice->extensions);
	physicalDevice->numValidationLayers = VK_EnumeratePhysicalDeviceValidationLayers(physicalDevice->physicalDevice, &physicalDevice->validationLayers);
	physicalDevice->numQueueFamilyProperties = VK_EnumeratePhysicalQueueFamilyProperties(physicalDevice->physicalDevice, &physicalDevice->queueFamilyProperties);
}

/**
 * 枚举Vulkan实例的物理设备
 * @return 物理设备数量
 */
static int VK_EnumeratePhysicalDevices()
{
    uint32_t num;
    VkResult result = vkEnumeratePhysicalDevices(vk_context.instance.instance, &num, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vkEnumeratePhysicalDevices");
    Sys_Printf("Enumerate Vulkan physical devices: %d\n", num);

    vk_context.numPhysicalDevices = (int)num;
    if(num > 0)
    {
        VKARRAY_ALLOC2(VKPhysicalDevice_t, vk_context.physicalDevices, vk_context.numPhysicalDevices);
    	VkPhysicalDevice *pds = (VkPhysicalDevice *)malloc(sizeof(*pds) * num);
        vkEnumeratePhysicalDevices(vk_context.instance.instance, &num, pds);
        for (uint32_t i = 0; i < num; i++) {
        	vk_context.physicalDevices[i].physicalDevice = pds[i];
            Sys_Printf("%2u: %p\n", i + 1, pds[i]);
            VK_GetPhysicalDeviceInfo(&vk_context.physicalDevices[i]);
        }
    	free(pds);
    }

    return (int)num;
}

/**
 * 枚举Vulkan实例的验证层
 * @return 验证层数量
 */
static int VK_EnumerateInstanceValidationLayers()
{
    uint32_t num;
    VkLayerProperties *supportValidationLayers;

    VkResult result = vkEnumerateInstanceLayerProperties(&num, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vkEnumerateInstanceLayerProperties");
    Sys_Printf("Enumerate Vulkan validation layers: %d\n", num);

    vk_context.instance.numValidationLayers = (int)num;
    if(num > 0)
    {
        VKARRAY_ALLOC2(VkLayerProperties, supportValidationLayers, num);
        vkEnumerateInstanceLayerProperties(&num, supportValidationLayers);
        VKARRAY_ALLOC2(char *, vk_context.instance.validationLayers, vk_context.instance.numValidationLayers);
        for (uint32_t i = 0; i < num; i++) {
            VkLayerProperties *layer = supportValidationLayers + i;
            vk_context.instance.validationLayers[i] = VKSTRDUP(layer->layerName);
            Sys_Printf("%3u: %s - %s\n", i + 1, layer->layerName, layer->description);
        }
        VKFREE(supportValidationLayers);
    }

    return (int)num;
}

/**
 * 是否支持验证层
 */
bool VK_CheckValidationLayerSupported(const char *name)
{
    if (!vk_context.instance.numValidationLayers)
        return false;

    for (int i = 0; i < vk_context.instance.numValidationLayers; i++)
    {
        if (strcmp(vk_context.instance.validationLayers[i], name) == 0)
            return true;
    }
    return false;
}

static int VK_EnableValidationLayers(char *total[], int length, const char ***ret)
{
    if (length <= 0)
        return 0;

    const char *EnabledValidationLayers[] = {
        "VK_LAYER_KHRONOS_validation",
        "VK_LAYER_LUNARG_crash_diagnostic",
        "VK_LAYER_LUNARG_monitor",
    };
    int usedValidationLayerCount = 0;
    const char **usedValidationLayers = NULL;

#define USING_VALIDATION_LAYER(x) \
        if (!usedValidationLayers) \
            VKARRAY_ALLOC2(const char *, usedValidationLayers, length); \
        usedValidationLayers[usedValidationLayerCount++] = x;

    for (int i = 0; i < length; i++)
    {
        for (int m = 0; m < COUNT_OF(EnabledValidationLayers); m++)
        {
            if (idStr::Icmp(total[i], EnabledValidationLayers[m]) == 0)
            {
                USING_VALIDATION_LAYER(EnabledValidationLayers[m]);
                break;
            }
        }
    }
#undef USING_VALIDATION_LAYER

    if (usedValidationLayerCount > 0)
        *ret = usedValidationLayers;

    return usedValidationLayerCount;
}

/**
 * 创建Vulkan实例
 */
static void VK_CreateInstance()
{
    VkResult result;
    uint32_t apiVersion;

    result = vkEnumerateInstanceVersion(&apiVersion);
    HANDLE_VK_ERROR_EXIT(result, "vkEnumerateInstanceVersion");

    Sys_Printf("Enumerate Vulkan instance version: %d.%d.%d\n", VK_VERSION_MAJOR(apiVersion), VK_VERSION_MINOR(apiVersion), VK_VERSION_PATCH(apiVersion));

    VkApplicationInfo applicationInfo;
    VKZERO(applicationInfo);
    applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    applicationInfo.pEngineName = "idTech4A++"; // 引擎名称
    applicationInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0); // 引擎版本
    applicationInfo.pApplicationName = GAME_NAME; // 程序名称
    applicationInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0); // 程序版本
    applicationInfo.apiVersion = apiVersion; // Vulkan API版本

    const char **usedValidationLayers = NULL;
    int usedValidationLayerCount = 0;
    if (vk_initParms.enableValidationLayer)
        usedValidationLayerCount = VK_EnableValidationLayers(vk_context.instance.validationLayers, vk_context.instance.numValidationLayers, &usedValidationLayers);

    VkInstanceCreateInfo instanceCreateInfo;
    VKZERO(instanceCreateInfo);
    instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceCreateInfo.pApplicationInfo = &applicationInfo; // 应用信息
	instanceCreateInfo.ppEnabledLayerNames = usedValidationLayers; // 启用的验证层数组
	instanceCreateInfo.enabledLayerCount = usedValidationLayerCount; // 启用的验证层数量
    instanceCreateInfo.ppEnabledExtensionNames = vk_context.instance.extensions; // 启用的扩展数据
    instanceCreateInfo.enabledExtensionCount = vk_context.instance.numExtensions; // 启用的扩展数量

    result = vkCreateInstance(&instanceCreateInfo, VKCONTEXT_ALLOCATOR, &vk_context.instance.instance);
    VKFREE(usedValidationLayers);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateInstance");

    //Sys_Printf("vkInstance: %p\n", vk_context.instance);

	// new Volk
	volkLoadInstance(vk_context.instance.instance);
}

void VK_SetInitWindowNativeID(void *window)
{
#if !defined(__ANDROID__)
    CHECK_VKCONTEXT_NOT_INITIALIZED();
#endif
    vk_initParms.nativeWindow = window;
}

void VK_SetInitParm(const VKInitParm_t *parm)
{
    CHECK_VKCONTEXT_NOT_INITIALIZED();
    vk_initParms = *parm;
}

/**
 * 创建渲染图层
 * @param window 本地窗口对象
 */
static void VK_CreateSurface(void *window)
{
    VkResult result;

#ifdef _WIN32
    VkWin32SurfaceCreateInfoKHR surfaceCreateInfo;
    VKZERO(surfaceCreateInfo);
    surfaceCreateInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    surfaceCreateInfo.hwnd = (WindowHandle_t)window;
    surfaceCreateInfo.hinstance = GetModuleHandle(NULL);

    result = vkCreateWin32SurfaceKHR(vk_context.instance.instance, &surfaceCreateInfo, VKCONTEXT_ALLOCATOR, &vk_context.surface);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateWin32SurfaceKHR");
#else
    VkAndroidSurfaceCreateInfoKHR surfaceCreateInfo;
    VKZERO(surfaceCreateInfo);
	surfaceCreateInfo.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
	surfaceCreateInfo.pNext = NULL;
	surfaceCreateInfo.flags = 0;
	surfaceCreateInfo.window = (ANativeWindow *)window; // pointer of ANativeWindow
	
	result = vkCreateAndroidSurfaceKHR(vk_context.instance.instance, &surfaceCreateInfo, VKCONTEXT_ALLOCATOR, &vk_context.surface);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateAndroidSurfaceKHR");
#endif
}

/**
 * 获取物理设备的队列族
 * @param pd 物理设备
 * @param ret 返回队列族索引数组
 * @return 队列族数量
 */
static int VK_SelectPhysicalQueueFamily(const VKPhysicalDevice_t *pd, uint32_t **ret)
{
    if(pd->numQueueFamilyProperties == 0)
        return 0;

    int res = 0;
    for (int i = 0; i < pd->numQueueFamilyProperties; i++) {
        VkQueueFamilyProperties *queueFamily = pd->queueFamilyProperties + i;
        if(queueFamily->queueCount > 0 && queueFamily->queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_TRANSFER_BIT))
        {
            res++;
        }
    }

    if(!res)
        return 0;

    if(ret)
    {
        VKARRAY_ALLOC2(uint32_t, *ret, res);
        uint32_t *ptr = *ret;
        for (int i = 0; i < pd->numQueueFamilyProperties; i++) {
            VkQueueFamilyProperties *queueFamily = pd->queueFamilyProperties + i;
            if(queueFamily->queueCount > 0 && queueFamily->queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_TRANSFER_BIT))
            {
                *ptr = i;
                ptr++;
            }
        }
    }

    return res;
}

/**
 * 获取物理设备图形队列族索引
 * @param pd 物理设备
 * @return 队列族索引
 */
static int VK_FindPhysicalDeviceGraphicsQueueFamilyIndex(const VKPhysicalDevice_t *pd, int includeMask, int excludeMask)
{
    if(pd->numQueueFamilyProperties == 0)
        return -1;

    int res = -2;
    for (int i = 0; i < pd->numQueueFamilyProperties; i++) {
        VkQueueFamilyProperties *queueFamily = pd->queueFamilyProperties + i;
        if(queueFamily->queueCount > 0 && (queueFamily->queueFlags & includeMask) == includeMask && (queueFamily->queueFlags & excludeMask) == 0)
        {
            res = (int)i;
            break;
        }
    }

    return res;
}

/**
 * 检查物理设备是否支持
 * @param pd 物理设备
 * @return bool
 */
static int VK_CheckPhysicalDevice(const VKPhysicalDevice_t *pd, int index)
{
    int ret = PDS_BASE;

    const char *requireExtensions[] = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    };

    if(pd->numExtensions > 0)
	{
		const int count = COUNT_OF(requireExtensions);
		bool hasExt = false;
		for (int i = 0; i < pd->numExtensions; i++) {
			int res = 0;
			for (int m = 0; m < count; m++) {
				if(!strcmp(pd->extensions[i], requireExtensions[m]))
					res++;
			}
			if(res == count)
			{
				hasExt = true;
				ret += PDS_REQUIRED_EXTERNSIONS;
				break;
			}
		}

		if(hasExt)
		{
			int num = VK_SelectPhysicalQueueFamily(pd, NULL);
			if(num > 0)
			{
				ret += PDS_GRAPHICS_QUEUE;
			}
			else
				ret = PDS_INVALID;
		}
		else
			ret = PDS_INVALID;

		if(ret >= 0)
		{
			switch(pd->properties.deviceType)
			{
				case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
					ret += PDS_GPU_EXT;
					break;
				case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
					ret += PDS_GPU_INT;
					break;
				case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
					ret += PDS_GPU_VIR;
					break;
				case VK_PHYSICAL_DEVICE_TYPE_CPU:
					ret += PDS_GPU_CPU;
					break;
				case VK_PHYSICAL_DEVICE_TYPE_OTHER:
					//default:
					ret += PDS_GPU_OTHER;
					break;
			}

			VkDeviceSize memorySize = 0;
			for (uint32_t i = 0; i < pd->memoryProperties.memoryHeapCount; i++) {
				if(pd->memoryProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
					memorySize += pd->memoryProperties.memoryHeaps[i].size;
			}

			ret += memorySize / (VkDeviceSize)(1024 * 1024) * PDS_MEMORY;
		}
	}
	else
    {
        //Sys_Printf("Missing Vulkan device extensions!\n");
        ret = PDS_INVALID;
    }

	Sys_Printf("Physics device %d %s: %d\n", index, pd->properties.deviceName, ret);
    return ret;
}

static bool VK_IsSupportDynamicRendering()
{
	VkPhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeature;
	VKZERO(dynamicRenderingFeature);
	dynamicRenderingFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
    VkPhysicalDeviceFeatures2 physicalDeviceFeatures2;
	VKZERO(physicalDeviceFeatures2);
	physicalDeviceFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	physicalDeviceFeatures2.pNext = &dynamicRenderingFeature;
	vkGetPhysicalDeviceFeatures2(vk_context.physicalDevice.physicalDevice, &physicalDeviceFeatures2);
    Sys_Printf("Dynamic renderering: %s\n", dynamicRenderingFeature.dynamicRendering ? "support" : "missing");
	
	return dynamicRenderingFeature.dynamicRendering;
}

static VkSampleCountFlagBits VK_GetSupportSampleCount(int count)
{
    Sys_Printf("Require sample count: %d\n", count);

    if (count <= 1)
        return VK_SAMPLE_COUNT_1_BIT;

    VkSampleCountFlags flags = vk_context.physicalDevice.properties.limits.framebufferColorSampleCounts & vk_context.physicalDevice.properties.limits.framebufferDepthSampleCounts;
#if 0
    flags &= vk_context.physicalDevice.properties.limits.framebufferStencilSampleCounts;
#endif

    VkSampleCountFlagBits res = VK_SAMPLE_COUNT_1_BIT;
    count = count / 2 * 2;
    for (int i = count; i > 0; i /= 2)
    {
        if (flags & i)
        {
            res = (VkSampleCountFlagBits)i;
            break;
        }
    }
    Sys_Printf("Choose sample count: %s\n", VK_BitToName_VkSampleCountFlagBits(res));
    return res;
}

/**
 * 选择物理设备
 */
static void VK_ChoosePhysicalDevice()
{
	int index = -1;
	int score = -1;
    for (int i = 0; i < vk_context.numPhysicalDevices; i++) {
        int ps = VK_CheckPhysicalDevice(&vk_context.physicalDevices[i], i);

		if(ps < PDS_REQUIRED)
			continue;

		if(ps > score)
		{
			score = ps;
			index = i;
		}
    }

	if(vk_initParms.physicalDevice >= 0 && vk_initParms.physicalDevice < vk_context.numPhysicalDevices)
	{
		index = vk_initParms.physicalDevice;
		Sys_Printf("Force choose physical device %d\n", index);
	}
	else
	{
		if(index < 0)
		{
			Sys_Error("Choose null physical device!\n");
			return;
		}

		Sys_Printf("Choose physical device %d: %d\n", index, score);
	}

	vk_context.physicalDevice = vk_context.physicalDevices[index];

    vk_context.multiSample = VK_GetSupportSampleCount(vk_initParms.sampleCount);
    vk_context.dynamicRendering = VK_IsSupportDynamicRendering();
}

/**
 * 获取物理设备图层格式
 * @param surfaceFormats 返回图层格式数组
 * @return 图层格式数量
 */
static int VK_QueryPhysicalDeviceSurfaceFormats(VkSurfaceFormatKHR **surfaceFormats)
{
    uint32_t num;
    VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(vk_context.physicalDevice.physicalDevice, vk_context.surface, &num, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vkGetPhysicalDeviceSurfaceFormatsKHR");
    if(num > 0 && surfaceFormats)
    {
        VKARRAY_ALLOC2(VkSurfaceFormatKHR, *surfaceFormats, num);
        vkGetPhysicalDeviceSurfaceFormatsKHR(vk_context.physicalDevice.physicalDevice, vk_context.surface, &num, *surfaceFormats);
    }

    return (int)num;
}

/**
 * 获取物理设置的呈现模式
 * @param presentModes 返回程序模式数组
 * @return 程序模式数量
 */
static int VK_QueryPhysicalDevicePresentModes(VkPresentModeKHR **presentModes)
{
    uint32_t num;
    VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(vk_context.physicalDevice.physicalDevice, vk_context.surface, &num, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vkGetPhysicalDeviceSurfacePresentModesKHR");
    if(num > 0 && presentModes)
    {
        VKARRAY_ALLOC2(VkPresentModeKHR, *presentModes, num);
        vkGetPhysicalDeviceSurfacePresentModesKHR(vk_context.physicalDevice.physicalDevice, vk_context.surface, &num, *presentModes);
    }

    return (int)num;
}

/**
 * 选择图层格式
 * @param ret 返回图层格式
 * @return 是否选择
 */
static bool VK_ChooseSurfaceFormat(VkSurfaceFormatKHR *ret)
{
    VkSurfaceFormatKHR *surfaceFormats = NULL;
    int numFormats = VK_QueryPhysicalDeviceSurfaceFormats(&surfaceFormats);
	Sys_Printf("Surface supported formats: %d\n", numFormats);
    if(numFormats == 0)
        return false;

	for (int i = 0; i < numFormats; i++) {
		VkSurfaceFormatKHR *format = surfaceFormats + i;
		Sys_Printf("%2d: format=%s, color space=%s\n", i + 1, VK_EnumToName_VkFormat(format->format), VK_EnumToName_VkColorSpaceKHR(format->colorSpace));
	}

	VkSurfaceFormatKHR targetFormat;
    VKZERO(targetFormat);
    if (numFormats == 1 && surfaceFormats[0].format == VK_FORMAT_UNDEFINED)
    {
        targetFormat.format = VK_FORMAT_R8G8B8A8_UNORM;
        targetFormat.colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    }
    else
    {
        VkSurfaceFormatKHR *found = NULL;
        for (int i = 0; i < numFormats; i++) {
            VkSurfaceFormatKHR *format = surfaceFormats + i;
            if(format->format == VK_FORMAT_R8G8B8A8_UNORM && format->colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            {
                found = format;
                break;
            }
        }
        if(!found)
            found = &surfaceFormats[0];
        targetFormat = *found;
    }

    *ret = targetFormat;
    VKFREE(surfaceFormats);
    return true;
}

/**
 * 选择呈现模式
 * @param ret 返回呈现模式
 * @return 是否选择
 */
static bool VK_ChoosePresentMode(VkPresentModeKHR *ret)
{
    VkPresentModeKHR *presentModes = NULL;
    int numModes = VK_QueryPhysicalDevicePresentModes(&presentModes);
    Sys_Printf("Support present mode: %d\n", numModes);
    if(numModes == 0)
        return false;

    int found = 0;

    for (int i = 0; i < numModes; i++)
    {
        Sys_Printf("%2d: %s\n", i + 1, VK_EnumToName_VkPresentModeKHR(presentModes[i]));
    }

	const VkPresentModeKHR preferred[] = {
    	(VkPresentModeKHR)vk_initParms.presentMode,
    	VK_PRESENT_MODE_MAILBOX_KHR,
    	VK_PRESENT_MODE_FIFO_KHR,
    	VK_PRESENT_MODE_IMMEDIATE_KHR,
    };

	int index = -1;

    for (int i = 0; i < numModes; i++)
    {
    	int m;
	    for (m = 0; m < COUNT_OF(preferred); m++) {
		    if (presentModes[i] == preferred[m]) {
			    break;
		    }
	    }
    	if (m < COUNT_OF(preferred)) {
    		if (index < 0 || m < index) {
    			index = m;
    			found = i;
    		}
    	}
    }

    *ret = presentModes[found];
    VKFREE(presentModes);
    return true;
}

/**
 * 创建图像视图
 * @param image 图像
 * @param format 图像格式
 * @param imageViewType 2D
 * @param viewAspectFlags 格式
 * @param mipLevels mipmap层数
 * @param numLayers 图像层数
 * @return
 */
VkImageView VK_CreateImageView(VkImage image, int format, int imageViewType, int viewAspectFlags, int mipLevels, int numLayers, int baseArrayLayer, bool ignoreAlpha)
{
	VkResult result;

    VkImageViewCreateInfo createInfo;
    VKZERO(createInfo);
    createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    createInfo.image = image; // 纹理图像
    createInfo.viewType = (VkImageViewType)imageViewType; // 纹理类型
    createInfo.format = (VkFormat)format; // 纹理数据格式

    // 纹理分量
    createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY; // R分量读取
    createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY; // G分量读取
    createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY; // B分量读取
	if(ignoreAlpha)
		createInfo.components.a = VK_COMPONENT_SWIZZLE_ONE; // A分量读取
	else
		createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY; // A分量读取

    createInfo.subresourceRange.aspectMask = (VkImageAspectFlags)viewAspectFlags;
    createInfo.subresourceRange.baseMipLevel = 0; // 最基础的mipmap层
    createInfo.subresourceRange.levelCount = mipLevels; // mipmap层数
    createInfo.subresourceRange.baseArrayLayer = baseArrayLayer; // 图像起始层
    createInfo.subresourceRange.layerCount = numLayers; // 图像层数

    VkImageView imageView;
    result = vkCreateImageView(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &imageView);
    HANDLE_VK_ERROR_RETURNV(result, VK_NULL_HANDLE, "vkCreateImageView");

	return imageView;
}

/**
 * 创建交换链图像视图
 */
static void VK_CreateSwapchainImageViews()
{
    for (int i = 0; i < vk_context.swapchain.numImages; i++) {
        vk_context.swapchain.framebuffers[i].image.imageView = VK_CreateImageView(vk_context.swapchain.framebuffers[i].image.image, vk_context.swapchain.format, VK_IMAGE_VIEW_TYPE_2D, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1, 0, false);
        vk_context.swapchain.loadFramebuffers[i].image.imageView = vk_context.swapchain.framebuffers[i].image.imageView;
    }
}

/**
 * 获取交换链图像
 */
static void VK_GetSwapchainImages()
{
    // 获取交换链图像数量
    uint32_t numImages;
    VkResult result = vkGetSwapchainImagesKHR(vk_context.device, vk_context.swapchain.swapchain, &numImages, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vkGetSwapchainImagesKHR");
    if(numImages == 0)
    {
        Sys_Error("vkGetSwapchainImagesKHR get 0 images.\n");
        return;
    }

    // 获取交换链图像
    VkImage *images;
    VKARRAY_ALLOC2(VkImage, images, numImages);
    vkGetSwapchainImagesKHR(vk_context.device, vk_context.swapchain.swapchain, &numImages, images);

    Sys_Printf("Get swapchain images: %d\n", numImages);
    vk_context.swapchain.numImages = numImages;
    VKARRAY_ALLOC2(VKFramebuffer_t, vk_context.swapchain.framebuffers, vk_context.swapchain.numImages);
    VKARRAY_ALLOC2(VKFramebuffer_t, vk_context.swapchain.loadFramebuffers, vk_context.swapchain.numImages);
	VKPTRNZERO(vk_context.swapchain.framebuffers, numImages);
	VKPTRNZERO(vk_context.swapchain.loadFramebuffers, numImages);

	VKImage_t *image;
    for (uint32_t i = 0; i < numImages; i++)
    {
        image = &vk_context.swapchain.framebuffers[i].image;
        vk_context.swapchain.framebuffers[i].image.image = images[i];
		image->format = (VkFormat)vk_context.swapchain.format;
		image->width = vk_context.swapchain.width;
		image->height = vk_context.swapchain.height;
		image->mipLevels = 1;
		image->usage = IU_ATTACHMENT;
		image->layers = 1;
		image->cubeMap = false;
		image->layout = VK_IMAGE_LAYOUT_UNDEFINED;
		image->currentImageView = 0;
        image->type = IA_COLOR;
		image->sampleCount = 1;
        image->aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
        image->attachmentLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        image->samplerLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		image->queueFamilyIndex = vk_context.graphicsQueueFamilyIndex;
        vk_context.swapchain.loadFramebuffers[i].image = *image;
    }

    VKARRAY_FREE2(VkImage, images, numImages);

    // 创建交换链图像视图
    VK_CreateSwapchainImageViews();
}

static void VK_CreateSwapchainDepthImages()
{
    for (int i = 0; i < vk_context.swapchain.numImages; i++)
    {
        VK_CreateImage(&vk_context.swapchain.framebuffers[i].depthStencilImage, vk_context.swapchain.width, vk_context.swapchain.height, vk_context.swapchain.depthStencilFormat, false, 1, 1, IU_ATTACHMENT, 0, true);
        vk_context.swapchain.framebuffers[i].depthStencilImage.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    }
}

static void VK_CreateSwapchainMSAAColorImages()
{
    if (vk_context.multiSample <= 1)
        return;
    for (int i = 0; i < vk_context.swapchain.numImages; i++)
    {
        VK_CreateImage(&vk_context.swapchain.framebuffers[i].msaaImage, vk_context.swapchain.width, vk_context.swapchain.height, vk_context.swapchain.format, false, 1, 1, IU_ATTACHMENT, vk_context.multiSample, true);
        vk_context.swapchain.framebuffers[i].msaaImage.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    }
}

static void VK_CreateSwapchainMSAADepthStencilImages()
{
    if (vk_context.multiSample <= 1)
        return;
    for (int i = 0; i < vk_context.swapchain.numImages; i++)
    {
        VK_CreateImage(&vk_context.swapchain.framebuffers[i].msaaDepthStencilImage, vk_context.swapchain.width, vk_context.swapchain.height, vk_context.swapchain.depthStencilFormat, false, 1, 1, IU_ATTACHMENT, vk_context.multiSample, true);
        vk_context.swapchain.framebuffers[i].msaaDepthStencilImage.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    }
}

/**
 * 创建交换链帧缓冲区
 */
static void VK_CreateSwapchainFramebuffers()
{
	VkResult result;

    // 获取交换链图像
    VK_GetSwapchainImages();
    VK_CreateSwapchainDepthImages();

    VK_CreateSwapchainMSAAColorImages();
    VK_CreateSwapchainMSAADepthStencilImages();

    for (int i = 0; i < vk_context.swapchain.numImages; i++) {
        VkImageView attachments[3];
        int numAttachments = 0;

        if (vk_context.multiSample > 1)
        {
            attachments[0] = vk_context.swapchain.framebuffers[i].msaaImage.imageView;
            attachments[1] = vk_context.swapchain.framebuffers[i].msaaDepthStencilImage.imageView;
            attachments[2] = vk_context.swapchain.framebuffers[i].image.imageView;
            numAttachments = 3;
        }
        else
        {
            attachments[0] = vk_context.swapchain.framebuffers[i].image.imageView;
            attachments[1] = vk_context.swapchain.framebuffers[i].depthStencilImage.imageView;
            numAttachments = 2;
        }

        VkFramebufferCreateInfo createInfo;
        VKZERO(createInfo);
        createInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        createInfo.renderPass = vk_context.renderPass.renderPass; // 渲染通道
        createInfo.attachmentCount = numAttachments; // 交换链帧缓冲区附件数量
        createInfo.pAttachments = attachments; // 交换链帧缓冲区附件
        createInfo.width = vk_context.swapchain.width; // 交换链宽度
        createInfo.height = vk_context.swapchain.height; // 交换链高度
        createInfo.layers = 1;

        result = vkCreateFramebuffer(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &vk_context.swapchain.framebuffers[i].framebuffer);
        HANDLE_VK_ERROR_EXIT(result, "vkCreateFramebuffer");

#if 1
        // LOAD_OP_LOAD framebuffer
        vk_context.swapchain.loadFramebuffers[i].depthStencilImage = vk_context.swapchain.framebuffers[i].depthStencilImage;
        createInfo.renderPass = vk_context.loadRenderPass.renderPass; // 渲染通道
        result = vkCreateFramebuffer(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &vk_context.swapchain.loadFramebuffers[i].framebuffer);
        HANDLE_VK_ERROR_EXIT(result, "vkCreateFramebuffer");
#endif
    }
}

/**
 * 创建交换链
 */
static void VK_CreateSwapchain()
{
    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk_context.physicalDevice.physicalDevice, vk_context.surface, &surfaceCapabilities);
    HANDLE_VK_ERROR_EXIT(result, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
	vk_context.physicalDevice.surfaceCapabilities = surfaceCapabilities;

    VkSurfaceFormatKHR targetFormat;
    if(!VK_ChooseSurfaceFormat(&targetFormat))
    {
        Sys_Error("vkGetPhysicalDeviceSurfaceFormatsKHR unable choose format.\n");
        return;
    }

    VkPresentModeKHR presentMode;
    if(!VK_ChoosePresentMode(&presentMode))
    {
        Sys_Error("vkGetPhysicalDeviceSurfacePresentModesKHR unable choose mode.\n");
        return;
    }

    Sys_Printf("Swapchain support transforms: %s\n", VK_BitToName_VkSurfaceTransformFlagBitsKHR(surfaceCapabilities.supportedTransforms));
    Sys_Printf("Swapchain support alpha composite: %s\n", VK_BitToName_VkCompositeAlphaFlagBitsKHR(surfaceCapabilities.supportedCompositeAlpha));

    vk_context.swapchain.width = vk_initParms.windowWidth > 0 ? vk_initParms.windowWidth : surfaceCapabilities.currentExtent.width;
    vk_context.swapchain.height = vk_initParms.windowHeight > 0 ? vk_initParms.windowHeight : surfaceCapabilities.currentExtent.height;
    vk_context.swapchain.format = targetFormat.format;
    vk_context.swapchain.depthStencilFormat = VKSWAPCHAIN_DEPTHSTENCIL_FORMAT;
    vk_context.swapchain.colorSpace = targetFormat.colorSpace;
    const uint32_t queueFamilyIndexs[] = {
        vk_context.graphicsQueueFamilyIndex
    };

    VkSwapchainCreateInfoKHR createInfo;
    VKZERO(createInfo);
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = vk_context.surface; // 图层
    createInfo.minImageCount = surfaceCapabilities.minImageCount; // 最少交换链图像数
    createInfo.imageFormat = targetFormat.format; // 交换链图像格式
    createInfo.imageColorSpace = targetFormat.colorSpace; // 交换链颜色空间
    createInfo.imageExtent.width = vk_context.swapchain.width; // 交换链图像宽度
    createInfo.imageExtent.height = vk_context.swapchain.height; // 交换链图像高度
    createInfo.imageArrayLayers = 1; // 交换链图像层数
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT/* | VK_IMAGE_USAGE_TRANSFER_DST_BIT*/; // 交换链图像用法

    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.queueFamilyIndexCount = 1; // 队列簇数量
    createInfo.pQueueFamilyIndices = queueFamilyIndexs; // 队列簇索引数组

#ifdef __ANDROID__
    createInfo.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR; // 交换链方向
#else
    createInfo.preTransform = surfaceCapabilities.currentTransform; // 交换链方向
#endif
	if(surfaceCapabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)
	    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	else
	    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;

    createInfo.presentMode = presentMode; // 呈现模式
    createInfo.clipped = VK_TRUE; // 是否裁剪

    VkSwapchainKHR old = vk_context.swapchain.swapchain;
    createInfo.oldSwapchain = old; // 旧的交换链

    Sys_Printf("Swapchain present mode: %s\n", VK_EnumToName_VkPresentModeKHR(createInfo.presentMode));
    Sys_Printf("Swapchain format: %s\n", VK_EnumToName_VkFormat(vk_context.swapchain.format));
    Sys_Printf("Swapchain color space: %s\n", VK_EnumToName_VkColorSpaceKHR(vk_context.swapchain.colorSpace));
    Sys_Printf("Swapchain transform: %s\n", VK_BitToName_VkSurfaceTransformFlagBitsKHR(createInfo.preTransform));
    Sys_Printf("Swapchain Aplha composite: %s\n", VK_BitToName_VkCompositeAlphaFlagBitsKHR(createInfo.compositeAlpha));

    result = vkCreateSwapchainKHR(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &vk_context.swapchain.swapchain);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateSwapchainKHR");
}

/**
 * 创建逻辑设备
 */
static void VK_CreateDevice()
{
    uint32_t *queueFamily = NULL;
    VkDeviceQueueCreateInfo *deviceQueueCreateInfos;

    int num = VK_SelectPhysicalQueueFamily(&vk_context.physicalDevice, &queueFamily);
    float queuePriorities = 1.0f;

    VKARRAY_ALLOC2(VkDeviceQueueCreateInfo, deviceQueueCreateInfos, num);
    for (int i = 0; i < num; i++) {
        VkDeviceQueueCreateInfo deviceQueueCreateInfo;
        VKZERO(deviceQueueCreateInfo);
        deviceQueueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        deviceQueueCreateInfo.queueCount = 1; // 队列数量
        deviceQueueCreateInfo.pQueuePriorities = &queuePriorities; // 队列优先级
        deviceQueueCreateInfo.queueFamilyIndex = queueFamily[i]; // 队列簇索引
        deviceQueueCreateInfos[i] = deviceQueueCreateInfo;
    }

    const char **usedValidationLayers = NULL;
    int usedValidationLayerCount = 0;
    if (vk_initParms.enableValidationLayer)
        usedValidationLayerCount = VK_EnableValidationLayers(vk_context.physicalDevice.validationLayers, vk_context.physicalDevice.numValidationLayers, &usedValidationLayers);

    VkPhysicalDeviceFeatures enabledFeatures;
    VKZERO(enabledFeatures);
    enabledFeatures.wideLines = vk_context.physicalDevice.features.wideLines; // 允许修改 > 1.0的线宽度
    enabledFeatures.samplerAnisotropy = vk_context.physicalDevice.features.samplerAnisotropy;
    enabledFeatures.textureCompressionETC2 = vk_context.physicalDevice.features.textureCompressionETC2;
    enabledFeatures.fillModeNonSolid = vk_context.physicalDevice.features.fillModeNonSolid;
    enabledFeatures.occlusionQueryPrecise = vk_context.physicalDevice.features.occlusionQueryPrecise;

	void *next = NULL;
    VkPhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeature;
    if (vk_context.dynamicRendering) {
        VKZERO(dynamicRenderingFeature);
        dynamicRenderingFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;
        dynamicRenderingFeature.dynamicRendering = VK_TRUE;
		dynamicRenderingFeature.pNext = next;
		next = &dynamicRenderingFeature;
    }

    VkDeviceCreateInfo deviceCreateInfo;
    VKZERO(deviceCreateInfo);
    deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCreateInfo.enabledExtensionCount = vk_context.physicalDevice.numExtensions; // 逻辑设备启用的扩展数量
	deviceCreateInfo.ppEnabledExtensionNames = vk_context.physicalDevice.extensions; // 逻辑设备启用的扩展数组
	if (VKVERSION_ATLEAST(1, 0, 0)) {
		deviceCreateInfo.enabledLayerCount = usedValidationLayerCount; // 逻辑设备启用的验证层数量
		deviceCreateInfo.ppEnabledLayerNames = usedValidationLayers; // 逻辑设备启用的验证层数组
	}
    deviceCreateInfo.queueCreateInfoCount = num; // 逻辑设备启用的队列数量
    deviceCreateInfo.pQueueCreateInfos = deviceQueueCreateInfos; // 逻辑设备启用的队列数组
    deviceCreateInfo.pEnabledFeatures = &enabledFeatures; // 启用的支持
    deviceCreateInfo.pNext = next;

    VkResult result = vkCreateDevice(vk_context.physicalDevice.physicalDevice, &deviceCreateInfo, VKCONTEXT_ALLOCATOR, &vk_context.device);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateDevice");

	int familyIndex = -1;
	int transferFamilyIndex = -1;

	/*if (vk_initParms.separateTransferQueue) {
		transferFamilyIndex = VK_FindPhysicalDeviceGraphicsQueueFamilyIndex(&vk_context.physicalDevice, VK_QUEUE_TRANSFER_BIT, VK_QUEUE_GRAPHICS_BIT);
		if(transferFamilyIndex >= 0)
		{
			familyIndex = VK_FindPhysicalDeviceGraphicsQueueFamilyIndex(&vk_context.physicalDevice, VK_QUEUE_GRAPHICS_BIT, 0);
			if(familyIndex < 0)
				transferFamilyIndex = -1;
		}
	}

	if (familyIndex < 0 || transferFamilyIndex < 0) */
	{
		familyIndex = VK_FindPhysicalDeviceGraphicsQueueFamilyIndex(&vk_context.physicalDevice, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_TRANSFER_BIT, 0);
		if(familyIndex >= 0)
		{
			transferFamilyIndex = familyIndex;
		}
		else
		{
			familyIndex = VK_FindPhysicalDeviceGraphicsQueueFamilyIndex(&vk_context.physicalDevice, VK_QUEUE_GRAPHICS_BIT, 0);
			transferFamilyIndex = VK_FindPhysicalDeviceGraphicsQueueFamilyIndex(&vk_context.physicalDevice, VK_QUEUE_TRANSFER_BIT, 0);
			if(transferFamilyIndex < 0)
				transferFamilyIndex = familyIndex;
		}
	}

	vk_context.graphicsQueue.familyIndex = familyIndex;
	vk_context.transferQueue.familyIndex = transferFamilyIndex;
    vkGetDeviceQueue(vk_context.device, vk_context.graphicsQueue.familyIndex, 0, &vk_context.graphicsQueue.queue);
    if (vk_context.graphicsQueue.familyIndex != vk_context.transferQueue.familyIndex) {
    	Sys_Printf("Separate graphics and transfer queue\n");
    	vkGetDeviceQueue(vk_context.device, vk_context.transferQueue.familyIndex, 0, &vk_context.transferQueue.queue);
    }
    else {
    	Sys_Printf("Graphics and transfer queue are shared\n");
    	vk_context.transferQueue.queue = vk_context.graphicsQueue.queue;
    }

    VKFREE(deviceQueueCreateInfos);
    VKFREE(queueFamily);
    VKFREE(usedValidationLayers);

	volkLoadDevice(vk_context.device);
}

/**
 * 创建着色器模块
 * @param data spv着色器数据
 * @param length 数据长度
 * @return 着色器模块
 */
VkShaderModule VK_CreateShaderModule(const uint8_t *data, int length)
{
    VkShaderModuleCreateInfo createInfo;
    VKZERO(createInfo);
    VkShaderModule shaderModule;

    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = length; // 着色器源码大小
    createInfo.pCode = (uint32_t *)data; // 着色器源码数据

    vkCreateShaderModule(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &shaderModule);

    return shaderModule;
}

static void VK_CreateLoadRenderPass()
{
	VkRenderPass renderPass;
    VkAttachmentDescription attachments[3];
    VKARRZERO(attachments);
    int numAttachments = VKMSAA_ENABLED ? 3 : 2;

    // 颜色附件
    attachments[0].format = vk_context.swapchain.format; // 颜色图像格式
    attachments[0].samples = vk_context.multiSample; // 采样数
    attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; // 颜色附件加载时执行操作
    attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // 颜色附件存储时的操作
    attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // 模版附件加载时执行操作
    attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; // 模版附件存储时执行操作
    attachments[0].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; // 交换链图像附件初始布局
    attachments[0].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; // 交换链图像附件最终布局

    // 深度+模版附件
    attachments[1].format = vk_context.swapchain.depthStencilFormat; // 深度图像格式
    attachments[1].samples = vk_context.multiSample; // 采样数
    attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; // 深度附件加载时执行操作
    attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // 深度附件存储时的操作
    attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD; // 模版附件加载时执行操作
    attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE; // 模版附件存储时执行操作
    attachments[1].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL; // 交换链图像附件初始布局
    attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL; // 交换链图像附件最终布局

    if (VKMSAA_ENABLED)
    {
        // Resolve颜色附件
        attachments[2].format = vk_context.swapchain.format; // 颜色图像格式
        attachments[2].samples = VK_SAMPLE_COUNT_1_BIT; // 采样数
        attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; // 颜色附件加载时执行操作
        attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // 颜色附件存储时的操作
        attachments[2].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // 模版附件加载时执行操作
        attachments[2].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; // 模版附件存储时执行操作
        attachments[2].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; // 交换链图像附件初始布局
        attachments[2].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; // 交换链图像附件最终布局
    }

    // 图像附件
    VkAttachmentReference colorAttachmentRef;
    VKZERO(colorAttachmentRef);
    colorAttachmentRef.attachment = 0; // 颜色附件索引
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    // 深度+模版附件
    VkAttachmentReference depthStencilAttachmentRef;
    VKZERO(depthStencilAttachmentRef);
    depthStencilAttachmentRef.attachment = 1; // 深度附件索引
    depthStencilAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    // Resolve图像附件
    VkAttachmentReference resolveColorAttachmentRef;
    VKZERO(resolveColorAttachmentRef);
    resolveColorAttachmentRef.attachment = 2; // 颜色附件索引
    resolveColorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    // 子通道
    VkSubpassDescription subpassDescription;
    VKZERO(subpassDescription);
    subpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpassDescription.colorAttachmentCount = 1; // 颜色附件数
    subpassDescription.pColorAttachments = &colorAttachmentRef; // 颜色附件
    subpassDescription.pDepthStencilAttachment = &depthStencilAttachmentRef; // 深度模版附件
    if (VKMSAA_ENABLED)
        subpassDescription.pResolveAttachments = &resolveColorAttachmentRef; // Resolve颜色附件

    // 子通道阶段依赖
    VkSubpassDependency subpassDependencys[2];
	VKARRZERO(subpassDependencys);
    // 颜色通道
    subpassDependencys[0].srcSubpass = VK_SUBPASS_EXTERNAL; // 当前从子通道外部进入
    subpassDependencys[0].dstSubpass = 0; // 进入子通道0
    subpassDependencys[0].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    subpassDependencys[0].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    subpassDependencys[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    subpassDependencys[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
	subpassDependencys[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

    // 深度通道
    subpassDependencys[1].srcSubpass = 0; // 当前从子通道0进入
    subpassDependencys[1].dstSubpass = VK_SUBPASS_EXTERNAL; // 进入子通道外部
    subpassDependencys[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    subpassDependencys[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    subpassDependencys[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    subpassDependencys[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
	subpassDependencys[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

    VkRenderPassCreateInfo createInfo;
    VKZERO(createInfo);
    createInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    createInfo.attachmentCount = numAttachments; // 渲染通道附件数
    createInfo.pAttachments = attachments; // 渲染通道附件
    createInfo.dependencyCount = COUNT_OF(subpassDependencys); // 渲染子通道依赖数
    createInfo.pDependencies = subpassDependencys; // 渲染子通道依赖
    createInfo.subpassCount = 1; // 渲染子通道数量
    createInfo.pSubpasses = &subpassDescription; // 渲染子通道

    VkResult result = vkCreateRenderPass(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &renderPass);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateRenderPass");

	VKZERO(vk_context.loadRenderPass);
	vk_context.loadRenderPass.renderPass = renderPass;
	vk_context.loadRenderPass.sampleCount = vk_context.multiSample;
	vk_context.loadRenderPass.colorAttachments = 1;
	vk_context.loadRenderPass.start = false;
}

VKRenderPass_t * VK_GetCurrentRenderPass()
{
    return vk_context.inRenderPass ? (vk_context.renderPassStage > RSS_CLEAR_OR_DONT_CARE ? &vk_context.loadRenderPass : &vk_context.renderPass) : NULL;
}

/**
 * 创建渲染通道
 */
static void VK_CreateRenderPass()
{
	VkRenderPass renderPass;
    VkAttachmentDescription attachments[3];
    VKARRZERO(attachments);
    int numAttachments = VKMSAA_ENABLED ? 3 : 2;

    // 颜色附件
    attachments[0].format = vk_context.swapchain.format; // 颜色图像格式
    attachments[0].samples = vk_context.multiSample; // 采样数
    attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // 颜色附件加载时执行操作
    attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // 颜色附件存储时的操作
    attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // 模版附件加载时执行操作
    attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; // 模版附件存储时执行操作
    attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; // 交换链图像附件初始布局
    attachments[0].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; // 交换链图像附件最终布局

    // 深度+模版附件
    attachments[1].format = vk_context.swapchain.depthStencilFormat; // 深度图像格式
    attachments[1].samples = vk_context.multiSample; // 采样数
    attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; // 深度附件加载时执行操作 // TODO: must not use DONT_CAREA, it cause flush if shadow mapping enabled in Adreno GPU
    attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // 深度附件存储时的操作
    attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // 模版附件加载时执行操作
    attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE; // 模版附件存储时执行操作
    attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; // 交换链图像附件初始布局
    attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL; // 交换链图像附件最终布局

    if (VKMSAA_ENABLED)
    {
        // Resolve颜色附件
        attachments[2].format = vk_context.swapchain.format; // 颜色图像格式
        attachments[2].samples = VK_SAMPLE_COUNT_1_BIT; // 采样数
        attachments[2].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // 颜色附件加载时执行操作
        attachments[2].storeOp = VK_ATTACHMENT_STORE_OP_STORE; // 颜色附件存储时的操作
        attachments[2].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; // 模版附件加载时执行操作
        attachments[2].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; // 模版附件存储时执行操作
        attachments[2].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; // 交换链图像附件初始布局
        attachments[2].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; // 交换链图像附件最终布局
    }

    // 图像附件
    VkAttachmentReference colorAttachmentRef;
    VKZERO(colorAttachmentRef);
    colorAttachmentRef.attachment = 0; // 颜色附件索引
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    // 深度+模版附件
    VkAttachmentReference depthStencilAttachmentRef;
    VKZERO(depthStencilAttachmentRef);
    depthStencilAttachmentRef.attachment = 1; // 深度附件索引
    depthStencilAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    // Resolve图像附件
    VkAttachmentReference resolveColorAttachmentRef;
    VKZERO(resolveColorAttachmentRef);
    resolveColorAttachmentRef.attachment = 2; // 颜色附件索引
    resolveColorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    // 子通道
    VkSubpassDescription subpassDescription;
    VKZERO(subpassDescription);
    subpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpassDescription.colorAttachmentCount = 1; // 颜色附件数
    subpassDescription.pColorAttachments = &colorAttachmentRef; // 颜色附件
    subpassDescription.pDepthStencilAttachment = &depthStencilAttachmentRef; // 深度模版附件
    if (VKMSAA_ENABLED)
        subpassDescription.pResolveAttachments = &resolveColorAttachmentRef; // Resolve颜色附件

    // 子通道阶段依赖
    VkSubpassDependency subpassDependencys[2];
	VKARRZERO(subpassDependencys);
    // 颜色通道
    subpassDependencys[0].srcSubpass = VK_SUBPASS_EXTERNAL; // 当前从子通道外部进入
    subpassDependencys[0].dstSubpass = 0; // 进入子通道0
    subpassDependencys[0].srcStageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    subpassDependencys[0].srcAccessMask = 0;
    subpassDependencys[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    subpassDependencys[0].dstAccessMask = 0;
	subpassDependencys[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

    // 深度通道
    subpassDependencys[1].srcSubpass = 0; // 当前从子通道0进入
    subpassDependencys[1].dstSubpass = VK_SUBPASS_EXTERNAL; // 进入子通道外部
    subpassDependencys[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    subpassDependencys[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    subpassDependencys[1].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    subpassDependencys[1].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
	subpassDependencys[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

    VkRenderPassCreateInfo createInfo;
    VKZERO(createInfo);
    createInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    createInfo.attachmentCount = numAttachments; // 渲染通道附件数
    createInfo.pAttachments = attachments; // 渲染通道附件
    createInfo.dependencyCount = COUNT_OF(subpassDependencys); // 渲染子通道依赖数
    createInfo.pDependencies = subpassDependencys; // 渲染子通道依赖
    createInfo.subpassCount = 1; // 渲染子通道数量
    createInfo.pSubpasses = &subpassDescription; // 渲染子通道

    VkResult result = vkCreateRenderPass(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &renderPass);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateRenderPass");

	VKZERO(vk_context.renderPass);
	vk_context.renderPass.renderPass = renderPass;
	vk_context.renderPass.sampleCount = vk_context.multiSample;
	vk_context.renderPass.colorAttachments = 1;
	vk_context.renderPass.start = false;

    // 创建加载阶段的渲染通道
    VK_CreateLoadRenderPass();
}

/**
 * 创建同步栅栏
 */
static void VK_CreateFence(VKFence_t *fence, bool signaled)
{
    VkResult result;

    VkFenceCreateInfo fenceCreateInfo;
    VKZERO(fenceCreateInfo);
    fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCreateInfo.flags = signaled ? VK_FENCE_CREATE_SIGNALED_BIT : 0; // 同步栅栏创建时为已发射状态

    result = vkCreateFence(vk_context.device, &fenceCreateInfo, VKCONTEXT_ALLOCATOR, &fence->fence);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateFence");

	fence->state = signaled ? FS_SIGNALED : FS_RESET;
}

/**
 * 创建命令缓冲区
 */
static void VK_CreateCommandBuffers(VKCommandPool_t *commandPool, uint32_t queueIndex)
{
    VkCommandBufferAllocateInfo allocateInfo;
    VKZERO(allocateInfo);
    allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocateInfo.commandPool = commandPool->commandPool; // 命令池
    allocateInfo.commandBufferCount = NUM_INFLIGHT_FRAME; // 命令缓冲区数量
    allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

	VkCommandBuffer commandBuffers[NUM_INFLIGHT_FRAME];
    VkResult result = vkAllocateCommandBuffers(vk_context.device, &allocateInfo, commandBuffers);
    HANDLE_VK_ERROR_EXIT(result, "vkAllocateCommandBuffers");

    for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
    {
    	commandPool->commandBuffers[i].commandBuffer = commandBuffers[i];
    	commandPool->commandBuffers[i].queueFamilyIndex = queueIndex;
		commandPool->commandBuffers[i].state = CBS_RESET;
    }
}

static VkSemaphore VK_CreateSemaphore()
{
	VkSemaphore semaphore;
    VkResult result;

    VkSemaphoreCreateInfo semaphoreCreateInfo;
    VKZERO(semaphoreCreateInfo);
	semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

	result = vkCreateSemaphore(vk_context.device, &semaphoreCreateInfo, VKCONTEXT_ALLOCATOR, &semaphore);
	HANDLE_VK_ERROR_EXIT(result, "vkCreateSemaphore");
	
	return semaphore;
}

/**
 * 创建命令池
 */
void VK_CreateCommandPool(VKCommandPool_t *commandPool, int usage, bool reset, bool createFence, int createSemaphore)
{
    VkCommandPoolCreateInfo createInfo;
    VKZERO(createInfo);
    createInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    createInfo.queueFamilyIndex = usage == CU_TRANSFER ? vk_context.transferQueueFamilyIndex : vk_context.graphicsQueueFamilyIndex; // 队列簇索引
    createInfo.flags = reset ? VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT : 0;

    VkResult result = vkCreateCommandPool(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &commandPool->commandPool);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateCommandPool");

    VK_CreateCommandBuffers(commandPool, createInfo.queueFamilyIndex);

    if (createFence)
    {
        for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
        {
            VK_CreateFence(&commandPool->commandBuffers[i].fence, false);
        }
    }

    if (createSemaphore != SEMT_NONE)
    {
        for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
        {
        	if (createSemaphore & SEMT_WAIT_BIT) {
        		commandPool->commandBuffers[i].semaphore.semaphores[SEMT_WAIT] = VK_CreateSemaphore();
        		commandPool->commandBuffers[i].semaphore.num |= SEMT_WAIT_BIT;
        	}
        	if (createSemaphore & SEMT_SIGNAL_BIT) {
				commandPool->commandBuffers[i].semaphore.semaphores[SEMT_SIGNAL] = VK_CreateSemaphore();
        		commandPool->commandBuffers[i].semaphore.num |= SEMT_SIGNAL_BIT;
        	}
            commandPool->commandBuffers[i].semaphore.stage = VK_PIPELINE_STAGE_NONE;
        }
    }
}

/**
 * 创建主命令池
 */
static void VK_CreateCommands()
{
    VK_CreateCommandPool(&vk_context.commandPool, CU_PRESENT, true, false, SEMT_NONE);
}

/**
 * 创建全局渲染同步栅栏
 */
static void VK_CreateFences()
{
    for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
    {
    	VK_CreateFence(&vk_context.inFlightFences[i], true);
    }
}

/**
 * 创建全局渲染信号量
 */
static void VK_CreateSemaphores()
{
	VKARRAY_ALLOC2(VkSemaphore, vk_context.imageAvailableSemaphores, NUM_INFLIGHT_FRAME);
	VKARRAY_ALLOC2(VkSemaphore, vk_context.renderFinishedSemaphores, vk_context.swapchain.numImages);
	for(int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		vk_context.imageAvailableSemaphores[i] = VK_CreateSemaphore();
	}
	for(int i = 0; i < vk_context.swapchain.numImages; i++)
	{
		vk_context.renderFinishedSemaphores[i] = VK_CreateSemaphore();
	}
}

/**
 * 触发一次信号量
 */
void VK_SignalSemaphore(VKCommandBuffer_t *commandBuffer, int type)
{
	assert(VK_NULL_HANDLE != commandBuffer->semaphore.semaphores[type]);

	VK_WaitDeviceIdle();

	VK_BeginCommandBuffer(commandBuffer, true);

	VK_EndCommandBuffer(commandBuffer);

	VK_QueueSubmit(commandBuffer->queueFamilyIndex == vk_context.graphicsQueue.familyIndex ? &vk_context.graphicsQueue : &vk_context.transferQueue, commandBuffer,
		0, NULL, NULL,
		1, &commandBuffer->semaphore.semaphores[type],
		&commandBuffer->fence);

	VK_WaitFence(&commandBuffer->fence);

	VK_ResetCommandBuffer(commandBuffer);

	VK_WaitDeviceIdle();
}

/**
 * 查询物理设备的内存类型
 * @param physicalDevice
 * @param memoryTypeBits
 * @param properties
 * @return
 */
static int VK_FindPhysicalDeviceMemoryType(const VKPhysicalDevice_t *physicalDevice, uint32_t memoryTypeBits, uint32_t properties)
{
    for (uint32_t i = 0; i < physicalDevice->memoryProperties.memoryTypeCount; i++) {
        if ((memoryTypeBits & (1 << i)) && (physicalDevice->memoryProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return (int)i;
        }
    }
    return -1;
}

/**
 * 创建顶点缓冲区
 */
void VK_CreateVertexBuffer(VKBuffer_t *ret, uint32_t size, bool map, bool flush)
{
	VK_CreateBuffer(ret, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, size, map, flush);
}

/**
 * 创建索引缓冲区
 */
void VK_CreateIndexBuffer(VKBuffer_t *ret, uint32_t size, bool map, bool flush)
{
	VK_CreateBuffer(ret, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, size, map, flush);
}

/**
 * 创建Uniform缓冲区
 */
void VK_CreateUniformBuffer(VKBuffer_t *ret, uint32_t size, bool map, bool flush)
{
	VK_CreateBuffer(ret, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, size, map, flush);
}

/**
 * 创建传输源缓冲区(用于上传GPU)
 */
void VK_CreateTransferSrcBuffer(VKBuffer_t *ret, uint32_t size, bool map, bool flush)
{
	VK_CreateBuffer(ret, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, size, map, flush);
}

/**
 * 创建传输目标缓冲区(用于从GPU下载)
 */
void VK_CreateTransferDstBuffer(VKBuffer_t *ret, uint32_t size, bool map, bool flush)
{
    VK_CreateBuffer(ret, VK_BUFFER_USAGE_TRANSFER_DST_BIT, size, map, flush);
}

/**
 * 创建缓冲区
 * @param ret 缓冲区
 * @param usage 用途
 * @param size 缓冲区大小
 * @param map 是否允许映射到主机
 * @param flush 是否允许自动从主机刷新
 */
void VK_CreateBuffer(VKBuffer_t *ret, int usage, uint32_t size, bool map, bool flush)
{
	VKASSERT_THREAD;
	VkMemoryPropertyFlags requiredFlags = 0;
	VkMemoryPropertyFlags preferredFlags = 0;
	if(map)
	{
		requiredFlags |= VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
		preferredFlags |= VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		if(flush)
		{
			requiredFlags |= VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
			preferredFlags |= VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
		}
		else
		{
			requiredFlags |= VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
			preferredFlags |= VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
		}
	}
	else
	{
		requiredFlags |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		preferredFlags |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	}
	
    VkBufferCreateInfo createInfo;
    VKZERO(createInfo);
    createInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    createInfo.size = size; // 缓冲区大小
    createInfo.usage = (VkBufferUsageFlags)usage; // 缓冲区用法
    createInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkBuffer buffer;
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
    VmaMemoryRequirements memReq;
	VKZERO(memReq);
	memReq.requiredFlags = requiredFlags;
	memReq.preferredFlags = preferredFlags;
    memReq.usage = VMA_MEMORY_USAGE_UNKNOWN;
	if(map)
	{
#if VMA_NEW
		memReq.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
#else
		memReq.flags = VMA_MEMORY_REQUIREMENT_OWN_MEMORY_BIT;
#endif
		if(flush)
			memReq.usage = VMA_MEMORY_USAGE_CPU_ONLY;
		else
			memReq.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
	}
	else
		memReq.usage = VMA_MEMORY_USAGE_GPU_ONLY;

    VmaAllocation allocation;
	VmaAllocationInfo allocationInfo;
    VkResult result = vmaCreateBuffer(vk_context.vmaAllocator, &createInfo, &memReq, &buffer, &allocation, &allocationInfo);
    HANDLE_VK_ERROR_EXIT(result, "vmaCreateBuffer");

    ret->vmaAllocation = allocation;
    ret->size = allocationInfo.size; // vmaGetAllocationSize(allocation);
    ret->alignment = allocationInfo.alignment; // vmaGetAllocationAlignment(allocation);
#else
    VkResult result = vkCreateBuffer(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &buffer);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateBuffer");

    VkMemoryRequirements memoryRequirements;
    vkGetBufferMemoryRequirements(vk_context.device, buffer, &memoryRequirements);

    int memoryTypeIndex = VK_FindPhysicalDeviceMemoryType(&vk_context.physicalDevice, memoryRequirements.memoryTypeBits, requiredFlags);
    VkMemoryAllocateInfo memoryAllocateInfo;
    VKZERO(memoryAllocateInfo);
    memoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    memoryAllocateInfo.allocationSize = memoryRequirements.size;
    memoryAllocateInfo.memoryTypeIndex = memoryTypeIndex;

    VkDeviceMemory memory;
    result = vkAllocateMemory(vk_context.device, &memoryAllocateInfo, VKCONTEXT_ALLOCATOR, &memory);
    HANDLE_VK_ERROR_EXIT(result, "vkAllocateMemory");

    result = vkBindBufferMemory(vk_context.device, buffer, memory, 0);
    HANDLE_VK_ERROR_EXIT(result, "vkBindBufferMemory");

    ret->memory = memory;
    ret->size = memoryRequirements.size;
    ret->alignment = memoryRequirements.alignment;
#endif

    ret->buffer = buffer;
	ret->map = requiredFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
	ret->flush = requiredFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	ret->usage = createInfo.usage;
	ret->queueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
}

void * VK_MapBuffer(VKBuffer_t *buffer, int offset, int size)
{
    void *data;
    VkResult result;

	VKASSERT(buffer->map);

    // 映射显存到内存
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
	result = vmaMapMemory2(vk_context.vmaAllocator, buffer->vmaAllocation, offset, size, &data);
#else
	result = vkMapMemory(vk_context.device, buffer->memory, offset, size, 0, &data);
#endif
    HANDLE_VK_ERROR_EXIT(result, "vkMapMemory");

	return data;
}

void VK_UnmapBuffer(VKBuffer_t *buffer)
{
    // 解除显存映射
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
    vmaUnmapMemory(vk_context.vmaAllocator, buffer->vmaAllocation);
#else
    vkUnmapMemory(vk_context.device, buffer->memory);
#endif
}

/**
 * 刷新缓冲区(CPU到GPU)
 * @param buffer 缓冲区
 * @param offset 偏移
 * @param size 大小
 */
void VK_FlushBuffer(VKBuffer_t *buffer, int offset, int size)
{
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
#ifdef VMA_NEW
	vmaFlushAllocation(vk_context.vmaAllocator, buffer->vmaAllocation, offset, size);
#else
	VmaMappedMemoryRange mappedMemoryRange;
	VKZERO(mappedMemoryRange);

	mappedMemoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
	mappedMemoryRange.offset = offset;
	mappedMemoryRange.size = size;
	mappedMemoryRange.allocation = buffer->vmaAllocation;

	vmaFlushMappedMemoryRanges(vk_context.vmaAllocator, 1, &mappedMemoryRange);
#endif
#else
	VkMappedMemoryRange mappedMemoryRange;
	VKZERO(mappedMemoryRange);

	mappedMemoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
	mappedMemoryRange.offset = offset;
	mappedMemoryRange.size = size;
	mappedMemoryRange.memory = buffer->memory;

	vkFlushMappedMemoryRanges(vk_context.device, 1, &mappedMemoryRange);
#endif
}

/**
 * 同步缓冲区(GPU到CPU)
 * @param buffer 缓冲区
 * @param offset 偏移
 * @param size 大小
 */
void VK_InvalidateBuffer(VKBuffer_t *buffer, int offset, int size)
{
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
#ifdef VMA_NEW
	vmaInvalidateAllocation(vk_context.vmaAllocator, buffer->vmaAllocation, offset, size);
#else
    VmaMappedMemoryRange mappedMemoryRange;
    VKZERO(mappedMemoryRange);

    mappedMemoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
    mappedMemoryRange.offset = offset;
    mappedMemoryRange.size = size;
    mappedMemoryRange.allocation = buffer->vmaAllocation;

    vmaInvalidateMappedMemoryRanges(vk_context.vmaAllocator, 1, &mappedMemoryRange);
#endif
#else
    VkMappedMemoryRange mappedMemoryRange;
    VKZERO(mappedMemoryRange);

    mappedMemoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
    mappedMemoryRange.offset = offset;
    mappedMemoryRange.size = size;
    mappedMemoryRange.memory = buffer->memory;

    vkInvalidateMappedMemoryRanges(vk_context.device, 1, &mappedMemoryRange);
#endif
}

/**
 * 复制CPU内存到缓冲区
 */
void VK_WriteBuffer(VKBuffer_t *buffer, const void *src, int offset, int size, void *ptr)
{
	VKASSERT(buffer->map);

	bool needMap = !ptr;
	if(needMap)
		ptr = VK_MapBuffer(buffer, offset, size);
	memcpy(ptr, src, size);
	if(!buffer->flush)
		VK_FlushBuffer(buffer, offset, size);
	if(needMap)
		VK_UnmapBuffer(buffer);
}

/**
 * 复制缓冲区到CPU内存
 */
void VK_ReadBuffer(VKBuffer_t *buffer, void *dst, int offset, int size, void *ptr)
{
    VKASSERT(buffer->map);

    bool needMap = !ptr;
    if(needMap)
        ptr = VK_MapBuffer(buffer, offset, size);
    memcpy(dst, ptr, size);
    if(!buffer->flush)
        VK_InvalidateBuffer(buffer, offset, size);
    if(needMap)
        VK_UnmapBuffer(buffer);
}

/**
 * 创建描述符池
 */
void VK_CreateDescriptorPool(VKDescriptorPool_t *descriptorPool, int numUniforms, int numSamplers)
{
    VkDescriptorPoolSize descriptorPoolSizes[3];
    int numDescriptorPoolSizes = 0;

    //if (numUniforms > 0)
    {
        descriptorPoolSizes[numDescriptorPoolSizes].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; // Uniform块
        descriptorPoolSizes[numDescriptorPoolSizes].descriptorCount = IDVK_DESCRIPTOR_POOL_SIZE_UBO; // Uniform块数量
        numDescriptorPoolSizes++;

        descriptorPoolSizes[numDescriptorPoolSizes].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC; // Uniform块
        descriptorPoolSizes[numDescriptorPoolSizes].descriptorCount = IDVK_DESCRIPTOR_POOL_SIZE_UBO; // Uniform块数量
        numDescriptorPoolSizes++;
    }
    //if (numSamplers > 0)
    {
        descriptorPoolSizes[numDescriptorPoolSizes].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; // 图像采样器
        descriptorPoolSizes[numDescriptorPoolSizes].descriptorCount = IDVK_DESCRIPTOR_POOL_SIZE_SAMPLER; // 图像采样器数量
        numDescriptorPoolSizes++;
    }

    VkDescriptorPoolCreateInfo descriptorPoolCreateInfo;
    VKZERO(descriptorPoolCreateInfo);
    descriptorPoolCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    descriptorPoolCreateInfo.poolSizeCount = numDescriptorPoolSizes;
    descriptorPoolCreateInfo.pPoolSizes = descriptorPoolSizes;
    descriptorPoolCreateInfo.maxSets = IDVK_MAX_DESCRIPTOR_POOL_SETS; // 最大描述符集数量

    VkResult result;

    result = vkCreateDescriptorPool(vk_context.device, &descriptorPoolCreateInfo, VKCONTEXT_ALLOCATOR, &descriptorPool->descriptorPool);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateDescriptorPool");
}

/**
 * 创建描述符池
 */
void VK_CreateDescriptorPools()
{
	/*for(int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
	    { VKQUEUE_ALLOC(VKDescriptorPool_t, vk_context.descriptorPools[i]); }
	    //{ VKQUEUE_ALLOC(VKDescriptorPool_t, vk_context.staticDescriptorPools[i]); }
	}*/
}

/**
 * 创建描述符集
 */
VKHandle_t VK_CreateDescriptorSet(VkDescriptorSet **descriptorSet, VkDescriptorPool *descriptorPool, VkDescriptorSetLayout layouts[], int count, int numUniforms, int numSamplers)
{
    VkDescriptorSetAllocateInfo descriptorSetAllocateInfo;
    VKZERO(descriptorSetAllocateInfo);
    descriptorSetAllocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    descriptorSetAllocateInfo.descriptorPool = *descriptorPool; // 描述符池
    descriptorSetAllocateInfo.descriptorSetCount = count; // 分配描述符集数量
    descriptorSetAllocateInfo.pSetLayouts = layouts; // 每个描述符集布局

    VkResult result = vkAllocateDescriptorSets(vk_context.device, &descriptorSetAllocateInfo, *descriptorSet);
	if(result == VK_ERROR_OUT_OF_POOL_MEMORY)
	{
		VKQUEUE_FOREACH(VKDescriptorPool_t, vk_context.currentDescriptorPool, i)
		{
			if(*descriptorPool == vk_context.currentDescriptorPool.list[i].descriptorPool)
			{
				vk_context.currentDescriptorPool.list[i].usedDescriptorSets = IDVK_MAX_DESCRIPTOR_POOL_SETS;
				break;
			}
		}

		VKHandle_t handle = VK_AllocDescriptorSet(descriptorSet, descriptorPool, numUniforms, numSamplers);

		descriptorSetAllocateInfo.descriptorPool = *descriptorPool; // 描述符池
		result = vkAllocateDescriptorSets(vk_context.device, &descriptorSetAllocateInfo, *descriptorSet);
		return handle;
	}

    HANDLE_VK_ERROR_EXIT(result, "vkAllocateDescriptorSets");

	return VKHANDLE_INVALID;
}

/*VKHandle_t VK_CreateStaticDescriptorSet(VkDescriptorSet **descriptorSet, VkDescriptorPool *descriptorPool, VkDescriptorSetLayout layouts[], int count, int numUniforms, int numSamplers)
{
    VkDescriptorSetAllocateInfo descriptorSetAllocateInfo;
    VKZERO(descriptorSetAllocateInfo);
    descriptorSetAllocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    descriptorSetAllocateInfo.descriptorPool = *descriptorPool; // 描述符池
    descriptorSetAllocateInfo.descriptorSetCount = count; // 分配描述符集数量
    descriptorSetAllocateInfo.pSetLayouts = layouts; // 每个描述符集布局

    VkResult result = vkAllocateDescriptorSets(vk_context.device, &descriptorSetAllocateInfo, *descriptorSet);
    if(result == VK_ERROR_OUT_OF_POOL_MEMORY)
    {
        VKQUEUE_FOREACH(VKDescriptorPool_t, vk_context.currentStaticDescriptorPool, i)
        {
            if(*descriptorPool == vk_context.currentStaticDescriptorPool.list[i].descriptorPool)
            {
                vk_context.currentStaticDescriptorPool.list[i].usedDescriptorSets = IDVK_MAX_DESCRIPTOR_POOL_SETS;
                break;
            }
        }

        VKHandle_t handle = VK_AllocDescriptorSet(descriptorSet, descriptorPool, numUniforms, numSamplers);

        descriptorSetAllocateInfo.descriptorPool = *descriptorPool; // 描述符池
        result = vkAllocateDescriptorSets(vk_context.device, &descriptorSetAllocateInfo, *descriptorSet);
        return handle;
    }

    HANDLE_VK_ERROR_EXIT(result, "vkAllocateDescriptorSets");

    return VKHANDLE_INVALID;
}*/

void VK_BlitColorImage(VKImage_t *dstImage, const VKImage_t *srcImage)
{
    VkImageBlit imageBlit;
    //VKZERO(imageBlit);
    imageBlit.srcOffsets[0].x = 0;
    imageBlit.srcOffsets[0].y = 0;
    imageBlit.srcOffsets[0].z = 0;
    imageBlit.srcOffsets[1].x = srcImage->width;
    imageBlit.srcOffsets[1].y = srcImage->height;
    imageBlit.srcOffsets[1].z = 1;
    imageBlit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    imageBlit.srcSubresource.mipLevel = 1;
    imageBlit.srcSubresource.baseArrayLayer = 0;
    imageBlit.srcSubresource.layerCount = 1;

    imageBlit.dstOffsets[0].x = 0;
    imageBlit.dstOffsets[0].y = 0;
    imageBlit.dstOffsets[0].z = 0;
    imageBlit.dstOffsets[1].x = dstImage->width;
    imageBlit.dstOffsets[1].y = dstImage->height;
    imageBlit.dstOffsets[1].z = 1;
    imageBlit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    imageBlit.dstSubresource.mipLevel = 1;
    imageBlit.dstSubresource.baseArrayLayer = 0;
    imageBlit.dstSubresource.layerCount = 1;

    vkCmdBlitImage(vk_context.currentFrameCommandBuffer, srcImage->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dstImage->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &imageBlit, VK_FILTER_LINEAR);
}

/**
 * 变更缓冲区队列族索引
 * @param buffer 缓冲区
 * @param offset 偏移
 * @param size 大小
 * @param oldQueueFamilyIndex 源队列族索引
 * @param newQueueFamilyIndex 目标队列族索引
 * @param flags 旗标
 * @param srcCmd 释放的命令缓冲区
 * @param dstCmd 获取的命令缓冲区
 */
void VK_MoveBufferQueueFamily(VKBuffer_t *buffer, int offset, int size, uint32_t oldQueueFamilyIndex, uint32_t newQueueFamilyIndex, int flags, VkCommandBuffer srcCmd, VkCommandBuffer dstCmd)
{
	IDVK_CHECK_RENDERPASS_IDLE();

	if(IDVK_TRANSFER_QUEUE_GRAPHICS)
		return;

	if(IDVK_TRANSFER_QUEUE_STANDALONE && buffer->queueFamilyIndex == VK_QUEUE_FAMILY_IGNORED)
	{
		buffer->queueFamilyIndex = newQueueFamilyIndex;
		return;
	}

	const bool needMoveQueueFamily = IDVK_TRANSFER_QUEUE_STANDALONE // transfer queue is different from graphics queue
		&& (buffer->queueFamilyIndex != VK_QUEUE_FAMILY_IGNORED && newQueueFamilyIndex != buffer->queueFamilyIndex) // queue family change
		;
	
	if(!needMoveQueueFamily)
		return;

	uint32_t srcQueueFamilyIndex;

	if (oldQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED)
	{
		VKASSERT(buffer->queueFamilyIndex != VK_QUEUE_FAMILY_IGNORED);
		srcQueueFamilyIndex = buffer->queueFamilyIndex;
	}
	else
	{
		VKASSERT(buffer->queueFamilyIndex == oldQueueFamilyIndex);
		srcQueueFamilyIndex = oldQueueFamilyIndex;
	}

	const VkAccessFlags accessFlags = buffer->usage == VK_BUFFER_USAGE_VERTEX_BUFFER_BIT ? VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT : VK_ACCESS_INDEX_READ_BIT;

	VkBufferMemoryBarrier bufferMemoryBarrier;
	VKZERO(bufferMemoryBarrier);
	bufferMemoryBarrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
	bufferMemoryBarrier.srcQueueFamilyIndex = srcQueueFamilyIndex;
	bufferMemoryBarrier.dstQueueFamilyIndex = newQueueFamilyIndex;
	bufferMemoryBarrier.buffer = buffer->buffer;
	bufferMemoryBarrier.offset = offset;
	bufferMemoryBarrier.size = size > 0 ? size : buffer->size;
	bufferMemoryBarrier.srcAccessMask = accessFlags;

	// release
	vkCmdPipelineBarrier(srcCmd, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT, VK_PIPELINE_STAGE_NONE, 0, 0, NULL, 1, &bufferMemoryBarrier, 0, NULL);

	// acquire
	bufferMemoryBarrier.srcAccessMask = 0;
	bufferMemoryBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	vkCmdPipelineBarrier(dstCmd, VK_PIPELINE_STAGE_NONE, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 1, &bufferMemoryBarrier, 0, NULL);

	buffer->queueFamilyIndex = newQueueFamilyIndex;
}

/**
 * 复制缓冲区到缓冲区
 * @param dstBuffer 目标缓冲区
 * @param srcBuffer 源缓冲区
 * @param dstOffset 目标偏移
 * @param offset 源偏移
 * @param size 大小
 * @param cmd 提交的命令缓冲区
 */
void VK_CopyBufferToBuffer(VKBuffer_t *dstBuffer, const VKBuffer_t *srcBuffer, int dstOffset, int offset, int size, VkCommandBuffer cmd)
{
	IDVK_CHECK_RENDERPASS_IDLE();

	VkBufferCopy bufferCopy;
	//VKZERO(bufferCopy);
	bufferCopy.srcOffset = offset;
	bufferCopy.dstOffset = dstOffset;
	bufferCopy.size = size;

	vkCmdCopyBuffer(cmd, srcBuffer->buffer, dstBuffer->buffer, 1, &bufferCopy);

	const VkAccessFlags accessFlags = dstBuffer->usage == VK_BUFFER_USAGE_VERTEX_BUFFER_BIT ? VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT : VK_ACCESS_INDEX_READ_BIT;

	VkBufferMemoryBarrier bufferMemoryBarrier;
	VKZERO(bufferMemoryBarrier);
	bufferMemoryBarrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
	bufferMemoryBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	bufferMemoryBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	bufferMemoryBarrier.buffer = dstBuffer->buffer;
	bufferMemoryBarrier.offset = dstOffset;
	bufferMemoryBarrier.size = size;
	bufferMemoryBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	bufferMemoryBarrier.dstAccessMask = accessFlags;
	//bufferMemoryBarrier.dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT;

	vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT, 0, 0, NULL, 1, &bufferMemoryBarrier, 0, NULL);
}

void VK_CopyBufferToBuffer1(VKBuffer_t *dstBuffer, const VKBuffer_t *srcBuffer, int dstOffset, int offset, int size, VkCommandBuffer cmd)
{
	IDVK_CHECK_RENDERPASS_IDLE();

	VkBufferCopy bufferCopy;
	//VKZERO(bufferCopy);
	bufferCopy.srcOffset = offset;
	bufferCopy.dstOffset = dstOffset;
	bufferCopy.size = size;

	vkCmdCopyBuffer(cmd, srcBuffer->buffer, dstBuffer->buffer, 1, &bufferCopy);
}

/**
 * 复制缓冲区到缓冲区
 */
void VK_CopyBufferToBuffer2(VKBuffer_t *dstBuffer, const VKBuffer_t *srcBuffer, int dstOffset, int dstSize, int offset, int size, uint32_t oldQueueFamilyIndex, uint32_t newQueueFamilyIndex, VkCommandBuffer cmd, VkCommandBuffer dstCmd)
{
	IDVK_CHECK_RENDERPASS_IDLE();

	const bool needMoveQueueFamily = IDVK_TRANSFER_QUEUE_STANDALONE // transfer queue is different from graphics queue
		&& newQueueFamilyIndex != VK_QUEUE_FAMILY_IGNORED // new queue family
		&& (dstBuffer->queueFamilyIndex != VK_QUEUE_FAMILY_IGNORED && newQueueFamilyIndex != dstBuffer->queueFamilyIndex) // queue family change
		;

	VkBufferCopy bufferCopy;
	//VKZERO(bufferCopy);
	bufferCopy.srcOffset = offset;
	bufferCopy.dstOffset = dstOffset;
	bufferCopy.size = size;

	vkCmdCopyBuffer(cmd, srcBuffer->buffer, dstBuffer->buffer, 1, &bufferCopy);

	uint32_t srcQueueFamilyIndex;
	uint32_t dstQueueFamilyIndex;
	if (needMoveQueueFamily)
	{
		if (oldQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED)
			srcQueueFamilyIndex = dstBuffer->queueFamilyIndex;
		else
			srcQueueFamilyIndex = oldQueueFamilyIndex;
		dstQueueFamilyIndex = newQueueFamilyIndex;
	}
	else
	{
		srcQueueFamilyIndex = dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	}

	const VkAccessFlags accessFlags = dstBuffer->usage == VK_BUFFER_USAGE_VERTEX_BUFFER_BIT ? VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT : VK_ACCESS_INDEX_READ_BIT;

	VkBufferMemoryBarrier bufferMemoryBarrier;
	VKZERO(bufferMemoryBarrier);
	bufferMemoryBarrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
	bufferMemoryBarrier.srcQueueFamilyIndex = srcQueueFamilyIndex;
	bufferMemoryBarrier.dstQueueFamilyIndex = dstQueueFamilyIndex;
	bufferMemoryBarrier.buffer = dstBuffer->buffer;
	bufferMemoryBarrier.offset = dstOffset;
	bufferMemoryBarrier.size = dstSize > 0 ? size : VK_WHOLE_SIZE;
	bufferMemoryBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	bufferMemoryBarrier.dstAccessMask = accessFlags;
	//bufferMemoryBarrier.dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT;

	vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT, 0, 0, NULL, 1, &bufferMemoryBarrier, 0, NULL);

	if(newQueueFamilyIndex != VK_QUEUE_FAMILY_IGNORED && dstBuffer->queueFamilyIndex != newQueueFamilyIndex)
		dstBuffer->queueFamilyIndex = newQueueFamilyIndex;

	if (needMoveQueueFamily && VK_NULL_HANDLE != dstCmd)
	{
		vkCmdPipelineBarrier(dstCmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT, 0, 0, NULL, 1, &bufferMemoryBarrier, 0, NULL);
	}
}

/**
 * 复制缓冲区到纹理
 * @param image 纹理
 * @param buffer 缓冲区
 */
void VK_CopyBufferToImage(VKImage_t *image, const VKBuffer_t *buffer, int offset, int mipLevels, const int sizes[], const int offsets[], VkCommandBuffer cmd)
{
	int layerCount = image->cubeMap ? 6 : 1;

    VKASSERT(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    VK_ChangeImageLayout(image, image->layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, IFC_SRC_AT_HOST, cmd);

    if (!sizes || !offsets) // (mipLevels == 1)
    {
        VkBufferImageCopy bufferImageCopy;
        VKZERO(bufferImageCopy);
        bufferImageCopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        bufferImageCopy.imageSubresource.mipLevel = 0;
        bufferImageCopy.imageSubresource.baseArrayLayer = 0;
        bufferImageCopy.imageSubresource.layerCount = layerCount;
        bufferImageCopy.imageExtent.width = image->width;
        bufferImageCopy.imageExtent.height = image->height;
        bufferImageCopy.imageExtent.depth = 1;
        bufferImageCopy.bufferOffset = offset;

        vkCmdCopyBufferToImage(cmd, buffer->buffer, image->image,
                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                1, &bufferImageCopy);
    }
    else
    {
		VkBufferImageCopy *bufferImageCopy;
        VKARRAY_ALLOC2(VkBufferImageCopy, bufferImageCopy, mipLevels);
        for(int i = 0; i < mipLevels; i++)
        {
            VKZERO(bufferImageCopy[i]);
            bufferImageCopy[i].imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            bufferImageCopy[i].imageSubresource.mipLevel = i;
            bufferImageCopy[i].imageSubresource.baseArrayLayer = 0;
            bufferImageCopy[i].imageSubresource.layerCount = layerCount;
            bufferImageCopy[i].imageExtent.width = sizes[i * 2];
            bufferImageCopy[i].imageExtent.height = sizes[i * 2 + 1];
            bufferImageCopy[i].imageExtent.depth = 1;
            bufferImageCopy[i].bufferOffset = offset + offsets[i];
        }

		vkCmdCopyBufferToImage(cmd, buffer->buffer, image->image,
				VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
				mipLevels, bufferImageCopy);
		VKFREE(bufferImageCopy);
    }

    VK_ChangeImageLayout(image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 0, cmd);
}

void VK_CopyBufferToImage1(VKImage_t *image, const VKBuffer_t *buffer, int offset, int mipLevels, const int sizes[], const int offsets[], VkCommandBuffer cmd)
{
	int layerCount = image->cubeMap ? 6 : 1;

    VKASSERT(image->layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

    if (!sizes || !offsets) // (mipLevels == 1)
    {
        VkBufferImageCopy bufferImageCopy;
        VKZERO(bufferImageCopy);
        bufferImageCopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        bufferImageCopy.imageSubresource.mipLevel = 0;
        bufferImageCopy.imageSubresource.baseArrayLayer = 0;
        bufferImageCopy.imageSubresource.layerCount = layerCount;
        bufferImageCopy.imageExtent.width = image->width;
        bufferImageCopy.imageExtent.height = image->height;
        bufferImageCopy.imageExtent.depth = 1;
        bufferImageCopy.bufferOffset = offset;

        vkCmdCopyBufferToImage(cmd, buffer->buffer, image->image,
                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                1, &bufferImageCopy);
    }
    else
    {
		VkBufferImageCopy *bufferImageCopy;
        VKARRAY_ALLOC2(VkBufferImageCopy, bufferImageCopy, mipLevels);
        for(int i = 0; i < mipLevels; i++)
        {
            VKZERO(bufferImageCopy[i]);
            bufferImageCopy[i].imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            bufferImageCopy[i].imageSubresource.mipLevel = i;
            bufferImageCopy[i].imageSubresource.baseArrayLayer = 0;
            bufferImageCopy[i].imageSubresource.layerCount = layerCount;
            bufferImageCopy[i].imageExtent.width = sizes[i * 2];
            bufferImageCopy[i].imageExtent.height = sizes[i * 2 + 1];
            bufferImageCopy[i].imageExtent.depth = 1;
            bufferImageCopy[i].bufferOffset = offset + offsets[i];
        }

		vkCmdCopyBufferToImage(cmd, buffer->buffer, image->image,
				VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
				mipLevels, bufferImageCopy);
		VKFREE(bufferImageCopy);
    }
}

/**
 * 创建纹理图像(2D, 立方体, 2D数组)
 * @param res 图像
 * @param width 宽度
 * @param height 高度
 * @param format 格式(VkFormat)
 * @param cubeMap 是否是立方体纹理
 * @param layers 纹理数组大小
 * @param mipLevels mipmap数量
 * @param usageType 是否用于帧缓冲区附加/采样
 * @param msaa 多采样数量
 * @param initToLayout 设置本地布局
 */
void VK_CreateImage(VKImage_t *res, uint32_t width, uint32_t height, int format, bool cubeMap, int layers, int mipLevels, int usageType, int msaa, bool initToLayout)
{
    VKPTRZERO(res);

    VkFormat imageFormat = (VkFormat)format;
    int depth = 0;
    int stencil = 0;
    switch (imageFormat)
    {
        case VK_FORMAT_D16_UNORM_S8_UINT:
            depth = 16;
            stencil = 8;
            break;
        case VK_FORMAT_D16_UNORM:
            depth = 16;
            break;
        case VK_FORMAT_D24_UNORM_S8_UINT:
            depth = 24;
            stencil = 8;
            break;
        case VK_FORMAT_D32_SFLOAT_S8_UINT:
            depth = 32;
            stencil = 8;
            break;
        case VK_FORMAT_D32_SFLOAT:
            depth = 32;
            break;
        default:
            break;
    }
    VkImageCreateFlags flags = cubeMap ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0/*(layers > 1 ? VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT : 0)*/;
    int arrayLayers = cubeMap ? 6 : layers;
    bool samplerUsage = usageType & IU_SAMPLER;
    bool attachmentUsage = usageType & IU_ATTACHMENT;
	bool copyRGB = usageType & IU_COPY_COLOR;
	VkSampleCountFlagBits sampleCount = msaa > 0 ? (VkSampleCountFlagBits)msaa : VK_SAMPLE_COUNT_1_BIT;
	VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkImageUsageFlags usage = 0;
    if (samplerUsage)
        usage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; // 采样
    if (attachmentUsage)
    {
        if (depth > 1)
            usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT; // 深度模版附加
        else
            usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT; // 颜色附加

		if(initToLayout)
		{
			if(depth > 1)
				layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
			else
				layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		}
    }

    // 创建图像
    VkImageCreateInfo imageCreateInfo;
    VKZERO(imageCreateInfo);
    imageCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageCreateInfo.flags = flags;
    imageCreateInfo.format = imageFormat; // 图像数据格式
    imageCreateInfo.imageType = VK_IMAGE_TYPE_2D; // 图像类型
    imageCreateInfo.mipLevels = mipLevels; // mipmap层数
    imageCreateInfo.extent.width = width; // 图像大小
    imageCreateInfo.extent.height = height; // 图像大小
    imageCreateInfo.extent.depth = 1; // 图像大小
    imageCreateInfo.arrayLayers = arrayLayers;
    imageCreateInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageCreateInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; // 初始布局
    imageCreateInfo.usage = usage; // 图像用途
    imageCreateInfo.samples = sampleCount; // 图像采样数
    imageCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE; // 队列共享模式

    VkImage image;
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
    VmaMemoryRequirements memReq;
	VKZERO(memReq);
	memReq.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	memReq.preferredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    memReq.usage = VMA_MEMORY_USAGE_GPU_ONLY;

    VmaAllocation allocation;
    VkResult result = vmaCreateImage(vk_context.vmaAllocator, &imageCreateInfo, &memReq, &image, &allocation, NULL);
    HANDLE_VK_ERROR_EXIT(result, "vmaCreateImage");

    res->vmaAllocation = allocation;
#else
    VkResult result = vkCreateImage(vk_context.device, &imageCreateInfo, VKCONTEXT_ALLOCATOR, &image);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateImage");

    // 计算图像内存大小
    VkMemoryRequirements memoryRequirements;
    vkGetImageMemoryRequirements(vk_context.device, image, &memoryRequirements);

    int memoryTypeIndex = VK_FindPhysicalDeviceMemoryType(&vk_context.physicalDevice, memoryRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VkMemoryAllocateInfo memoryAllocateInfo;
    VKZERO(memoryAllocateInfo);
    memoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    memoryAllocateInfo.allocationSize = memoryRequirements.size; // 分配内存大小
    memoryAllocateInfo.memoryTypeIndex = memoryTypeIndex;

    // 分配图像显存
    VkDeviceMemory memory;
    vkAllocateMemory(vk_context.device, &memoryAllocateInfo, VKCONTEXT_ALLOCATOR, &memory);
    HANDLE_VK_ERROR_EXIT(result, "vkAllocateMemory");

    // 绑定显存到图像
    result = vkBindImageMemory(vk_context.device, image, memory, 0);
    HANDLE_VK_ERROR_EXIT(result, "vkBindImageMemory");

    res->memory = memory;
#endif

    res->image = image;
    res->format = imageCreateInfo.format;
    res->width = width;
    res->height = height;
    res->mipLevels = mipLevels;
    res->usage = usageType;
    res->layers = layers;
    res->cubeMap = cubeMap;
	res->layout = layout;
    res->currentImageView = depth > 0 ? IA_DEPTH :IA_COLOR;
	res->type = depth > 0 ? (stencil > 0 ? IA_DEPTH_STENCIL : IA_DEPTH) : IA_COLOR;
	res->sampleCount = sampleCount;
	res->queueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

    // 创建图像视图
    VkImageViewType imageViewType = cubeMap ? VK_IMAGE_VIEW_TYPE_CUBE : (layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D);
    VkImageAspectFlags aspectFlags = depth > 0 ? (VK_IMAGE_ASPECT_DEPTH_BIT | (stencil > 0 ? VK_IMAGE_ASPECT_STENCIL_BIT : 0)) : VK_IMAGE_ASPECT_COLOR_BIT;

    res->aspectFlags = aspectFlags;
	res->attachmentLayout = res->type == IA_COLOR ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : (res->type & IA_STENCIL ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
	res->samplerLayout = res->type == IA_COLOR ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : (res->type & IA_STENCIL ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL);

    VkImageAspectFlags viewAspectFlags = depth > 0 ? (VK_IMAGE_ASPECT_DEPTH_BIT | (stencil > 0 && (attachmentUsage && !samplerUsage) ? VK_IMAGE_ASPECT_STENCIL_BIT : 0)) : VK_IMAGE_ASPECT_COLOR_BIT;
    res->imageView = VK_CreateImageView(image, format, imageViewType, viewAspectFlags, mipLevels, arrayLayers, 0, copyRGB);

    // 如果是深度+模版图像, 且需要采样, 则生成第二个模版图像视图
	if(depth > 0 && stencil > 0 && (samplerUsage))
	{
		res->imageView2 = VK_CreateImageView(image, format, imageViewType, VK_IMAGE_ASPECT_STENCIL_BIT, mipLevels, arrayLayers, 0, false);
	}

	if(layers > 1 && attachmentUsage)
	{
		VkImageAspectFlags layerViewAspectFlags = depth > 0 ? (VK_IMAGE_ASPECT_DEPTH_BIT | (stencil > 0 ? VK_IMAGE_ASPECT_STENCIL_BIT : 0)) : VK_IMAGE_ASPECT_COLOR_BIT;
		for(int i = 0; i < layers; i++)
			res->layerImageViews[i] = VK_CreateImageView(image, format, VK_IMAGE_VIEW_TYPE_2D, layerViewAspectFlags, mipLevels, 1, i, copyRGB);
	}
}

void VK_ChooseImageView(VKImage_t *image, int mode)
{
    if (image->currentImageView != mode && VK_NULL_HANDLE != image->imageView2)
    {
        VKSWAP(VkImageView, image->imageView, image->imageView2);
        image->currentImageView = mode;
    }
}

/**
 * 将缓冲区写入图像
 * @param image
 * @param buffer
 */
void VK_WriteImageBuffer(VKImage_t *image, VKBuffer_t *buffer, int offset, int offsets[], int sizes[], VkCommandBuffer cmd)
{
    if (image->mipLevels > 1)
    {
        // 复制数据到图像显存
        VK_CopyBufferToImage(image, buffer, offset, image->mipLevels, sizes, offsets, cmd);
    }
    else
    {
        // 复制数据到图像显存
        VK_CopyBufferToImage(image, buffer, offset, 1, NULL, NULL, cmd);
    }
}

void VK_WriteImageBuffer1(VKImage_t *image, VKBuffer_t *buffer, int offset, int offsets[], int sizes[], VkCommandBuffer cmd)
{
	if (image->mipLevels > 1)
	{
		// 复制数据到图像显存
		VK_CopyBufferToImage1(image, buffer, offset, image->mipLevels, sizes, offsets, cmd);
	}
	else
	{
		// 复制数据到图像显存
		VK_CopyBufferToImage1(image, buffer, offset, 1, NULL, NULL, cmd);
	}
}

/**
 * 创建采样器
 * @param sampler
 * @param minLinear 缩小是否线性采样
 * @param magLinear 放大是否线性采样
 * @param mipmapLinear mipmap层是否线性采样
 * @param repeatU S分量超限采样规则
 * @param repeatV T分量超限采样规则
 * @param repeatW U分量超限采样规则
 * @param depthCmp 采样后是否进行深度比较
 * @param anisotropy
 * @param lodMax
 */
void VK_CreateSampler(VkSampler *sampler, bool minLinear, bool magLinear, bool mipmapLinear, int repeatU, int repeatV, int repeatW, bool depthCmp, float anisotropy, float lodMax)
{
    VkFilter minFilter = minLinear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    VkFilter magFilter = magLinear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    VkSamplerMipmapMode mipmapMode = mipmapLinear && lodMax > 0.0f ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;

    VkSamplerCreateInfo samplerCreateInfo;
    VKZERO(samplerCreateInfo);
    samplerCreateInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerCreateInfo.minFilter = minFilter; // 缩小过滤
    samplerCreateInfo.magFilter = magFilter; // 放大过滤
    samplerCreateInfo.addressModeU = (VkSamplerAddressMode)repeatU; // 超限纹理坐标S采样模式
    samplerCreateInfo.addressModeV = (VkSamplerAddressMode)repeatV; // 超限纹理坐标T采样模式
    samplerCreateInfo.addressModeW = (VkSamplerAddressMode)repeatW; // 超限纹理坐标U采样模式
    samplerCreateInfo.anisotropyEnable = anisotropy > 1.0f;
    samplerCreateInfo.maxAnisotropy = anisotropy;
    samplerCreateInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK; // 边框颜色
    samplerCreateInfo.unnormalizedCoordinates = VK_FALSE;
    samplerCreateInfo.compareEnable = depthCmp ? VK_TRUE : VK_FALSE; // 采样时启用比较
    samplerCreateInfo.compareOp = depthCmp ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_ALWAYS; // 采样时比较方法
    samplerCreateInfo.mipmapMode = mipmapMode; // mipmap层间的采样过滤
    samplerCreateInfo.mipLodBias = 0; // 细节层偏移
    samplerCreateInfo.minLod = 0.0f; // 最小的细节层
    samplerCreateInfo.maxLod = lodMax; // 最大的细节层

    VkResult result = vkCreateSampler(vk_context.device, &samplerCreateInfo, VKCONTEXT_ALLOCATOR, sampler);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateSampler");
}

/**
 * 重置当前帧的命令缓冲区
 */
void VK_ResetCommandBuffer(VKCommandBuffer_t *commandBuffer)
{
    VkResult result;

	VKASSERT(commandBuffer->state != CBS_RECORDING);
    result = vkResetCommandBuffer(commandBuffer->commandBuffer, 0);
    HANDLE_VK_ERROR_EXIT(result, "vkResetCommandBuffer");
	commandBuffer->state = CBS_RESET;
}

void VK_BeginCommandBuffer(VKCommandBuffer_t *commandBuffer, bool reset)
{
    VkResult result;

	if(reset)
		VK_ResetCommandBuffer(commandBuffer);

	VKASSERT(commandBuffer->state == CBS_RESET);

    VkCommandBufferBeginInfo commandBufferBeginInfo;
    VKZERO(commandBufferBeginInfo);
    commandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    commandBufferBeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    result = vkBeginCommandBuffer(commandBuffer->commandBuffer, &commandBufferBeginInfo);
    HANDLE_VK_ERROR_EXIT(result, "vkBeginCommandBuffer");
	commandBuffer->state = CBS_RECORDING;
}

/**
 * 开始记录到当前帧的命令缓冲区
 */
static void VK_BeginFrameCommandBuffer()
{
    if (vk_context.inCommandRecording)
    {
        common->Error("VK_BeginFrameCommandBuffer: Vulkan main command buffer is beginning");
        return;
    }

	VK_BeginCommandBuffer(&vk_context.currentFrameCommand, true);

    vk_context.inCommandRecording = true;
}

void VK_AddCommandSubmitSemaphore(VkSemaphore wait, VkSemaphore sign, VkPipelineStageFlags stage)
{
	VKLIST_ALLOC(VKSemaphorePair_t, vk_context.commandSubmitSemaphorePairs);
	_vkc_value->semaphores[SEMT_WAIT] = wait;
	_vkc_value->semaphores[SEMT_SIGNAL] = sign;
	if (wait)
		_vkc_value->num |= SEMT_WAIT_BIT;
	if (sign)
		_vkc_value->num |= SEMT_SIGNAL_BIT;
	_vkc_value->stage = stage;
}

static void vk_FillCommandSubmitSemaphore(int *numWaits, VkSemaphore waits[], VkPipelineStageFlags stages[], int *numSignals, VkSemaphore signs[])
{
	int nums[SEMT_TOTAL] = { 0 };

	VKLIST_FOREACH(VKSemaphorePair_t, vk_context.commandSubmitSemaphorePairs, i)
	{
		if (VK_NULL_HANDLE != vk_context.commandSubmitSemaphorePairs.list[i].semaphores[SEMT_WAIT]) {
			waits[nums[SEMT_WAIT]] = vk_context.commandSubmitSemaphorePairs.list[i].semaphores[SEMT_WAIT];
			stages[nums[SEMT_WAIT]] = vk_context.commandSubmitSemaphorePairs.list[i].stage;
			nums[SEMT_WAIT]++;
		}
		if (VK_NULL_HANDLE != vk_context.commandSubmitSemaphorePairs.list[i].semaphores[SEMT_SIGNAL]) {
			signs[nums[SEMT_SIGNAL]] = vk_context.commandSubmitSemaphorePairs.list[i].semaphores[SEMT_SIGNAL];
			nums[SEMT_SIGNAL]++;
		}
	}

	*numWaits = nums[SEMT_WAIT];
	*numSignals = nums[SEMT_SIGNAL];
	vk_context.commandSubmitSemaphorePairs.num = 0;
}

/**
 * 提交当前帧的命令
 */
static void VK_SubmitCommand(bool waitFence)
{
    VkSemaphore waitSemaphores[IDVK_QUEUE_SUBMIT_SIZE];
    VkSemaphore signalSemaphores[IDVK_QUEUE_SUBMIT_SIZE];
    VkPipelineStageFlags waitStages[IDVK_QUEUE_SUBMIT_SIZE];
	int numWaits = 0;
	int numSigns = 0;
	VKFence_t *fence = NULL;
	if(!vk_context.swapchainImageSemaphoreWaited)
	{
		waitSemaphores[0] = vk_context.currentFrameImageAvailableSemaphore;
		waitStages[0] = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		vk_context.swapchainImageSemaphoreWaited = true;
		numWaits++;
	}
	if(waitFence)
	{
		signalSemaphores[0] = vk_context.currentFrameRenderFinishedSemaphore;
		numSigns++;
		fence = &vk_context.currentFrameInFlightFence;
	}
	if(vk_context.commandSubmitSemaphorePairs.num > 0)
		vk_FillCommandSubmitSemaphore(&numWaits, &waitSemaphores[numWaits], &waitStages[numWaits], &numSigns, &signalSemaphores[numSigns]);

	VK_QueueSubmit(&vk_context.graphicsQueue, &vk_context.currentFrameCommand,
		numWaits, waitSemaphores, waitStages,
		numSigns, signalSemaphores,
		fence);
}

void VK_EndCommandBuffer(VKCommandBuffer_t *commandBuffer)
{
	VKASSERT(commandBuffer->state == CBS_RECORDING);

	VkResult result = vkEndCommandBuffer(commandBuffer->commandBuffer);
	HANDLE_VK_ERROR_EXIT(result, "vkEndCommandBuffer");

	commandBuffer->state = CBS_END;
}

/**
 * 结束记录当前帧的命令缓冲区
 */
static void VK_EndFrameCommandBuffer(bool waitFence)
{
    if (vk_context.inCommandRecording)
    {
        vk_context.inCommandRecording = false;

		VK_EndCommandBuffer(&vk_context.currentFrameCommand);

        VK_SubmitCommand(waitFence);
    }
    else
    {
        common->Error("VK_EndFrameCommandBuffer: Vulkan main command buffer is not beginning");
    }
}

void VK_BeginRendering()
{
    if (vk_context.inRenderPass)
    {
        common->Error("VK_BeginRendering: Vulkan main dynamic rendering is beginning");
        return;
    }
	VKRenderPass_t *renderPass;

	VkRenderingInfo renderingInfo;
	VKZERO(renderingInfo);
	renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset.x = 0;
    renderingInfo.renderArea.offset.y = 0;
    renderingInfo.renderArea.extent.width = vk_context.swapchain.width;
    renderingInfo.renderArea.extent.height = vk_context.swapchain.height;
	renderingInfo.layerCount = 1;
	renderingInfo.viewMask = 0;

	VkRenderingAttachmentInfo colorAttachmentInfo;
	VKZERO(colorAttachmentInfo);
	colorAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;

	VkRenderingAttachmentInfo depthStencilAttachmentInfo;
	VKZERO(depthStencilAttachmentInfo);
	depthStencilAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;

	if(VKMSAA_ENABLED)
	{
		colorAttachmentInfo.imageView = vk_context.currentSwapchainMSAAImage.imageView;
		colorAttachmentInfo.imageLayout = vk_context.currentSwapchainMSAAImage.layout;
		colorAttachmentInfo.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
		colorAttachmentInfo.resolveImageView = vk_context.currentSwapchainImage.imageView;
		colorAttachmentInfo.resolveImageLayout = vk_context.currentSwapchainImage.layout;

		depthStencilAttachmentInfo.imageView = vk_context.currentSwapchainMSAADepthStencilImage.imageView;
		depthStencilAttachmentInfo.imageLayout = vk_context.currentSwapchainMSAADepthStencilImage.layout;
		depthStencilAttachmentInfo.resolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
		depthStencilAttachmentInfo.resolveImageView = vk_context.currentSwapchainDepthStencilImage.imageView;
		depthStencilAttachmentInfo.resolveImageLayout = vk_context.currentSwapchainDepthStencilImage.layout;
	}
	else
	{
		colorAttachmentInfo.imageView = vk_context.currentSwapchainImage.imageView;
		colorAttachmentInfo.imageLayout = vk_context.currentSwapchainImage.layout;
		colorAttachmentInfo.resolveMode = VK_RESOLVE_MODE_NONE;
		colorAttachmentInfo.resolveImageView = VK_NULL_HANDLE;
		colorAttachmentInfo.resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		depthStencilAttachmentInfo.imageView = vk_context.currentSwapchainDepthStencilImage.imageView;
		depthStencilAttachmentInfo.imageLayout = vk_context.currentSwapchainDepthStencilImage.layout;
		depthStencilAttachmentInfo.resolveMode = VK_RESOLVE_MODE_NONE;
		depthStencilAttachmentInfo.resolveImageView = VK_NULL_HANDLE;
		depthStencilAttachmentInfo.resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	}

	if(vk_context.renderPassStage == RSS_NONE)
	{
		colorAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		colorAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	    colorAttachmentInfo.clearValue.color.float32[0] = 1.0f;
	    colorAttachmentInfo.clearValue.color.float32[1] = 1.0f;
	    colorAttachmentInfo.clearValue.color.float32[2] = 1.0f;
	    colorAttachmentInfo.clearValue.color.float32[3] = 1.0f;

		depthStencilAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		depthStencilAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	    depthStencilAttachmentInfo.clearValue.depthStencil.depth = 1.0f;
	    depthStencilAttachmentInfo.clearValue.depthStencil.stencil = 128;

		renderPass = &vk_context.renderPass;
	}
	else // otherelse using load on beginning
	{
		colorAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		colorAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

		depthStencilAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		depthStencilAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

		renderPass = &vk_context.loadRenderPass;
	}

	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &colorAttachmentInfo;
	renderingInfo.pDepthAttachment = &depthStencilAttachmentInfo;
	renderingInfo.pStencilAttachment = &depthStencilAttachmentInfo;

	vkCmdBeginRendering(vk_context.currentFrameCommandBuffer, &renderingInfo);

    vk_context.inRenderPass = true;
	vk_context.renderPassStage++;
	renderPass->start = true;
}

void VK_EndRendering()
{
    if (vk_context.inRenderPass)
    {
		VK_GetCurrentRenderPass()->start = false;
        vk_context.inRenderPass = false;

        vkCmdEndRendering(vk_context.currentFrameCommandBuffer);
    }
    else
    {
        common->Error("VK_EndRendering: Vulkan main dynamic rendering is not beginning");
        return;
    }
}

/**
 * 开始主渲染通道
 */
void VK_BeginRenderPass()
{
    if (vk_context.inRenderPass)
    {
        common->Error("VK_BeginRenderPass: Vulkan main render pass is beginning");
        return;
    }

    VkClearValue clearValues[2];
	VKRenderPass_t *renderPass;

    VkRenderPassBeginInfo renderPassBeginInfo;
    VKZERO(renderPassBeginInfo);
    renderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    // first using don't care on beginning
	if(vk_context.renderPassStage == RSS_NONE)
	{
	    VKZERO(clearValues);
	    clearValues[0].color.float32[0] = 1.0f;
	    clearValues[0].color.float32[1] = 1.0f;
	    clearValues[0].color.float32[2] = 1.0f;
	    clearValues[0].color.float32[3] = 1.0f;
	    clearValues[1].depthStencil.depth = 1.0f;
	    clearValues[1].depthStencil.stencil = 128;

		renderPassBeginInfo.framebuffer = vk_context.swapchain.framebuffers[vk_context.swapchain.imageIndex].framebuffer;
		renderPassBeginInfo.clearValueCount = COUNT_OF(clearValues);
		renderPassBeginInfo.pClearValues = clearValues;
		renderPass = &vk_context.renderPass;
	}
	else // otherelse using load on beginning
	{
		renderPassBeginInfo.framebuffer = vk_context.swapchain.loadFramebuffers[vk_context.swapchain.imageIndex].framebuffer;
		renderPass = &vk_context.loadRenderPass;
	}
	renderPassBeginInfo.renderPass = renderPass->renderPass;

    renderPassBeginInfo.renderArea.offset.x = 0;
    renderPassBeginInfo.renderArea.offset.y = 0;
    renderPassBeginInfo.renderArea.extent.width = vk_context.swapchain.width;
    renderPassBeginInfo.renderArea.extent.height = vk_context.swapchain.height;

	vkCmdBeginRenderPass(vk_context.currentFrameCommandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);

    vk_context.inRenderPass = true;
	vk_context.renderPassStage++;
	renderPass->start = true;
}

/**
 * 结束主渲染通道
 */
void VK_EndRenderPass()
{
    if (vk_context.inRenderPass)
    {
		VK_GetCurrentRenderPass()->start = false;
        vk_context.inRenderPass = false;

        vkCmdEndRenderPass(vk_context.currentFrameCommandBuffer);
    }
    else
    {
        common->Error("VK_EndRenderPass: Vulkan main render pass is not beginning");
        return;
    }
}

/**
 * 拷贝当前颜色帧缓冲区图像到目标图像
 */
void VK_CopyColorAttachmentImage(VKImage_t *image, int x, int y, int width, int height, int dstX, int dstY)
{
    VkCommandBuffer cmd = vk_context.currentFrameCommandBuffer;

    VKASSERT(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    VK_ChangeImageLayout(image, image->layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, IFC_SRC_AT_TOP, cmd);

    VK_ChangeImageLayout(&vk_context.currentSwapchainImage, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 0, cmd);

    VkImageCopy imageCopy;
    VKZERO(imageCopy);

    VkImageSubresourceLayers srcSubresource;
    VKZERO(srcSubresource);
    srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    srcSubresource.mipLevel = 0;
    srcSubresource.baseArrayLayer = 0;
    srcSubresource.layerCount = 1;

    VkImageSubresourceLayers dstSubresource;
    VKZERO(dstSubresource);
    dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    dstSubresource.mipLevel = 0;
    dstSubresource.baseArrayLayer = 0;
    dstSubresource.layerCount = 1;

    imageCopy.srcOffset.x = x;
    imageCopy.srcOffset.y = y;
    imageCopy.srcOffset.z = 0;
    imageCopy.dstOffset.x = dstX;
    imageCopy.dstOffset.y = dstY;
    imageCopy.dstOffset.z = 0;
    imageCopy.extent.width = width;
    imageCopy.extent.height = height;
    imageCopy.extent.depth = 1;
    imageCopy.srcSubresource = srcSubresource;
    imageCopy.dstSubresource = dstSubresource;

    vkCmdCopyImage(cmd, vk_context.currentSwapchainImage.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, image->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &imageCopy);

    VK_ChangeImageLayout(&vk_context.currentSwapchainImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, 0, cmd);

    VK_ChangeImageLayout(image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 0, cmd);
}
/**
 * 拷贝当前颜色帧缓冲区图像到缓冲区
 */
void VK_CopyColorAttachmentImageToBuffer(VKBuffer_t *buffer, VKImage_t *sourceImage, int x, int y, int width, int height, int offset, int cols, int rows, VkCommandBuffer cmd)
{
	int flags = 0;
	if (!sourceImage)
	{
		sourceImage = &vk_context.currentSwapchainImage;
		flags = IFC_SRC_AT_BOTTOM;
	}
	VkImageLayout oldLayout = sourceImage->layout;

    VK_ChangeImageLayout(sourceImage, oldLayout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, flags, cmd);

    VkBufferImageCopy bufferImageCopy;
    VKZERO(bufferImageCopy);

    bufferImageCopy.bufferOffset = offset;
    bufferImageCopy.bufferRowLength = cols;
    bufferImageCopy.bufferImageHeight = rows;

    VkImageSubresourceLayers srcSubresource;
    VKZERO(srcSubresource);
    srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    srcSubresource.mipLevel = 0;
    srcSubresource.baseArrayLayer = 0;
    srcSubresource.layerCount = 1;

    bufferImageCopy.imageOffset.x = x;
    bufferImageCopy.imageOffset.y = y;
    bufferImageCopy.imageOffset.z = 0;
    bufferImageCopy.imageExtent.width = width;
    bufferImageCopy.imageExtent.height = height;
    bufferImageCopy.imageExtent.depth = 1;
    bufferImageCopy.imageSubresource = srcSubresource;

    vkCmdCopyImageToBuffer(cmd, sourceImage->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer->buffer, 1, &bufferImageCopy);

    VK_ChangeImageLayout(sourceImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, oldLayout, 0, 0, cmd);
}

void VK_BlitColorAttachmentImage(VKImage_t *image, int x, int y, int width, int height, int dstX, int dstY, int dstWidth, int dstHeight, bool flipY)
{
    VkCommandBuffer cmd = vk_context.currentFrameCommandBuffer;

    VKASSERT(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    VK_ChangeImageLayout(image, image->layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, IFC_SRC_AT_TOP, cmd);

    VK_ChangeImageLayout(&vk_context.currentSwapchainImage, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 0, cmd);

    VkImageBlit imageBlit;
    VKZERO(imageBlit);

    VkImageSubresourceLayers srcSubresource;
    VKZERO(srcSubresource);
    srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    srcSubresource.mipLevel = 0;
    srcSubresource.baseArrayLayer = 0;
    srcSubresource.layerCount = 1;

    VkImageSubresourceLayers dstSubresource;
    VKZERO(dstSubresource);
    dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    dstSubresource.mipLevel = 0;
    dstSubresource.baseArrayLayer = 0;
    dstSubresource.layerCount = 1;

    imageBlit.srcOffsets[0].x = x;
    imageBlit.srcOffsets[0].y = flipY ? (y + height) : y;
    imageBlit.srcOffsets[0].z = 0;
    imageBlit.srcOffsets[1].x = x + width;
    imageBlit.srcOffsets[1].y = flipY ? y : (y + height);
    imageBlit.srcOffsets[1].z = 1;

    imageBlit.dstOffsets[0].x = dstX;
    imageBlit.dstOffsets[0].y = dstY;
    imageBlit.dstOffsets[0].z = 0;
    imageBlit.dstOffsets[1].x = dstX + dstWidth;
    imageBlit.dstOffsets[1].y = dstY + dstHeight;
    imageBlit.dstOffsets[1].z = 1;
    imageBlit.srcSubresource = srcSubresource;
    imageBlit.dstSubresource = dstSubresource;

    vkCmdBlitImage(cmd, vk_context.currentSwapchainImage.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, image->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &imageBlit, VK_FILTER_LINEAR);

    VK_ChangeImageLayout(&vk_context.currentSwapchainImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, 0, cmd);

    VK_ChangeImageLayout(image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 0, cmd);
}

void VK_CopyImageToBuffer(VKBuffer_t *buffer, VKImage_t *sourceImage, int level, int width, int height, int offset, VkCommandBuffer cmd)
{
	int flags = 0;
	VkImageLayout oldLayout = sourceImage->layout;

    VK_ChangeImageLayout(sourceImage, oldLayout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, flags, cmd);

    VkBufferImageCopy bufferImageCopy;
    VKZERO(bufferImageCopy);

    bufferImageCopy.bufferOffset = offset;
    bufferImageCopy.bufferRowLength = 0;
    bufferImageCopy.bufferImageHeight = 0;

    VkImageSubresourceLayers srcSubresource;
    VKZERO(srcSubresource);
    srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    srcSubresource.mipLevel = level;
    srcSubresource.baseArrayLayer = 0;
    srcSubresource.layerCount = 1;

    bufferImageCopy.imageOffset.x = 0;
    bufferImageCopy.imageOffset.y = 0;
    bufferImageCopy.imageOffset.z = 0;
    bufferImageCopy.imageExtent.width = width;
    bufferImageCopy.imageExtent.height = height;
    bufferImageCopy.imageExtent.depth = 1;
    bufferImageCopy.imageSubresource = srcSubresource;

    vkCmdCopyImageToBuffer(cmd, sourceImage->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer->buffer, 1, &bufferImageCopy);

    VK_ChangeImageLayout(sourceImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, oldLayout, 0, 0, cmd);
}

static void VK_ResolveDepthStencilAttachmentImage(VKImage_t *image, int x, int y, int width, int height, int dstX, int dstY, int mask)
{
    VkCommandBuffer cmd = vk_context.currentFrameCommandBuffer;

    VkImageAspectFlags aspectFlags = 0;
    if (mask & IA_DEPTH)
        aspectFlags |= VK_IMAGE_ASPECT_DEPTH_BIT;
    if (mask & IA_STENCIL)
        aspectFlags |= VK_IMAGE_ASPECT_STENCIL_BIT;

	if(vkCmdResolveImage2)
	{
        VKASSERT(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
        VK_ChangeImageLayout(image, image->layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspectFlags, IFC_SRC_AT_TOP, cmd);

        VK_ChangeImageLayout(&vk_context.currentSwapchainMSAADepthStencilImage, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, aspectFlags, 0, cmd);

        VkImageResolve2 imageResolve2;
        VKZERO(imageResolve2);
	    imageResolve2.sType = VK_STRUCTURE_TYPE_IMAGE_RESOLVE_2;

        VkImageSubresourceLayers srcSubresource;
        VKZERO(srcSubresource);
        srcSubresource.aspectMask = aspectFlags;
        srcSubresource.mipLevel = 0;
        srcSubresource.baseArrayLayer = 0;
        srcSubresource.layerCount = 1;

        VkImageSubresourceLayers dstSubresource;
        VKZERO(dstSubresource);
        dstSubresource.aspectMask = aspectFlags;
        dstSubresource.mipLevel = 0;
        dstSubresource.baseArrayLayer = 0;
        dstSubresource.layerCount = 1;

        imageResolve2.srcOffset.x = x;
        imageResolve2.srcOffset.y = y;
        imageResolve2.srcOffset.z = 0;
        imageResolve2.dstOffset.x = dstX;
        imageResolve2.dstOffset.y = dstY;
        imageResolve2.dstOffset.z = 0;
        imageResolve2.extent.width = width;
        imageResolve2.extent.height = height;
        imageResolve2.extent.depth = 1;
        imageResolve2.srcSubresource = srcSubresource;
        imageResolve2.dstSubresource = dstSubresource;

	    VkResolveImageInfo2 resolveInfo2;
	    VKZERO(resolveInfo2);
	    resolveInfo2.sType = VK_STRUCTURE_TYPE_RESOLVE_IMAGE_INFO_2;
	    resolveInfo2.srcImage = vk_context.currentSwapchainMSAADepthStencilImage.image;
	    resolveInfo2.srcImageLayout = vk_context.currentSwapchainMSAADepthStencilImage.layout;
	    resolveInfo2.dstImage = image->image;
	    resolveInfo2.dstImageLayout = image->layout;
	    resolveInfo2.regionCount = 1;
	    resolveInfo2.pRegions = &imageResolve2;

        vkCmdResolveImage2(cmd, &resolveInfo2);

        VK_ChangeImageLayout(&vk_context.currentSwapchainMSAADepthStencilImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, aspectFlags, 0, cmd);

	    VK_ChangeImageLayout(image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, aspectFlags, 0, cmd);
	}
    else
    {
        VKASSERT(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
	    VK_ChangeImageLayout(image, image->layout, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, aspectFlags, 0, cmd);
    }
}

void VK_CopyDepthStencilAttachmentImage(VKImage_t *image, int x, int y, int width, int height, int dstX, int dstY, int mask)
{
    if (VKMSAA_ENABLED && VKDYNAMIC_RENDERING_DISABLED)
    {
        VK_ResolveDepthStencilAttachmentImage(image, x, y, width, height, dstX, dstY, mask);
        return;
    }

    VkCommandBuffer cmd = vk_context.currentFrameCommandBuffer;

    VkImageAspectFlags aspectFlags = 0;
    if (mask & IA_DEPTH)
        aspectFlags |= VK_IMAGE_ASPECT_DEPTH_BIT;
    if (mask & IA_STENCIL)
        aspectFlags |= VK_IMAGE_ASPECT_STENCIL_BIT;

    VKASSERT(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
    VK_ChangeImageLayout(image, image->layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspectFlags, IFC_SRC_AT_TOP, cmd);

    VKASSERT(vk_context.currentSwapchainDepthStencilImage.layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_context.currentSwapchainDepthStencilImage.layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    VK_ChangeImageLayout(&vk_context.currentSwapchainDepthStencilImage, vk_context.currentSwapchainDepthStencilImage.layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, aspectFlags, IFC_SRC_DEPTHSTENCIL_WRITE_ONLY, cmd);

    VkImageCopy imageCopy;
    VKZERO(imageCopy);

    VkImageSubresourceLayers srcSubresource;
    VKZERO(srcSubresource);
    srcSubresource.aspectMask = aspectFlags;
    srcSubresource.mipLevel = 0;
    srcSubresource.baseArrayLayer = 0;
    srcSubresource.layerCount = 1;

    VkImageSubresourceLayers dstSubresource;
    VKZERO(dstSubresource);
    dstSubresource.aspectMask = aspectFlags;
    dstSubresource.mipLevel = 0;
    dstSubresource.baseArrayLayer = 0;
    dstSubresource.layerCount = 1;

    imageCopy.srcOffset.x = x;
    imageCopy.srcOffset.y = y;
    imageCopy.srcOffset.z = 0;
    imageCopy.dstOffset.x = dstX;
    imageCopy.dstOffset.y = dstY;
    imageCopy.dstOffset.z = 0;
    imageCopy.extent.width = width;
    imageCopy.extent.height = height;
    imageCopy.extent.depth = 1;
    imageCopy.srcSubresource = srcSubresource;
    imageCopy.dstSubresource = dstSubresource;

    vkCmdCopyImage(cmd, vk_context.currentSwapchainDepthStencilImage.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, image->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &imageCopy);

    VK_ChangeImageLayout(&vk_context.currentSwapchainDepthStencilImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, aspectFlags, 0, cmd);

    VK_ChangeImageLayout(image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, aspectFlags, 0, cmd);
}

void VK_BlitDepthStencilAttachmentImage(VKImage_t *image, int x, int y, int width, int height, int dstX, int dstY, int dstWidth, int dstHeight, int mask, bool flipY)
{
    VkCommandBuffer cmd = vk_context.currentFrameCommandBuffer;

    VkImageAspectFlags aspectFlags = 0;
    if (mask & IA_DEPTH)
        aspectFlags |= VK_IMAGE_ASPECT_DEPTH_BIT;
    if (mask & IA_STENCIL)
        aspectFlags |= VK_IMAGE_ASPECT_STENCIL_BIT;

    VKASSERT(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
    VK_ChangeImageLayout(image, image->layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, aspectFlags, IFC_SRC_AT_TOP, cmd);

    VK_ChangeImageLayout(&vk_context.currentSwapchainDepthStencilImage, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, aspectFlags, 0, cmd);

    VkImageBlit imageBlit;
    VKZERO(imageBlit);

    VkImageSubresourceLayers srcSubresource;
    VKZERO(srcSubresource);
    srcSubresource.aspectMask = aspectFlags;
    srcSubresource.mipLevel = 0;
    srcSubresource.baseArrayLayer = 0;
    srcSubresource.layerCount = 1;

    VkImageSubresourceLayers dstSubresource;
    VKZERO(dstSubresource);
    srcSubresource.aspectMask = aspectFlags;
    dstSubresource.mipLevel = 0;
    dstSubresource.baseArrayLayer = 0;
    dstSubresource.layerCount = 1;

    imageBlit.srcOffsets[0].x = x;
    imageBlit.srcOffsets[0].y = flipY ? (y + height) : y;
    imageBlit.srcOffsets[0].z = 0;
    imageBlit.srcOffsets[1].x = x + width;
    imageBlit.srcOffsets[1].y = flipY ? y : (y + height);
    imageBlit.srcOffsets[1].z = 1;

    imageBlit.dstOffsets[0].x = dstX;
    imageBlit.dstOffsets[0].y = dstY;
    imageBlit.dstOffsets[0].z = 0;
    imageBlit.dstOffsets[1].x = dstX + dstWidth;
    imageBlit.dstOffsets[1].y = dstY + dstHeight;
    imageBlit.dstOffsets[1].z = 1;
    imageBlit.srcSubresource = srcSubresource;
    imageBlit.dstSubresource = dstSubresource;

    vkCmdBlitImage(cmd, vk_context.currentSwapchainDepthStencilImage.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, image->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &imageBlit, VK_FILTER_NEAREST);

    VK_ChangeImageLayout(&vk_context.currentSwapchainDepthStencilImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, aspectFlags, 0, cmd);

    VK_ChangeImageLayout(image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, aspectFlags, 0, cmd);
}

/**
 * 同步并且重置栅栏
 * @param fence 栅栏
 */
void VK_WaitFence(VKFence_t *fence)
{
    VkResult result;

	if (VK_NULL_HANDLE != fence->fence)
	{
		if (fence->state == FS_SIGNALED)
		{
			result = vkWaitForFences(vk_context.device, 1, &fence->fence, VK_TRUE, UINT64_MAX);
			HANDLE_VK_ERROR_EXIT(result, "vkWaitForFences");
			fence->state = FS_WAIT;
		}

		if (fence->state == FS_WAIT)
		{
			result = vkResetFences(vk_context.device, 1, &fence->fence);
			HANDLE_VK_ERROR_EXIT(result, "vkResetFences");
			fence->state = FS_RESET;
		}
	}
}

/**
 * 同步当前CPU帧栅栏
 */
void VK_WaitFrameFence()
{
    VK_WaitFence(&vk_context.currentFrameInFlightFence);
}

/**
 * 获取下一帧的交换链图像
 * @return 将要渲染的交换链图像索引
 */
static int VK_WaitSwapchainImage()
{
    uint32_t imageIndex;
    VkResult result;

	VKASSERT(!vk_context.swapchainImageAcquired);

    VK_WaitFrameFence();

    result = vkAcquireNextImageKHR(vk_context.device, vk_context.swapchain.swapchain, UINT64_MAX,
        vk_context.currentFrameImageAvailableSemaphore, // 交换链图像准备完毕触发信号量
        VK_NULL_HANDLE, &imageIndex);
    //HANDLE_VK_ERROR_WARN(result, "vkAcquireNextImageKHR");
    bool recreateSwapchain = false;
    if (result == VK_SUCCESS)
    {
        vk_context.swapchain.imageIndex = imageIndex;
    }
    else if (result == VK_TIMEOUT)
    {
        imageIndex = -1;
        vk_context.swapchain.imageIndex = (vk_context.swapchain.imageIndex + 1) % vk_context.swapchain.numImages;
        //return -1;
        //VK_RecreateSwapchain();
    }
    else if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR)
    {
        VK_RecreateSwapchain();
        //vk_context.swapchain.imageIndex = (vk_context.swapchain.imageIndex + 1) % vk_context.swapchain.numImages;
        recreateSwapchain = true;
    }
    else
        HANDLE_VK_ERROR_EXIT(result, "vkAcquireNextImageKHR");

    if (recreateSwapchain)
    {
        result = vkAcquireNextImageKHR(vk_context.device, vk_context.swapchain.swapchain, INT64_MAX, vk_context.currentFrameImageAvailableSemaphore, VK_NULL_HANDLE, &imageIndex);
        HANDLE_VK_ERROR_EXIT(result, "vkAcquireNextImageKHR");
        vk_context.swapchain.imageIndex = imageIndex;
    }

	vk_context.swapchainImageSemaphoreWaited = false;
	vk_context.swapchainImageAcquired = true;
    return imageIndex;
}

/**
 * 重置当前帧的描述符池
 */
void VK_ResetDescriptorPool()
{
    VkResult result;
    VKDescriptorPool_t *pool;

    VKQUEUE_FOREACH(VKDescriptorPool_t, vk_context.currentDescriptorPool, i)
    {
        pool = &vk_context.currentDescriptorPool.list[i];

        result = vkResetDescriptorPool(vk_context.device, pool->descriptorPool, 0);
        HANDLE_VK_ERROR_EXIT(result, "vkResetDescriptorPool");
        VKZERO(pool->descriptorSets);
        pool->usedDescriptorSets = 0;
        pool->usedUniforms = 0;
        pool->usedSamplers = 0;
    }

    VKQUEUE_RESET(VKDescriptorPool_t, vk_context.currentDescriptorPool);
}

/**
 * 呈现当前帧
 */
void VK_Present()
{
    VkResult result;

	VKASSERT(vk_context.swapchainImageAcquired);

    VkSemaphore *waitSemaphores = &vk_context.currentFrameRenderFinishedSemaphore;

    VkPresentInfoKHR presentInfo;
    VKZERO(presentInfo);
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1; // 等待的信号量数量
    presentInfo.pWaitSemaphores = waitSemaphores; // 等待渲染命令提交完成的信号量
    presentInfo.swapchainCount = 1; // 呈现的交换链数量
    presentInfo.pSwapchains = &vk_context.swapchain.swapchain; // 呈现的交换链
    presentInfo.pImageIndices = &vk_context.swapchain.imageIndex; // 交换链的图像索引, 使用vkAcquireNextImageKHR返回
    presentInfo.pResults = NULL;

    result = vkQueuePresentKHR(vk_context.graphicsQueue.queue, &presentInfo); // 使用图像队列呈现
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
    {
		HANDLE_VK_ERROR_EXIT(result, "vkQueuePresentKHR");
    }
	vk_context.swapchainImageAcquired = false;
}

/**
 * 转换交换链图像布局为附件
 */
static void VK_ResetSwapchainImageLayout(bool acquire) {
    if (VKDYNAMIC_RENDERING_ENABLED) {
        VKASSERT(vk_context.currentSwapchainImage.layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_context.currentSwapchainImage.layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR || vk_context.currentSwapchainImage.layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VK_ChangeImageLayout(&vk_context.currentSwapchainImage, vk_context.currentSwapchainImage.layout, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);

        VKASSERT(vk_context.currentSwapchainDepthStencilImage.layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_context.currentSwapchainDepthStencilImage.layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
        VK_ChangeImageLayout(&vk_context.currentSwapchainDepthStencilImage, vk_context.currentSwapchainDepthStencilImage.layout, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);

        if (VKMSAA_ENABLED) {
            VKASSERT(vk_context.currentSwapchainMSAAImage.layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_context.currentSwapchainMSAAImage.layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR || vk_context.currentSwapchainMSAAImage.layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VK_ChangeImageLayout(&vk_context.currentSwapchainMSAAImage, vk_context.currentSwapchainMSAAImage.layout, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);

            VKASSERT(vk_context.currentSwapchainMSAADepthStencilImage.layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_context.currentSwapchainMSAADepthStencilImage.layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
            VK_ChangeImageLayout(&vk_context.currentSwapchainMSAADepthStencilImage, vk_context.currentSwapchainMSAADepthStencilImage.layout, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);
        }
    } else {
		if(acquire)
			vk_context.currentSwapchainImage.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; // layout change by render pass
		else
		{
			VKASSERT(vk_context.currentSwapchainImage.layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_context.currentSwapchainImage.layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR || vk_context.currentSwapchainImage.layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
			VK_ChangeImageLayout(&vk_context.currentSwapchainImage, vk_context.currentSwapchainImage.layout, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);
		}

        if (VKMSAA_ENABLED) {
            VKASSERT(vk_context.currentSwapchainMSAADepthStencilImage.layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_context.currentSwapchainMSAADepthStencilImage.layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
            VK_ChangeImageLayout(&vk_context.currentSwapchainMSAADepthStencilImage, vk_context.currentSwapchainMSAADepthStencilImage.layout, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);

            vk_context.currentSwapchainMSAAImage.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            vk_context.currentSwapchainMSAADepthStencilImage.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        } else {
			if(acquire)
				vk_context.currentSwapchainDepthStencilImage.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL; // layout change by render pass
			else
			{
				VKASSERT(vk_context.currentSwapchainDepthStencilImage.layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_context.currentSwapchainDepthStencilImage.layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
				VK_ChangeImageLayout(&vk_context.currentSwapchainDepthStencilImage, vk_context.currentSwapchainDepthStencilImage.layout, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);
			}
        }
    }
}

/**
 * 交换当前帧索引
 * @return 当前帧索引(0 - NUM_INFLIGHT_FRAME-1)
 */
void VK_SwapBuffers()
{
    vk_context.frameIndex = (vk_context.frameIndex + 1) % NUM_INFLIGHT_FRAME;
}

/**
 * 开始渲染当前帧
 * @return 当前帧索引(0 - NUM_INFLIGHT_FRAME-1)
 */
void VK_BeginFrame(bool acquireImage)
{
	VKASSERT(!vk_context.inRenderFrame);

	//printf("bbb %s: %d %d\n", acquireImage?"true":"fals", vk_context.frameIndex, vk_context.swapchain.imageIndex);
	if(acquireImage)
	{
		// 获取当前帧渲染的交换链图像
		VK_WaitSwapchainImage();
		vk_context.renderPassStage = RSS_NONE;
	}
	else
	{
		VK_WaitFrameFence();
	}

	// 记录进入渲染帧
	vk_context.inRenderFrame = true;
    // 重置当前帧的描述符池
    VK_ResetDescriptorPool();
    // 重置并开始当前帧的命令缓冲区
    VK_BeginFrameCommandBuffer();
    // 发送将交换链图像布局转为附件布局命令
    VK_ResetSwapchainImageLayout(acquireImage);
    // 重置为使用初始渲染通道
    // 发送开始主渲染通道的命令
    //VK_BeginRenderPass();
    //return vk_context.frameIndex;
}

/**
 * 结束当前帧的渲染
 */
void VK_EndFrame(bool present)
{
	VKASSERT(vk_context.inRenderFrame);
	//printf("eee %s: %d %d\n", present?"true":"fals", vk_context.frameIndex, vk_context.swapchain.imageIndex);

    // 发送结束主渲染通道命令
    //VK_EndRenderPass();
    // 发送将交换链图像布局转为呈现布局命令
    VK_ChangeImageLayout(&vk_context.currentSwapchainImage, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 0, 0, vk_context.currentFrameCommandBuffer);
    // 结束当前使用的命令缓冲区
    VK_EndFrameCommandBuffer(present);
	// 记录离开渲染帧
	vk_context.inRenderFrame = false;
	if(present)
	{
		// 呈现
		VK_Present();
		// 切换下个帧
		VK_SwapBuffers();
	}
	else
	{
		// 切换下个帧
		VK_SwapBuffers();
	}
}

/**
 * 分配一个渲染管线布局
 */
VKHandle_t VK_AllocPipelineLayout(VKPipelineLayout_t **pipelineLayout)
{
	VKASSERT_THREAD;
    VKPTRLIST_ALLOC(VKPipelineLayout_t, vk_context.pipelineLayouts);

	if(pipelineLayout)
		*pipelineLayout = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个渲染管线
 */
VKHandle_t VK_AllocPipeline(VKPipeline_t **pipeline)
{
	VKASSERT_THREAD;
    VKPTRLIST_ALLOC(VKPipeline_t, vk_context.pipelines);

	if(pipeline)
		*pipeline = _vkc_value;
    return _vkc_index;
}

static bool IsDescriptorPoolCanCreateSet(VKDescriptorPool_t *descriptorPool, int numUniforms, int numSamplers)
{
    return (descriptorPool->usedDescriptorSets + 1 <= IDVK_MAX_DESCRIPTOR_POOL_SETS
        && descriptorPool->usedUniforms + numUniforms <= IDVK_DESCRIPTOR_POOL_SIZE_UBO
        && descriptorPool->usedSamplers + numSamplers <= IDVK_DESCRIPTOR_POOL_SIZE_SAMPLER
        );
}

static bool IsDescriptorPoolFull(VKDescriptorPool_t *descriptorPool, int numUniforms, int numSamplers)
{
    return (!descriptorPool || VK_NULL_HANDLE == descriptorPool->descriptorPool
        || descriptorPool->usedDescriptorSets + 1 > IDVK_MAX_DESCRIPTOR_POOL_SETS
        || descriptorPool->usedUniforms + numUniforms > IDVK_DESCRIPTOR_POOL_SIZE_UBO
        || descriptorPool->usedSamplers + numSamplers > IDVK_DESCRIPTOR_POOL_SIZE_SAMPLER
        );
}

/**
 * 分配一个描述符集
 */
VKHandle_t VK_AllocDescriptorSet(VkDescriptorSet **set, VkDescriptorPool *pool, int numUniforms, int numSamplers)
{
	VKASSERT_THREAD;
    VKDescriptorPool_t *descriptorPool = vk_context.currentDescriptorPool.num > 0 ? &VKQUEUE_CURRENT(VKDescriptorPool_t, vk_context.currentDescriptorPool) : NULL;
    if (IsDescriptorPoolFull(descriptorPool, numUniforms, numSamplers))
    {
        VKQUEUE_NEXT(VKDescriptorPool_t, vk_context.currentDescriptorPool);
        if (_vkc_isNew)
        {
            VK_CreateDescriptorPool(_vkc_value, numUniforms, numSamplers);
        }
        else
        {
            _vkc_value->usedDescriptorSets = 0;
            _vkc_value->usedUniforms = 0;
            _vkc_value->usedSamplers = 0;
            VKARRZERO(_vkc_value->descriptorSets);
        }
        descriptorPool = _vkc_value;
    }

	int index = descriptorPool->usedDescriptorSets;
    VkDescriptorSet *descriptorSet = &descriptorPool->descriptorSets[index];
    VKPTRZERO(descriptorSet);
	descriptorPool->usedDescriptorSets++;
    descriptorPool->usedUniforms += numUniforms;
    descriptorPool->usedSamplers += numSamplers;
	if(set)
	    *set = descriptorSet;
    if(pool)
        *pool = descriptorPool->descriptorPool;
    return vk_context.currentDescriptorPool.used * IDVK_MAX_DESCRIPTOR_POOL_SETS + index;
}

/*VKHandle_t VK_AllocStaticDescriptorSet(VkDescriptorSet **set, VkDescriptorPool *pool, int numUniforms, int numSamplers)
{
    VKASSERT_THREAD;
    VKDescriptorPool_t *descriptorPool = vk_context.currentStaticDescriptorPool.num > 0 ? &VKQUEUE_CURRENT(VKDescriptorPool_t, vk_context.currentStaticDescriptorPool) : NULL;
    if (IsDescriptorPoolFull(descriptorPool, numUniforms, numSamplers))
    {
        VKQUEUE_NEXT(VKDescriptorPool_t, vk_context.currentStaticDescriptorPool);
        if (_vkc_isNew)
        {
            VK_CreateDescriptorPool(_vkc_value, numUniforms, numSamplers);
        }
        else
        {
            _vkc_value->usedDescriptorSets = 0;
            _vkc_value->usedUniforms = 0;
            _vkc_value->usedSamplers = 0;
            VKZERO(_vkc_value->descriptorSets);
        }
        descriptorPool = _vkc_value;
    }

    int index = descriptorPool->usedDescriptorSets;
    VkDescriptorSet *descriptorSet = &descriptorPool->descriptorSets[index];
    VKPTRZERO(descriptorSet);
    descriptorPool->usedDescriptorSets++;
    descriptorPool->usedUniforms += numUniforms;
    descriptorPool->usedSamplers += numSamplers;
    if(set)
        *set = descriptorSet;
    if(pool)
        *pool = descriptorPool->descriptorPool;
    return vk_context.currentStaticDescriptorPool.used * IDVK_MAX_DESCRIPTOR_POOL_SETS + index;
}*/

/**
 * 分配一个着色器
 */
VKHandle_t VK_AllocShader(VkShaderModule **shaderModule)
{
	VKASSERT_THREAD;
    VKLIST_ALLOC(VkShaderModule, vk_context.shaders);
	if(shaderModule)
		*shaderModule = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个图像采样器
 */
VKHandle_t VK_AllocSampler(VkSampler **sampler)
{
	VKASSERT_THREAD;
    VKLIST_ALLOC(VkSampler, vk_context.samplers);
	if(sampler)
		*sampler = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个图像视图
 */
VKHandle_t VK_AllocImageView(VkImageView **imageView)
{
	VKASSERT_THREAD;
    VKLIST_ALLOC(VkImageView, vk_context.imageViews);
    if(imageView)
        *imageView = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个图像对象
 */
VKHandle_t VK_AllocImage(VKImage_t **image)
{
	VKASSERT_THREAD;
    VKPOOL2_ALLOC(VKImage_t, vk_context.images);

	if(image)
		*image = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个缓冲区对象
 */
VKHandle_t VK_AllocBuffer(VKBuffer_t **buffer)
{
	VKASSERT_THREAD;
    VKPOOL2_ALLOC(VKBuffer_t, vk_context.buffers);

	if(buffer)
		*buffer = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个栅栏
 */
VKHandle_t VK_AllocFence(VkFence **fence)
{
	VKASSERT_THREAD;
    VKLIST_ALLOC(VkFence, vk_context.fences);

	if(fence)
		*fence = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个命令池
 */
VKHandle_t VK_AllocCommandPool(VKCommandPool_t **commandPool)
{
	VKASSERT_THREAD;
    VKPTRLIST_ALLOC(VKCommandPool_t, vk_context.commandPools);

	if(commandPool)
		*commandPool = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个渲染通道
 */
VKHandle_t VK_AllocRenderPass(VKRenderPass_t **renderPass)
{
	VKASSERT_THREAD;
    VKPTRLIST_ALLOC(VKRenderPass_t, vk_context.renderPasses);

	if(renderPass)
		*renderPass = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个帧缓冲区
 */
VKHandle_t VK_AllocFramebuffer(VKFramebuffer_t **framebuffer)
{
	VKASSERT_THREAD;
    VKPTRLIST_ALLOC(VKFramebuffer_t, vk_context.framebuffers);

    if(framebuffer)
        *framebuffer = _vkc_value;
    return _vkc_index;
}

/**
 * 分配一个查询池
 */
VKHandle_t VK_AllocQueryPool(VKQueryPool_t **queryPool)
{
	VKASSERT_THREAD;
    VKPOOL2_ALLOC(VKQueryPool_t, vk_context.querys);

	if(queryPool)
		*queryPool = _vkc_value;
    return _vkc_index;
}

/**
 * 设置对象调试名称
 * @param objType 对象类型
 * @param handle 对象句柄
 * @param name 名称
 */
void VK_SetObjectName(int objType, uint64_t handle, const char* name)
{
    if (!vkSetDebugUtilsObjectNameEXT || !vk_context.initialized)
        return;

    VkDebugUtilsObjectNameInfoEXT createInfo;
    VKZERO(createInfo);
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
    createInfo.objectType = (VkObjectType)objType;
    createInfo.objectHandle = handle;
    createInfo.pObjectName = name;
    vkSetDebugUtilsObjectNameEXT(vk_context.device, &createInfo);

    if (vk_initParms.setDebugInfoName > 1)
        Sys_Printf("Vulkan object %s %s: 0x%llx\n", VK_EnumToName_VkObjectType((VkObjectType)objType), name, (unsigned long long)handle);
}

void VK_DebugObjects()
{
#define SET_DEBUG_NAME(type, obj, name) VK_SetObjectName(VK_OBJECT_TYPE_##type, (uint64_t)vk_context.obj, name)
#define SET_DEBUG_VNAME(type, obj, ...) { snprintf(buffer, sizeof(buffer), __VA_ARGS__); VK_SetObjectName(VK_OBJECT_TYPE_##type, (uint64_t)vk_context.obj, buffer); }
    char buffer[256];

    SET_DEBUG_NAME(INSTANCE, instance.instance, "main::instance");
    SET_DEBUG_NAME(PHYSICAL_DEVICE, physicalDevice.physicalDevice, "main::physicalDevice");
    SET_DEBUG_NAME(DEVICE, device, "main::device");
    SET_DEBUG_NAME(QUEUE, transferQueue.queue, "main::transferQueue");
    SET_DEBUG_NAME(QUEUE, graphicsQueue.queue, "main::graphicsQueue");
    SET_DEBUG_NAME(RENDER_PASS, renderPass.renderPass, "main::renderPass");
    SET_DEBUG_NAME(RENDER_PASS, loadRenderPass.renderPass, "main::loadRenderPass");
    SET_DEBUG_NAME(COMMAND_POOL, commandPool.commandPool, "main::commandPool");
    SET_DEBUG_NAME(SWAPCHAIN_KHR, swapchain.swapchain, "main::swapchain");
    for (int i = 0; i < vk_context.swapchain.numImages; i++)
    {
        SET_DEBUG_VNAME(FRAMEBUFFER, swapchain.framebuffers[i].framebuffer, "main::swapchain::framebuffer%d", i);
        SET_DEBUG_VNAME(FRAMEBUFFER, swapchain.loadFramebuffers[i].framebuffer, "main::swapchain::loadFramebuffer%d", i);
        SET_DEBUG_VNAME(IMAGE, swapchain.framebuffers[i].image.image, "main::swapchain::image%d", i);
        SET_DEBUG_VNAME(IMAGE_VIEW, swapchain.framebuffers[i].image.imageView, "main::swapchain::imageView%d", i);
        SET_DEBUG_VNAME(IMAGE, swapchain.framebuffers[i].depthStencilImage.image, "main::swapchain::depthStencilImageView%d", i);
        SET_DEBUG_VNAME(IMAGE_VIEW, swapchain.framebuffers[i].depthStencilImage.imageView, "main::swapchain::depthStencilImage%d", i);
        if (VK_NULL_HANDLE != vk_context.swapchain.framebuffers[i].msaaImage.image)
            SET_DEBUG_VNAME(IMAGE, swapchain.framebuffers[i].msaaImage.image, "main::swapchain::MSAA_image%d", i);
        if (VK_NULL_HANDLE != vk_context.swapchain.framebuffers[i].msaaImage.imageView)
            SET_DEBUG_VNAME(IMAGE_VIEW, swapchain.framebuffers[i].msaaImage.imageView, "main::swapchain::MSAA_imageView%d", i);
        if (VK_NULL_HANDLE != vk_context.swapchain.framebuffers[i].msaaDepthStencilImage.image)
            SET_DEBUG_VNAME(IMAGE, swapchain.framebuffers[i].msaaDepthStencilImage.image, "main::swapchain::MSAA_depthStencilImageView%d", i);
        if (VK_NULL_HANDLE != vk_context.swapchain.framebuffers[i].msaaDepthStencilImage.imageView)
            SET_DEBUG_VNAME(IMAGE_VIEW, swapchain.framebuffers[i].msaaDepthStencilImage.imageView, "main::swapchain::MSAA_depthStencilImage%d", i);

        SET_DEBUG_VNAME(SEMAPHORE, renderFinishedSemaphores[i], "main::renderFinishedSemaphore%d", i);
    }
    for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
    {
        SET_DEBUG_VNAME(SEMAPHORE, imageAvailableSemaphores[i], "main::imageAvailableSemaphore%d", i);
        SET_DEBUG_VNAME(COMMAND_BUFFER, commandPool.commandBuffers[i].commandBuffer, "main::commandBuffer%d", i);
        SET_DEBUG_VNAME(FENCE, inFlightFences[i].fence, "main::fence%d", i);
    }
}

/**
 * 检查物理设备是否支持扩展
 * @param name 扩展名
 */
bool VK_IsDeviceExtensionSupported(const char *name)
{
    for (int i = 0; i < vk_context.physicalDevice.numExtensions; i++)
    {
        if (strcmp(name, vk_context.physicalDevice.extensions[i]) == 0)
            return true;
    }
    return false;
}

/**
 * 检查实例是否支持扩展
 * @param name 扩展名
 */
bool VK_IsInstanceExtensionSupported(const char *name)
{
	for (int i = 0; i < vk_context.instance.numExtensions; i++)
	{
		if (strcmp(name, vk_context.instance.extensions[i]) == 0)
			return true;
	}
	return false;
}

void VK_EnableDynamicRendering(bool on) {
    if (vk_context.dynamicRendering)
        vk_context.inDynamicRendering = on;
}

int VK_IsImageFormatSupported(VkFormat format, VkImageTiling tiling, VkFormatFeatureFlags features)
{
    VkFormatProperties prop;
    vkGetPhysicalDeviceFormatProperties(vk_context.physicalDevice.physicalDevice, format, &prop);

    char linearFeatures[256];
    char optimalFeatures[256];
    char bufferFeatures[256];
    snprintf(linearFeatures, sizeof(linearFeatures), "%s",  VK_BitToName_VkFormatFeatureFlagBits(prop.linearTilingFeatures));
    snprintf(optimalFeatures, sizeof(optimalFeatures), "%s",  VK_BitToName_VkFormatFeatureFlagBits(prop.optimalTilingFeatures));
    snprintf(bufferFeatures, sizeof(bufferFeatures), "%s",  VK_BitToName_VkFormatFeatureFlagBits(prop.bufferFeatures));
    Sys_Printf("Format %s: linear tiling=%s, optimal tiling=%s, buffer=%s\n", VK_EnumToName_VkFormat(format), linearFeatures, optimalFeatures, bufferFeatures);

    if (tiling == VK_IMAGE_TILING_OPTIMAL)
        return prop.optimalTilingFeatures & features;
    else if (tiling == VK_IMAGE_TILING_LINEAR)
        return prop.linearTilingFeatures & features;
    else
        return -1;
}

void VK_DestroyDebugUtilsMessenger()
{
	if (VK_NULL_HANDLE != vk_context.debugMessenger)
	{
		vkDestroyDebugUtilsMessengerEXT(vk_context.instance.instance, vk_context.debugMessenger, VKCONTEXT_ALLOCATOR);
		vk_context.debugMessenger = VK_NULL_HANDLE;
	}
}

static VkBool32 VK_DebugUtilsMessengerCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageTypes, const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData, void *pUserData)
{
	return VK_FALSE;
}

void VK_CreateDebugUtilsMessenger(int messageSeverity, int messageType, void *callback, void *data)
{
	if (!vkCreateDebugUtilsMessengerEXT)
		return;

	VkDebugUtilsMessengerCreateInfoEXT createInfo;
	VKZERO(createInfo);
	createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
	createInfo.messageSeverity = messageSeverity > 0 ? (VkDebugUtilsMessageSeverityFlagsEXT)messageSeverity : VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
	createInfo.messageType = messageType > 0 ? (VkDebugUtilsMessageTypeFlagsEXT)messageType : VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
	createInfo.pfnUserCallback = callback ? (PFN_vkDebugUtilsMessengerCallbackEXT)callback : (PFN_vkDebugUtilsMessengerCallbackEXT)&VK_DebugUtilsMessengerCallback;
	createInfo.pUserData = data;

	VkResult result = vkCreateDebugUtilsMessengerEXT(vk_context.instance.instance, &createInfo, VKCONTEXT_ALLOCATOR, &vk_context.debugMessenger);
    HANDLE_VK_ERROR_RETURN(result, "vkCreateDebugUtilsMessengerEXT");
}

/**
 * 创建查询池对象
 * @param query 返回查询池对象
 * @param queryType 查询池类型
 * @param num 每帧的数量
 */
void VK_CreateQueryPool(VKQueryPool_t *query, int queryType, int num)
{
	VKASSERT(num > 0);

	VkQueryPoolCreateInfo createInfo;
	VKZERO(createInfo);
	createInfo.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
	createInfo.queryType = (VkQueryType)queryType;
	createInfo.queryCount = num;

	VkQueryPool queryPool;
	VkResult result = vkCreateQueryPool(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &queryPool);
    HANDLE_VK_ERROR_EXIT(result, "vkCreateQueryPool");

	query->queryPool = queryPool;
	query->numQuery = num;
	query->usedQuery = 0;

	//vkResetQueryPool(vk_context.device, query->queryPool, 0, query->numQuery * NUM_INFLIGHT_FRAME);
}

/**
 * 在当前命令缓冲区设置视口
 */
void VK_Viewport(int x, int y, int width, int height, float minZ, float maxZ)
{
    VkViewport viewport;
    VKZERO(viewport);
    viewport.x = (float)x;
    viewport.y = (float)y;
    viewport.width = (float)width;
    viewport.height = (float)height;
    viewport.minDepth = minZ;
    viewport.maxDepth = maxZ;
    vkCmdSetViewport(vk_context.currentFrameCommandBuffer, 0, 1, &viewport);
}

/**
 * 在当前命令缓冲区设置裁剪区
 */
void VK_Scissor(int x, int y, int width, int height)
{
    VkRect2D scissor;
    VKZERO(scissor);
    scissor.offset.x = x;
    scissor.offset.y = y;
    scissor.extent.width = width;
    scissor.extent.height = height;
    vkCmdSetScissor(vk_context.currentFrameCommandBuffer, 0, 1, &scissor);
}

/**
 * 在当前命令缓冲区设置线宽度
 */
void VK_LineWidth(float lineWidth)
{
    vkCmdSetLineWidth(vk_context.currentFrameCommandBuffer, lineWidth);
}

/**
 * 在当前命令缓冲区设置深度边界
 */
void VK_DepthBounds(float minz, float maxz)
{
    vkCmdSetDepthBounds(vk_context.currentFrameCommandBuffer, minz, maxz);
}

/**
 * 在当前命令缓冲区设置深度偏移
 */
void VK_PolygonOffset(float factor, float units)
{
    vkCmdSetDepthBias(vk_context.currentFrameCommandBuffer, units, 0.0f, factor);
}

/**
 * 在当前命令缓冲区设置面的模版掩码
 * @param face 面向
 * @param mask 掩码
 */
void VK_StencilMaskSeparate(int face, unsigned int mask)
{
    vkCmdSetStencilWriteMask(vk_context.currentFrameCommandBuffer, (VkStencilFaceFlags)face, mask);
}

/**
 * 在当前命令缓冲区设置模版两面的掩码
 * @param mask 掩码
 */
void VK_StencilMask(unsigned int mask)
{
    vkCmdSetStencilWriteMask(vk_context.currentFrameCommandBuffer, VK_STENCIL_FACE_FRONT_AND_BACK, mask);
}

/**
 * 在当前命令缓冲区设置模版面的比较参考值
 * @param face 面向
 * @param ref 比较参考值
 * @param mask 比较掩码
 */
void VK_StencilFuncSeparate(int face, int ref, int mask)
{
    vkCmdSetStencilReference(vk_context.currentFrameCommandBuffer, (VkStencilFaceFlags)face, ref);
    vkCmdSetStencilCompareMask(vk_context.currentFrameCommandBuffer, (VkStencilFaceFlags)face, mask);
}

/**
 * 在当前命令缓冲区设置模版两面的比较参考值
 * @param ref 比较参考值
 * @param mask 比较掩码
 */
void VK_StencilFunc(int ref, int mask)
{
    vkCmdSetStencilReference(vk_context.currentFrameCommandBuffer, VK_STENCIL_FACE_FRONT_AND_BACK, ref);
    vkCmdSetStencilCompareMask(vk_context.currentFrameCommandBuffer, VK_STENCIL_FACE_FRONT_AND_BACK, mask);
}

/**
 * 开始查询
 * @param query 查询池对象
 * @param offset 起始索引
 * @param precise 是否计数
 */
int VK_BeginQuery(VKQueryPool_t *query, int offset, bool precise)
{
    const bool useNew = offset == -1;

    if (useNew)
        offset = query->usedQuery;
    if (offset >= query->numQuery)
        return -1;

	VkQueryControlFlags flags = precise ? VK_QUERY_CONTROL_PRECISE_BIT : 0;
    vkCmdBeginQuery(vk_context.currentFrameCommandBuffer, query->queryPool, offset, flags);

    if (useNew)
        query->numQuery++;

    return offset;
}

/**
 * 结束查询
 * @param query 查询池对象
 * @param offset 起始索引
 */
void VK_EndQuery(VKQueryPool_t *query, int offset)
{
    if (offset == -1)
        offset = query->usedQuery;
    if (offset >= query->numQuery)
        return;

	vkCmdEndQuery(vk_context.currentFrameCommandBuffer, query->queryPool, offset);
}

/**
 * 获取查询结果(必须等待CPU同步后执行)
 * @param query 查询池对象
 * @param offset 起始索引
 * @param num 查询数量
 * @param ret 返回数据(总是uint64_t)
 */
void VK_GetQueryResult(VKQueryPool_t *query, int offset, int num, uint64_t *ret)
{
	if(num == 0)
		return;
	
	vkGetQueryPoolResults(vk_context.device, query->queryPool, offset, num, num * sizeof(uint64_t), ret, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT /*| VK_QUERY_RESULT_WITH_AVAILABILITY_BIT*/ | VK_QUERY_RESULT_WAIT_BIT);
}

/**
 * 拷贝查询结果到缓冲区(必须等待CPU同步后执行)
 * @param query 查询池对象
 * @param offset 起始索引
 * @param num 查询数量
 * @param buffer 返回数据(总是uint64_t)
 */
void VK_CopyQueryResult(VKQueryPool_t *query, int offset, int num, VKBuffer_t *buffer, int bufferOffset)
{
    if(num == 0)
        return;

    vkCmdCopyQueryPoolResults(vk_context.currentFrameCommandBuffer, query->queryPool, offset, num, buffer->buffer, bufferOffset, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT /*| VK_QUERY_RESULT_WITH_AVAILABILITY_BIT*/ | VK_QUERY_RESULT_WAIT_BIT);
}

/**
 * 在当前命令缓冲区绘制数组
 * @param first 顶点偏移
 * @param count 顶点数量
 */
void VK_DrawArrays(int first, int count)
{
    vkCmdDraw(vk_context.currentFrameCommandBuffer, count, 1, first, 0);
}

/**
 * 在当前命令缓冲区按索引绘制
 * @param count 索引数量
 */
void VK_DrawElements(int count)
{
    vkCmdDrawIndexed(vk_context.currentFrameCommandBuffer, count, 1, 0, 0, 0);
}

/**
 * 在当前命令缓冲区按索引绘制
 * @param buffer
 * @param count
 * @param type 索引元素类型
 * @param offset
 */
void VK_DrawElements2(const VKBuffer_t *buffer, int count, int type, int offset)
{
    vkCmdBindIndexBuffer(vk_context.currentFrameCommandBuffer, buffer->buffer, offset, (VkIndexType)type);
    vkCmdDrawIndexed(vk_context.currentFrameCommandBuffer, count, 1, 0, 0, 0);
}

/**
 * 交换句柄a和b指向的缓冲区
 * @param a
 * @param b
 */
void VK_SwapBuffer(VKHandle_t a, VKHandle_t b)
{
    VKPTRSWAP(VKBuffer_t, vk_context.buffers.list[a], vk_context.buffers.list[b])
}

/**
 * 交换句柄a和b指向的图像
 * @param a
 * @param b
 */
void VK_SwapImage(VKHandle_t a, VKHandle_t b)
{
    VKPTRSWAP(VKImage_t, vk_context.images.list[a], vk_context.images.list[b])
}

/**
 * 移动句柄src指向的缓冲区到dst, 并清空src缓冲区(用于保证源内存地址不变)
 * @param src 源
 * @param dst 目标
 */
void VK_MoveBuffer(VKHandle_t src, VKHandle_t dst)
{
    // src and dst must allocated
    VKASSERT (VKPOOL_SLOT_NOT_EMPTY(VKBuffer_t, vk_context.buffers, src));
    VKASSERT (VKPOOL_SLOT_NOT_EMPTY(VKBuffer_t, vk_context.buffers, dst));

    memcpy( vk_context.buffers.list[dst], vk_context.buffers.list[src], sizeof(*vk_context.buffers.list[src]));
    VKPTRZERO(vk_context.buffers.list[src]);
}

/**
 * 移动句柄src指向的图像到dst, 并清空src图像(用于保证源内存地址不变)
 * @param src 源
 * @param dst 目标
 */
void VK_MoveImage(VKHandle_t src, VKHandle_t dst)
{
    // src and dst must allocated
    VKASSERT (VKPOOL_SLOT_NOT_EMPTY(VKImage_t, vk_context.images, src));
    VKASSERT (VKPOOL_SLOT_NOT_EMPTY(VKImage_t, vk_context.images, dst));

    memcpy( vk_context.images.list[dst], vk_context.images.list[src], sizeof(*vk_context.images.list[src]));
    VKPTRZERO(vk_context.images.list[src]);
}

/**
 * 清空当前渲染通道的帧缓冲区的颜色附件
 */
void VK_ClearColor(float r, float g, float b, float a)
{
    VkClearAttachment clearAttachment;
    VKZERO(clearAttachment);

    clearAttachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    clearAttachment.colorAttachment = 0;
    clearAttachment.clearValue.color.float32[0] = r;
    clearAttachment.clearValue.color.float32[1] = g;
    clearAttachment.clearValue.color.float32[2] = b;
    clearAttachment.clearValue.color.float32[3] = a;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = 0;
    clearRect.rect.offset.y = 0;
    clearRect.rect.extent.width = vk_context.swapchain.width;
    clearRect.rect.extent.height = vk_context.swapchain.height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, 1, &clearAttachment, 1, &clearRect);
}

/**
 * 清空当前渲染通道的帧缓冲区的颜色附件(指定范围)
 */
void VK_ClearColor2(float r, float g, float b, float a, int x, int y, int width, int height)
{
    VkClearAttachment clearAttachment;
    VKZERO(clearAttachment);

    clearAttachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    clearAttachment.colorAttachment = 0;
    clearAttachment.clearValue.color.float32[0] = r;
    clearAttachment.clearValue.color.float32[1] = g;
    clearAttachment.clearValue.color.float32[2] = b;
    clearAttachment.clearValue.color.float32[3] = a;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = x;
    clearRect.rect.offset.y = y;
    clearRect.rect.extent.width = width;
    clearRect.rect.extent.height = height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, 1, &clearAttachment, 1, &clearRect);
}

/**
 * 清空当前渲染通道的帧缓冲区的深度附件
 */
void VK_ClearDepth(float depth)
{
    VkClearAttachment clearAttachment;
    VKZERO(clearAttachment);

    clearAttachment.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    clearAttachment.clearValue.depthStencil.depth = depth;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = 0;
    clearRect.rect.offset.y = 0;
    clearRect.rect.extent.width = vk_context.swapchain.width;
    clearRect.rect.extent.height = vk_context.swapchain.height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, 1, &clearAttachment, 1, &clearRect);
}

/**
 * 清空当前渲染通道的帧缓冲区的深度附件(指定范围)
 */
void VK_ClearDepth2(float depth, int x, int y, int width, int height)
{
    VkClearAttachment clearAttachment;
    VKZERO(clearAttachment);

    clearAttachment.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    clearAttachment.clearValue.depthStencil.depth = depth;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = x;
    clearRect.rect.offset.y = y;
    clearRect.rect.extent.width = width;
    clearRect.rect.extent.height = height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, 1, &clearAttachment, 1, &clearRect);
}

/**
 * 清空当前渲染通道的帧缓冲区的模版附件
 */
void VK_ClearStencil(int stencil)
{
    VkClearAttachment clearAttachment;
    VKZERO(clearAttachment);

    clearAttachment.aspectMask = VK_IMAGE_ASPECT_STENCIL_BIT;
    clearAttachment.clearValue.depthStencil.depth = stencil;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = 0;
    clearRect.rect.offset.y = 0;
    clearRect.rect.extent.width = vk_context.swapchain.width;
    clearRect.rect.extent.height = vk_context.swapchain.height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, 1, &clearAttachment, 1, &clearRect);
}

/**
 * 清空当前渲染通道的帧缓冲区的模版附件(指定范围)
 */
void VK_ClearStencil2(int stencil, int x, int y, int width, int height)
{
    VkClearAttachment clearAttachment;
    VKZERO(clearAttachment);

    clearAttachment.aspectMask = VK_IMAGE_ASPECT_STENCIL_BIT;
    clearAttachment.clearValue.depthStencil.depth = stencil;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = x;
    clearRect.rect.offset.y = y;
    clearRect.rect.extent.width = width;
    clearRect.rect.extent.height = height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, 1, &clearAttachment, 1, &clearRect);
}

/**
 * 清空当前渲染通道的帧缓冲区的深度和模版附件
 */
void VK_ClearDepthStencil(float depth, int stencil)
{
    VkClearAttachment clearAttachment;
    VKZERO(clearAttachment);

    clearAttachment.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    clearAttachment.clearValue.depthStencil.depth = depth;
    clearAttachment.clearValue.depthStencil.stencil = stencil;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = 0;
    clearRect.rect.offset.y = 0;
    clearRect.rect.extent.width = vk_context.swapchain.width;
    clearRect.rect.extent.height = vk_context.swapchain.height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, 1, &clearAttachment, 1, &clearRect);
}

/**
 * 清空当前渲染通道的帧缓冲区的深度和模版附件(指定范围)
 */
void VK_ClearDepthStencil2(float depth, int stencil, int x, int y, int width, int height)
{
    VkClearAttachment clearAttachment;
    VKZERO(clearAttachment);

    clearAttachment.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    clearAttachment.clearValue.depthStencil.depth = depth;
    clearAttachment.clearValue.depthStencil.stencil = stencil;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = x;
    clearRect.rect.offset.y = y;
    clearRect.rect.extent.width = width;
    clearRect.rect.extent.height = height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, 1, &clearAttachment, 1, &clearRect);
}

/**
 * 清空当前渲染通道的帧缓冲区的附件
 */
void VK_Clear(int mask, float r, float g, float b, float a, float depth, int stencil)
{
    VkClearAttachment clearAttachments[2];
    VKZERO(clearAttachments);
    int numClearAttachments = 0;

    if (mask & VK_IMAGE_ASPECT_COLOR_BIT)
    {
        clearAttachments[numClearAttachments].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        clearAttachments[numClearAttachments].colorAttachment = 0;
        clearAttachments[numClearAttachments].clearValue.color.float32[0] = r;
        clearAttachments[numClearAttachments].clearValue.color.float32[1] = g;
        clearAttachments[numClearAttachments].clearValue.color.float32[2] = b;
        clearAttachments[numClearAttachments].clearValue.color.float32[3] = a;
        numClearAttachments++;
    }

    int depthStencilMask = mask & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT);
    if (depthStencilMask)
    {
        if (depthStencilMask & VK_IMAGE_ASPECT_DEPTH_BIT)
        {
            clearAttachments[numClearAttachments].aspectMask |= VK_IMAGE_ASPECT_DEPTH_BIT;
            clearAttachments[numClearAttachments].clearValue.depthStencil.depth = depth;
        }
        if (depthStencilMask & VK_IMAGE_ASPECT_STENCIL_BIT)
        {
            clearAttachments[numClearAttachments].aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
            clearAttachments[numClearAttachments].clearValue.depthStencil.stencil = stencil;
        }
        numClearAttachments++;
    }

    if (numClearAttachments == 0)
        return;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = 0;
    clearRect.rect.offset.y = 0;
    clearRect.rect.extent.width = vk_context.swapchain.width;
    clearRect.rect.extent.height = vk_context.swapchain.height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, numClearAttachments, clearAttachments, 1, &clearRect);
}

void VK_ClearSwapchainColorImage(float r, float g, float b, float a)
{
    VkCommandBuffer cmd = vk_context.currentFrameCommandBuffer;

    VK_ChangeImageLayout(&vk_context.currentSwapchainImage, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, IFC_SRC_AT_TOP, cmd);

    VkImageSubresourceRange subresourceRange;
    VKZERO(subresourceRange);
    subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    subresourceRange.baseMipLevel = 0;
    subresourceRange.levelCount = 1;
    subresourceRange.baseArrayLayer = 0;
    subresourceRange.layerCount = 1;

	VkClearColorValue clearValue;
	VKZERO(clearValue);
    clearValue.float32[0] = r;
    clearValue.float32[1] = g;
    clearValue.float32[2] = b;
    clearValue.float32[3] = a;

	vkCmdClearColorImage(cmd, vk_context.currentSwapchainImage.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clearValue, 1, &subresourceRange);

    VK_ChangeImageLayout(&vk_context.currentSwapchainImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, IFC_DST_AT_TOP, cmd);
}

/**
 * 清空当前渲染通道的帧缓冲区的附件(指定范围)
 */
void VK_Clear2(int mask, float r, float g, float b, float a, float depth, int stencil, int x, int y, int width, int height)
{
    VkClearAttachment clearAttachments[2];
    VKARRZERO(clearAttachments);
    int numClearAttachments = 0;

    if (mask & VK_IMAGE_ASPECT_COLOR_BIT)
    {
        clearAttachments[numClearAttachments].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        clearAttachments[numClearAttachments].colorAttachment = 0;
        clearAttachments[numClearAttachments].clearValue.color.float32[0] = r;
        clearAttachments[numClearAttachments].clearValue.color.float32[1] = g;
        clearAttachments[numClearAttachments].clearValue.color.float32[2] = b;
        clearAttachments[numClearAttachments].clearValue.color.float32[3] = a;
        numClearAttachments++;
    }

    int depthStencilMask = mask & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT);
    if (depthStencilMask)
    {
        if (depthStencilMask & VK_IMAGE_ASPECT_DEPTH_BIT)
        {
            clearAttachments[numClearAttachments].aspectMask |= VK_IMAGE_ASPECT_DEPTH_BIT;
            clearAttachments[numClearAttachments].clearValue.depthStencil.depth = depth;
        }
        if (depthStencilMask & VK_IMAGE_ASPECT_STENCIL_BIT)
        {
            clearAttachments[numClearAttachments].aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
            clearAttachments[numClearAttachments].clearValue.depthStencil.stencil = stencil;
        }
        numClearAttachments++;
    }

    if (numClearAttachments == 0)
        return;

    VkClearRect clearRect;
    VKZERO(clearRect);
    clearRect.rect.offset.x = x;
    clearRect.rect.offset.y = y;
    clearRect.rect.extent.width = width;
    clearRect.rect.extent.height = height;
    clearRect.baseArrayLayer = 0;
    clearRect.layerCount = 1;

    vkCmdClearAttachments(vk_context.currentFrameCommandBuffer, numClearAttachments, clearAttachments, 1, &clearRect);
}

/**
 * 清空当前帧的交换链缓冲区附件
 */
void VK_ClearSwapchainAttachments()
{
    VK_Clear(VK_IMAGE_ASPECT_COLOR_BIT | VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 128);
}

/**
 * 重置查询池(必须在命令记录时执行, 并且渲染通道未开始)
 * @param query 查询池
 */
void VK_ResetQueryPool(VKQueryPool_t *query)
{
	vkCmdResetQueryPool(vk_context.currentFrameCommandBuffer, query->queryPool, 0, query->numQuery);
    query->usedQuery = 0;
}

/**
 * 创建渲染管线缓存
 * @param data 数据(可为空)
 * @param size 数据大小
 */
void VK_CreatePipelineCache(const void *data, int size)
{
	VkPipelineCacheCreateInfo createInfo;
	VKZERO(createInfo);
	createInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
	createInfo.initialDataSize = size;
	createInfo.pInitialData = data;

	VkResult result = vkCreatePipelineCache(vk_context.device, &createInfo, VKCONTEXT_ALLOCATOR, &vk_context.pipelineCache);
    HANDLE_VK_ERROR_RETURN(result, "vkCreatePipelineCache");
}

/**
 * 读取渲染管线缓存
 * @param data 返回数据
 */
int VK_GetPipelineCacheData(void **data)
{
	if(VK_NULL_HANDLE == vk_context.pipelineCache)
		return -1;

	size_t size = 0;
	vkGetPipelineCacheData(vk_context.device, vk_context.pipelineCache, &size, NULL);
	
	if(size == 0)
		return 0;

	void *ptr = VKMALLOCT(size, VK_GetPipelineCacheData);
	vkGetPipelineCacheData(vk_context.device, vk_context.pipelineCache, &size, ptr);
	*data = ptr;

	return (int)size;
}

/**
 * 返回Vulkan的内存分配器
 */
VkAllocationCallbacks * VK_GetAllocator()
{
    return VKCONTEXT_ALLOCATOR;
}

/**
 * 销毁全局全部采样器
 */
static void VK_DestroySamplers()
{
    VKLIST_FOREACH(VkSampler, vk_context.samplers, i)
    {
        vkDestroySampler(vk_context.device, vk_context.samplers.list[i], VKCONTEXT_ALLOCATOR);
    }

    VKLIST_FREE(VkSampler, vk_context.samplers);
}

/**
 * 销毁全局全部图像视图
 */
static void VK_DestroyImageViews()
{
    VKLIST_FOREACH(VkImageView, vk_context.imageViews, i)
    {
        vkDestroyImageView(vk_context.device, vk_context.imageViews.list[i], VKCONTEXT_ALLOCATOR);
    }

    VKLIST_FREE(VkImageView, vk_context.imageViews);
}

/**
 * 销毁管线缓存
 */
static void VK_DestroyPipelineCache()
{
	if(VK_NULL_HANDLE != vk_context.pipelineCache)
		vkDestroyPipelineCache(vk_context.device, vk_context.pipelineCache, VKCONTEXT_ALLOCATOR);
}

/**
 * 销毁全局全部栅栏
 */
static void VK_DestroyFences()
{
    VKLIST_FOREACH(VkFence, vk_context.fences, i)
    {
        vkDestroyFence(vk_context.device, vk_context.fences.list[i], VKCONTEXT_ALLOCATOR);
    }

    VKLIST_FREE(VkFence, vk_context.fences);
}

/**
 * 销毁全局全部渲染通道
 */
static void VK_DestroyRenderPasses()
{
    VKPTRLIST_FOREACH(VKRenderPass_t, vk_context.renderPasses, i)
    {
        vkDestroyRenderPass(vk_context.device, vk_context.renderPasses.list[i]->renderPass, VKCONTEXT_ALLOCATOR);
    }

    VKPTRLIST_FREE(VKRenderPass_t, vk_context.renderPasses);
}

/**
 * 销毁全局全部帧缓冲区
 */
static void VK_DestroyFramebuffers()
{
    VKPTRLIST_FOREACH(VKFramebuffer_t, vk_context.framebuffers, i)
    {
        vkDestroyFramebuffer(vk_context.device, vk_context.framebuffers.list[i]->framebuffer, VKCONTEXT_ALLOCATOR);
    }

    VKPTRLIST_FREE(VKFramebuffer_t, vk_context.framebuffers);
}

/**
 * 销毁栅栏
 */
static void VK_DestroyFence(VKFence_t *fence)
{
	if (VK_NULL_HANDLE != fence->fence)
		vkDestroyFence(vk_context.device, fence->fence, VKCONTEXT_ALLOCATOR);
    VKPTRZERO(fence);
}

/**
 * 销毁信号量对
 */
static void VK_DestroySemaphorePair(VKSemaphorePair_t *pair)
{
	for (int i = 0; i < SEMT_TOTAL; i++) {
		if(VK_NULL_HANDLE != pair->semaphores[i])
			vkDestroySemaphore(vk_context.device, pair->semaphores[i], VKCONTEXT_ALLOCATOR);
	}
    VKPTRZERO(pair);
}

/**
 * 销毁命令缓冲区
 */
static void VK_DestroyCommandBuffer(VKCommandBuffer_t *commandBuffer)
{
	VK_DestroyFence(&commandBuffer->fence);
	VK_DestroySemaphorePair(&commandBuffer->semaphore);
}

/**
 * 销毁命令池
 */
static void VK_DestroyCommandPool(VKCommandPool_t *commandPool)
{
    if (VK_NULL_HANDLE != commandPool->commandPool)
        vkDestroyCommandPool(vk_context.device, commandPool->commandPool, VKCONTEXT_ALLOCATOR);

    for (int i = 0; i < COUNT_OF(commandPool->commandBuffers); i++)
    {
    	VK_DestroyCommandBuffer(&commandPool->commandBuffers[i]);
    }
    VKPTRZERO(commandPool);
}

/**
 * 销毁全局全部命令池
 */
static void VK_DestroyCommandPools()
{
    VKPTRLIST_FOREACH(VKCommandPool_t, vk_context.commandPools, i)
    {
        VK_DestroyCommandPool(vk_context.commandPools.list[i]);
    }

    VKPTRLIST_FREE(VKCommandPool_t, vk_context.commandPools);
}

/**
 * 销毁全局全部着色器
 */
static void VK_DestroyShaders()
{
    VKLIST_FOREACH(VkShaderModule, vk_context.shaders, i)
    {
        vkDestroyShaderModule(vk_context.device, vk_context.shaders.list[i], VKCONTEXT_ALLOCATOR);
    }

    VKLIST_FREE(VkShaderModule, vk_context.shaders);
}

/**
 * 销毁全局命令池和命令缓冲区
 */
static void VK_DestroyCommands()
{
    VK_DestroyCommandPool(&vk_context.commandPool);

    VKZERO(vk_context.commandPool);
}

/**
 * 销毁全局描述符池和描述符集
 */
static void VK_DestroyDescriptors()
{
	for(int m = 0; m < NUM_INFLIGHT_FRAME; m++)
	{
	    VKQUEUE_FOREACH(VKDescriptorPool_t, vk_context.descriptorPools[m], i)
	    {
	        vkDestroyDescriptorPool(vk_context.device, vk_context.descriptorPools[m].list[i].descriptorPool, VKCONTEXT_ALLOCATOR);
	    }

        VKQUEUE_FREE(VKDescriptorPool_t, vk_context.descriptorPools[m]);
	}

    VKARRZERO(vk_context.descriptorPools);
}

/**
 * 销毁全局信号量
 */
static void VK_DestroySemaphores()
{
	for(int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		if (VK_NULL_HANDLE != vk_context.imageAvailableSemaphores[i])
		{
			vkDestroySemaphore(vk_context.device, vk_context.imageAvailableSemaphores[i], VKCONTEXT_ALLOCATOR);
			vk_context.imageAvailableSemaphores[i] = VK_NULL_HANDLE;
		}
	}
	for(int i = 0; i < vk_context.swapchain.numImages; i++)
	{
		if (VK_NULL_HANDLE != vk_context.renderFinishedSemaphores[i])
		{
			vkDestroySemaphore(vk_context.device, vk_context.renderFinishedSemaphores[i], VKCONTEXT_ALLOCATOR);
			vk_context.renderFinishedSemaphores[i] = VK_NULL_HANDLE;
		}
	}

	VKFREE2(VkSemaphore, vk_context.imageAvailableSemaphores);
	VKFREE2(VkSemaphore, vk_context.renderFinishedSemaphores);

    VKLIST_FREE(VKSemaphorePair_t, vk_context.commandSubmitSemaphorePairs);
}

/**
 * 销毁全局栅栏
 */
static void VK_DestroyInFlightFences()
{
	for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
	{
		VK_DestroyFence(&vk_context.inFlightFences[i]);
	}
}

/**
 * 销毁全局逻辑设备
 */
static void VK_DestroyDevice()
{
    if (VK_NULL_HANDLE != vk_context.device)
    {
        vkDestroyDevice(vk_context.device, VKCONTEXT_ALLOCATOR);
        vk_context.device = VK_NULL_HANDLE;
    }
}

/**
 * 销毁物理设备
 */
static void VK_DestroyPhysicalDevice(VKPhysicalDevice_t *pd)
{
	if (VK_NULL_HANDLE != pd->physicalDevice)
	{
		pd->physicalDevice = VK_NULL_HANDLE;

		VKPTRARRAY_FREE2(char, pd->extensions, pd->numExtensions);
		VKPTRARRAY_FREE2(char, pd->validationLayers, pd->numValidationLayers);
		VKARRAY_FREE2(VkQueueFamilyProperties, pd->queueFamilyProperties, pd->numQueueFamilyProperties);
	}
}

/**
 * 销毁全部物理设备
 */
static void VK_DestroyPhysicalDevices()
{
	for (int i = 0; i < vk_context.numPhysicalDevices; i++)
	{
		VK_DestroyPhysicalDevice(&vk_context.physicalDevices[i]);
	}
	VKARRAY_FREE2(VKPhysicalDevice_t, vk_context.physicalDevices, vk_context.numPhysicalDevices);

	VKZERO(vk_context.physicalDevice);
}

/**
 * 销毁图像(包括内存和视图)
 */
static void VK_DestroyImage(VKImage_t *image)
{
    if (VK_NULL_HANDLE != image->imageView)
        vkDestroyImageView(vk_context.device, image->imageView, VKCONTEXT_ALLOCATOR);
    if (VK_NULL_HANDLE != image->imageView2)
        vkDestroyImageView(vk_context.device, image->imageView2, VKCONTEXT_ALLOCATOR);
	for(int i = 0; i < COUNT_OF(image->layerImageViews); i++)
	{
		if (VK_NULL_HANDLE != image->layerImageViews[i])
			vkDestroyImageView(vk_context.device, image->layerImageViews[i], VKCONTEXT_ALLOCATOR);
	}
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
	/*
    if (VK_NULL_HANDLE != image->vmaAllocation)
        vmaFreeMemory(vk_context.vmaAllocator, image->vmaAllocation);
		*/
    if (VK_NULL_HANDLE != image->image)
        vmaDestroyImage(vk_context.vmaAllocator, image->image, image->vmaAllocation);
#else
    if (VK_NULL_HANDLE != image->memory)
        vkFreeMemory(vk_context.device, image->memory, VKCONTEXT_ALLOCATOR);
    if (VK_NULL_HANDLE != image->image)
        vkDestroyImage(vk_context.device, image->image, VKCONTEXT_ALLOCATOR);
#endif
}

/**
 * 销毁图像槽
 */
void VK_FreeImage(VKHandle_t handle)
{
    VKImage_t *image;

    if (handle == VKHANDLE_INVALID)
        return;

    VKASSERT(vk_context.images.list);

    image = vk_context.images.list[handle];

    if (image)
    {
        VK_DestroyImage(image);

        VKPOOL2_FREESLOT(VKImage_t, vk_context.images, handle);
    }
}

/**
 * 获取图像槽索引
 */
VKHandle_t VK_FindImageHandle(VKImage_t *image)
{
    if (!image)
        return VKHANDLE_INVALID;

    VKPOOL_FOREACH(VKImage_t, vk_context.images, i)
    {
        if (image == vk_context.images.list[i])
        {
            return i;
        }
    }

    return VKHANDLE_INVALID;
}

/**
 * 销毁图像槽
 */
void VK_FreeImageObject(VKImage_t *image)
{
    if (!image)
        return;

    VKHandle_t handle = VK_FindImageHandle(image);
    if (handle != VKHANDLE_INVALID)
        VK_FreeImage(handle);
}

/**
 * 销毁全局图像表
 */
static void VK_DestroyImages()
{
    VKImage_t *image;

    VKPOOL_FOREACH(VKImage_t, vk_context.images, i)
    {
        image = vk_context.images.list[i];
        if (!image)
            continue;

        VK_DestroyImage(image);
    }

    VKPOOL2_FREE(VKImage_t, vk_context.images);
}

/**
 * 销毁缓冲区(包括内存)
 */
void VK_DestroyBuffer(VKBuffer_t *buffer)
{
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
    if (VK_NULL_HANDLE != buffer->buffer)
        vmaDestroyBuffer(vk_context.vmaAllocator, buffer->buffer, buffer->vmaAllocation);
	/*
    if (VK_NULL_HANDLE != buffer->vmaAllocation)
        vmaFreeMemory(vk_context.vmaAllocator, buffer->vmaAllocation);
		*/
#else
    if (VK_NULL_HANDLE != buffer->buffer)
        vkDestroyBuffer(vk_context.device, buffer->buffer, VKCONTEXT_ALLOCATOR);
    if (VK_NULL_HANDLE != buffer->memory)
        vkFreeMemory(vk_context.device, buffer->memory, VKCONTEXT_ALLOCATOR);
#endif
}

/**
 * 销毁缓冲区槽
 */
void VK_FreeBuffer(VKHandle_t handle)
{
    VKBuffer_t *buffer;

    if (handle == VKHANDLE_INVALID)
        return;

    VKASSERT(vk_context.buffers.list);

    buffer = vk_context.buffers.list[handle];

    if (buffer)
    {
        VK_DestroyBuffer(buffer);

        VKPOOL2_FREESLOT(VKBuffer_t, vk_context.buffers, handle);
    }
}

/**
 * 获取缓冲区槽索引
 */
VKHandle_t VK_FindBufferHandle(VKBuffer_t *buffer)
{
    if (!buffer)
        return VKHANDLE_INVALID;

    VKPOOL_FOREACH(VKBuffer_t, vk_context.buffers, i)
    {
        if (buffer == vk_context.buffers.list[i])
        {
            return i;
        }
    }

    return VKHANDLE_INVALID;
}

/**
 * 销毁缓冲区槽
 */
void VK_FreeBufferObject(VKBuffer_t *buffer)
{
    if (!buffer)
        return;

    VKHandle_t handle = VK_FindBufferHandle(buffer);
    if (handle != VKHANDLE_INVALID)
        VK_FreeBuffer(handle);
}

/**
 * 销毁全局缓冲区表
 */
static void VK_DestroyBuffers()
{
    VKBuffer_t *buffer;

    VKPOOL_FOREACH(VKBuffer_t, vk_context.buffers, i)
    {
        buffer = vk_context.buffers.list[i];
        if (!buffer)
            continue;

        VK_DestroyBuffer(buffer);
    }

    VKPOOL2_FREE(VKBuffer_t, vk_context.buffers);
}

/**
 * 销毁全部查询池
 */
void VK_DestroyQueryPool(VKQueryPool_t *query)
{
    if (VK_NULL_HANDLE != query->queryPool)
        vkDestroyQueryPool(vk_context.device, query->queryPool, VKCONTEXT_ALLOCATOR);
}

/**
 * 销毁全部查询池
 */
static void VK_DestroyQueryPools()
{
    VKQueryPool_t *query;

    VKPOOL_FOREACH(VKQueryPool_t, vk_context.querys, i)
    {
        query = vk_context.querys.list[i];
        if (!query)
            continue;

        VK_DestroyQueryPool(query);
    }

    VKPOOL2_FREE(VKQueryPool_t, vk_context.querys);
}

/**
 * 销毁查询池
 */
void VK_FreeQueryPool(VKHandle_t handle)
{
    VKQueryPool_t *query;

    if (handle == VKHANDLE_INVALID)
        return;

    VKASSERT(vk_context.querys.list);

    query = vk_context.querys.list[handle];

    if (query)
    {
        VK_DestroyQueryPool(query);

        VKPOOL2_FREESLOT(VKQueryPool_t, vk_context.querys, handle);
    }
}

/**
 * 销毁图层
 */
static void VK_DestroySurface()
{
    if (VK_NULL_HANDLE != vk_context.surface)
    {
        vkDestroySurfaceKHR(vk_context.instance.instance, vk_context.surface, VKCONTEXT_ALLOCATOR);
        vk_context.surface = VK_NULL_HANDLE;
    }
}

/**
 * 销毁渲染通道
 */
static void VK_DestroyRenderPass()
{
    if (VK_NULL_HANDLE != vk_context.renderPass.renderPass)
    {
        vkDestroyRenderPass(vk_context.device, vk_context.renderPass.renderPass, VKCONTEXT_ALLOCATOR);
        vk_context.renderPass.renderPass = VK_NULL_HANDLE;
    }
    if (VK_NULL_HANDLE != vk_context.loadRenderPass.renderPass)
    {
        vkDestroyRenderPass(vk_context.device, vk_context.loadRenderPass.renderPass, VKCONTEXT_ALLOCATOR);
        vk_context.loadRenderPass.renderPass = VK_NULL_HANDLE;
    }
}

/**
 * 销毁渲染管线布局
 */
static void VK_DestroyPipelineLayout(VKPipelineLayout_t *pipelineLayout)
{
    pipelineLayout->vertexShader = VK_NULL_HANDLE;
    pipelineLayout->fragmentShader = VK_NULL_HANDLE;
    if (VK_NULL_HANDLE != pipelineLayout->pipelineLayout)
        vkDestroyPipelineLayout(vk_context.device, pipelineLayout->pipelineLayout, VKCONTEXT_ALLOCATOR);

	for(int i = 0; i < LS_TOTAL; i++)
	{
		if (VK_NULL_HANDLE != pipelineLayout->descriptorSetLayout[i])
			vkDestroyDescriptorSetLayout(vk_context.device, pipelineLayout->descriptorSetLayout[i], VKCONTEXT_ALLOCATOR);
	}
}

/**
 * 销毁全局全部渲染管线布局
 */
static void VK_DestroyPipelineLayouts()
{
    VKPTRLIST_FOREACH(VKPipelineLayout_t, vk_context.pipelineLayouts, i)
    {
        VK_DestroyPipelineLayout(vk_context.pipelineLayouts.list[i]);
    }

    VKPTRLIST_FREE(VKPipelineLayout_t, vk_context.pipelineLayouts);
}

/**
 * 销毁渲染管线(包括顶点着色器模块/片段着色器模块/管线布局/描述符集布局)
 */
static void VK_DestroyPipeline(VKPipeline_t *pipeline)
{
    VKZERO(pipeline->pipelineLayout);

    if (VK_NULL_HANDLE != pipeline->pipeline)
        vkDestroyPipeline(vk_context.device, pipeline->pipeline, VKCONTEXT_ALLOCATOR);
}

/**
 * 销毁全局全部渲染管线
 */
static void VK_DestroyPipelines()
{
    VKPTRLIST_FOREACH(VKPipeline_t, vk_context.pipelines, i)
    {
        VK_DestroyPipeline(vk_context.pipelines.list[i]);
    }

    VKPTRLIST_FREE(VKPipeline_t, vk_context.pipelines);
}

/**
 * 销毁交换链
 * @param keep 是否保留交换链对象
 */
static void VK_DestroySwapchain(bool keep)
{
	if(!vk_context.swapchain.swapchain)
		return;

    VKFramebuffer_t *fb;

    for (int i = 0; i < vk_context.swapchain.numImages; i++)
    {
        fb = &vk_context.swapchain.framebuffers[i];
        if (VK_NULL_HANDLE != fb->image.imageView)
            vkDestroyImageView(vk_context.device, fb->image.imageView, VKCONTEXT_ALLOCATOR);
        if (VK_NULL_HANDLE != fb->depthStencilImage.image)
            VK_DestroyImage(&fb->depthStencilImage);
        // MSAA
        if (VK_NULL_HANDLE != fb->msaaImage.image)
            VK_DestroyImage(&fb->msaaImage);
        if (VK_NULL_HANDLE != fb->msaaDepthStencilImage.image)
            VK_DestroyImage(&fb->msaaDepthStencilImage);

        vkDestroyFramebuffer(vk_context.device, fb->framebuffer, VKCONTEXT_ALLOCATOR);
        vkDestroyFramebuffer(vk_context.device, vk_context.swapchain.loadFramebuffers[i].framebuffer, VKCONTEXT_ALLOCATOR);
    }

    if (VK_NULL_HANDLE != vk_context.swapchain.swapchain && !keep)
    {
        vkDestroySwapchainKHR(vk_context.device, vk_context.swapchain.swapchain, VKCONTEXT_ALLOCATOR);
        vk_context.swapchain.swapchain = VK_NULL_HANDLE;
    }

    VKARRAY_FREE2(VKFramebuffer_t, vk_context.swapchain.framebuffers, vk_context.swapchain.numImages);
    VKARRAY_FREE2(VKFramebuffer_t, vk_context.swapchain.loadFramebuffers, vk_context.swapchain.numImages);
}

/**
 * 销毁实例
 */
static void VK_DestroyInstance()
{
    if (VK_NULL_HANDLE != vk_context.instance.instance)
    {
        vkDestroyInstance(vk_context.instance.instance, VKCONTEXT_ALLOCATOR);
        vk_context.instance.instance = VK_NULL_HANDLE;
    }

	VKPTRARRAY_FREE2(char, vk_context.instance.extensions, vk_context.instance.numExtensions);
	VKPTRARRAY_FREE2(char, vk_context.instance.validationLayers, vk_context.instance.numValidationLayers);
}

void VK_FreeShaderObject(VkShaderModule shader)
{
    if (VK_NULL_HANDLE != shader)
    {
        VKLIST_FINDINDEX(VkShaderModule, vk_context.shaders, shader, VKCMP_EQUALS);
        if (VKLIST_HANDLE_IS_VALID(VkShaderModule, vk_context.shaders, _vkc_index))
        {
            VKLIST_FREESLOT(VkShaderModule, vk_context.shaders, _vkc_index);
            vkDestroyShaderModule(vk_context.device, shader, VKCONTEXT_ALLOCATOR);
        }
    }
}

void VK_FreePipelineLayoutObject(VKPipelineLayout_t *pipelineLayout)
{
    if (pipelineLayout)
    {
        VKPTRLIST_FINDINDEX(VKPipelineLayout_t, vk_context.pipelineLayouts, pipelineLayout, VKCMP_EQUALS);
        if (VKLIST_HANDLE_IS_VALID(VKPipelineLayout_t, vk_context.pipelineLayouts, _vkc_index))
        {
            VK_DestroyPipelineLayout(pipelineLayout);
            VKPTRLIST_FREESLOT(VKPipelineLayout_t, vk_context.pipelineLayouts, _vkc_index);
        }
    }
}

void VK_FreePipelineObject(VKPipeline_t *pipeline)
{
    if (pipeline)
    {
        VKPTRLIST_FINDINDEX(VKPipeline_t, vk_context.pipelines, pipeline, VKCMP_EQUALS);
        if (VKLIST_HANDLE_IS_VALID(VKPipeline_t, vk_context.pipelines, _vkc_index))
        {
            VK_DestroyPipeline(pipeline);
            VKPTRLIST_FREESLOT(VKPipeline_t, vk_context.pipelines, _vkc_index);
        }
    }
}

/**
 * 同步等待设备空闲
 */
void VK_WaitDeviceIdle()
{
    if(vk_context.device != VK_NULL_HANDLE)
        vkDeviceWaitIdle(vk_context.device);
}

/**
 * 结束当前帧, 并同步等待设备空闲
 */
void VK_WaitFrameIdle()
{
	while(vk_context.inRenderFrame)
		Sys_Sleep(1);
	VK_WaitDeviceIdle();
}

/**
 * 重新创建交换链
 */
void VK_RecreateSwapchain()
{
    // 等待设备空闲
    VK_WaitDeviceIdle();
    // 销毁旧的交换链
    VK_DestroySwapchain(true);
    // 创建新的交换链
    VK_CreateSwapchain();
    // 创建交换链帧缓冲区
    VK_CreateSwapchainFramebuffers();
}

/**
 * 销毁交换链和图层
 */
void VK_DestroySwapchainAndSurface()
{
    // 等待设备空闲
    VK_WaitDeviceIdle();
    // 销毁旧的交换链
	VK_DestroySwapchain(false);
	//
	VK_DestroySurface();
}

/**
 * 重新创建交换链(图层变化时)
 */
void VK_RecreateNewSwapchain()
{
	if(!vk_initParms.nativeWindow)
	{
		Sys_SetFatalError("Native window is null\n");
		return;
	}
    // 等待设备空闲
    VK_WaitDeviceIdle();
    // 销毁旧的交换链
    VK_DestroySwapchain(false);
	// 销毁图层
	VK_DestroySurface();
	// 重新创建图层
    VK_CreateSurface(vk_initParms.nativeWindow);
    // 创建新的交换链
    VK_CreateSwapchain();
    // 创建交换链帧缓冲区
    VK_CreateSwapchainFramebuffers();
}

/**
 * 推导图像内存屏障的源/目标的内存访问和管线阶段
 * @param srcLayout 旧的图像布局
 * @param newLayout 新的图像布局
 * @param flags 旗标
 * @param srcAccessRet 返回源内存访问
 * @param dstAccessRet 返回目标内存访问
 * @param srcStagesRet 返回源管线阶段
 * @param dstStagesRet 返回目标管线阶段
 */
static void VK_ImageStageAccessFlags(VkImageLayout srcLayout, VkImageLayout newLayout, int flags, VkAccessFlags *srcAccessRet, VkAccessFlags *dstAccessRet, VkPipelineStageFlags *srcStagesRet, VkPipelineStageFlags *dstStagesRet)
{
    VkAccessFlags srcAccess = 0; // 等待的写入操作
    VkAccessFlags dstAccess = 0; // 之后的读取操作
	VkPipelineStageFlags srcStages = 0;
	VkPipelineStageFlags dstStages = 0;

	switch(srcLayout)
	{
		case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL: // 源布局是颜色附件
	        if (flags & IFC_SRC_AT_TOP)
	        {
	            srcAccess = 0; // 无写入码
	            srcStages = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT; // 管线开始阶段
	        }
	        else
	        {
	            srcAccess = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; // 颜色附件写入码
	            srcStages = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; // 颜色附件输出阶段
	        }
			break;
		case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL: // 源布局是深度模版附件
		case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL: // 源布局是深度附件
	        if (flags & IFC_SRC_DEPTHSTENCIL_WRITE_ONLY)
	        {
	            srcAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; // 深度模版附件写入码
	        }
	        else
	        {
	            srcAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; // 深度模版附件读写码
	        }
			srcStages = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT; // 早期/后期片段测试阶段
			break;
		case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL: // 源布局是着色器只读
		case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL: // 源布局是深度模版着色器只读
	        if (flags & IFC_SRC_AT_HOST)
	        {
	            srcAccess = 0; // 无写入码
	            srcStages = VK_PIPELINE_STAGE_HOST_BIT; // 主机映射阶段
	        }
	        else
	        {
	            srcAccess = VK_ACCESS_SHADER_READ_BIT; // 共享读取码
	            srcStages = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; // 片段着色器截断
	        }
			break;
		case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL: // 源布局是传输源
			srcAccess = VK_ACCESS_TRANSFER_READ_BIT; // 传输读取码
			srcStages = VK_PIPELINE_STAGE_TRANSFER_BIT; // 数据传输阶段
			break;
		case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL: // 源布局是传输目标
			srcAccess = VK_ACCESS_TRANSFER_WRITE_BIT; // 传输写入码
			srcStages = VK_PIPELINE_STAGE_TRANSFER_BIT; // 数据传输阶段
			break;
		case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: // 源布局是呈现源
	        if (flags & IFC_SRC_AT_BOTTOM)
	        {
	            srcAccess = 0; // 无写入码
	            srcStages = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT; // 管线结束阶段
	        }
			else // 如果新布局是颜色附件
			{
				srcAccess = 0; // 无写入码
				srcStages = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT; // 管线开始阶段
			}
			break;
		case VK_IMAGE_LAYOUT_UNDEFINED: // 源布局是未定义
			if(flags & IFC_SRC_AT_TOP) // 如果是用于复制
			{
			    srcStages = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT; // 管线开始阶段
			    srcAccess = 0; // 无写入码
			}
	        else if(flags & IFC_SRC_DEPTHSTENCIL_WRITE_ONLY) // 如果是用于复制源
	        {
	            srcAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; // 深度模版附件写入码
			    srcStages = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT; // 早期/后期片段测试阶段
	        }
			else // 如果是用于传输
			{
			    srcStages = VK_PIPELINE_STAGE_HOST_BIT; // 主机映射阶段
			    srcAccess = 0; // 无写入码
			}
			break;
		default:
			break;
	}

	switch(newLayout)
	{
		case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL: // 目标布局是颜色附件
	        if (flags & IFC_DST_AT_TOP)
	        {
	            dstAccess = 0; // 无读取码
	            dstStages = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT; // 管线开始阶段
	        }
	        else
	        {
	            dstAccess = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; // 颜色附件写入码
	            dstStages = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; // 颜色附件输出阶段
	        }
			break;
		case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL: // 目标布局是深度模版附件
		case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL: // 目标布局是深度附件
			dstAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; // 深度模版读写码
			dstStages = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT; // 早期/后期片段测试阶段
			break;
		case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL: // 目标布局是着色器只读
		case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL: // 目标布局是深度模版着色器只读
			dstAccess = VK_ACCESS_SHADER_READ_BIT; // 着色器只读码
			dstStages = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; // 片段着色器阶段
			break;
		case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL: // 目标布局是传输源
			dstAccess = VK_ACCESS_TRANSFER_READ_BIT; // 传输读取码
			dstStages = VK_PIPELINE_STAGE_TRANSFER_BIT; // 数据传输阶段
			break;
		case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL: // 目标布局是传输目标
			dstAccess = VK_ACCESS_TRANSFER_WRITE_BIT; // 传输写入码
			dstStages = VK_PIPELINE_STAGE_TRANSFER_BIT; // 数据传输阶段
			break;
		case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: // 目标布局是呈现源
			dstAccess = 0; // 无读取码
			dstStages = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT; // 管线结束阶段
			break;
		default:
			break;
	}

	*srcAccessRet = srcAccess;
	*dstAccessRet = dstAccess;
	*srcStagesRet = srcStages;
	*dstStagesRet = dstStages;
}

/**
 * 变更图像队列族索引
 * @param image 图像
 * @param oldLayout 之前的图像布局
 * @param newLayout 新的图像布局
 * @param oldQueueFamilyIndex 源队列族索引
 * @param newQueueFamilyIndex 目标队列族索引
 * @param flags 旗标
 * @param srcCmd 释放的命令缓冲区
 * @param dstCmd 获取的命令缓冲区
 */
void VK_MoveImageQueueFamily(VKImage_t *image, VkImageLayout oldLayout, VkImageLayout newLayout, uint32_t oldQueueFamilyIndex, uint32_t newQueueFamilyIndex, int flags, VkCommandBuffer srcCmd, VkCommandBuffer dstCmd)
{
	IDVK_CHECK_RENDERPASS_IDLE();

	if(IDVK_TRANSFER_QUEUE_GRAPHICS)
		return;

	if(IDVK_TRANSFER_QUEUE_STANDALONE && image->queueFamilyIndex == VK_QUEUE_FAMILY_IGNORED)
	{
		image->queueFamilyIndex = newQueueFamilyIndex;
		return;
	}

	const bool needMoveQueueFamily = IDVK_TRANSFER_QUEUE_STANDALONE // transfer queue is different from graphics queue
		&& (image->queueFamilyIndex != VK_QUEUE_FAMILY_IGNORED && newQueueFamilyIndex != image->queueFamilyIndex) // queue family change
		;
	
	if(!needMoveQueueFamily)
		return;

	uint32_t srcQueueFamilyIndex;

	if (oldQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED)
	{
		VKASSERT(image->queueFamilyIndex != VK_QUEUE_FAMILY_IGNORED);
		srcQueueFamilyIndex = image->queueFamilyIndex;
	}
	else
	{
		VKASSERT(image->queueFamilyIndex == oldQueueFamilyIndex);
		srcQueueFamilyIndex = oldQueueFamilyIndex;
	}

	VkAccessFlags srcAccess = 0; // 等待的写入操作
	VkAccessFlags dstAccess = 0; // 之后的读取操作
	VkPipelineStageFlags srcStages = 0;
	VkPipelineStageFlags dstStages = 0;

	VK_ImageStageAccessFlags(oldLayout, newLayout, flags, &srcAccess, &dstAccess, &srcStages, &dstStages);

	int layerCount = image->cubeMap ? 6 : image->layers;

	VkImageSubresourceRange subresourceRange;
	//VKZERO(subresourceRange);
	subresourceRange.aspectMask = image->aspectFlags;
	subresourceRange.baseMipLevel = 0;
	subresourceRange.levelCount = image->mipLevels;
	subresourceRange.baseArrayLayer = 0;
	subresourceRange.layerCount = layerCount;

	VkImageMemoryBarrier imageMemoryBarrier;
	VKZERO(imageMemoryBarrier);
	imageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	imageMemoryBarrier.srcQueueFamilyIndex = srcQueueFamilyIndex;
	imageMemoryBarrier.dstQueueFamilyIndex = newQueueFamilyIndex;
	imageMemoryBarrier.image = image->image;
	imageMemoryBarrier.subresourceRange = subresourceRange;
	imageMemoryBarrier.srcAccessMask = srcAccess;
	imageMemoryBarrier.dstAccessMask = dstAccess;
	imageMemoryBarrier.oldLayout = image->layout;
	imageMemoryBarrier.newLayout = newLayout;

	// release
	//imageMemoryBarrier.dstAccessMask = 0;
	vkCmdPipelineBarrier(srcCmd,
			srcStages, dstStages,
			0, 0, NULL, 0, NULL, 1, &imageMemoryBarrier);

	// acquire
	//imageMemoryBarrier.srcAccessMask = 0;
	imageMemoryBarrier.dstAccessMask = dstAccess;
	vkCmdPipelineBarrier(dstCmd, srcStages, dstStages, 0, 0, NULL, 0, NULL, 1, &imageMemoryBarrier);

	image->queueFamilyIndex = newQueueFamilyIndex;
}

/**
 * 变更图像布局
 * @param image 图像
 * @param oldLayout 当前布局
 * @param newLayout 目标布局
 * @param aspectFlags 0 = 使用图像的
 * @param flags 额外旗标
 * @param cmd 提交的命令缓冲区
 */
void VK_ChangeImageLayout(VKImage_t *image, VkImageLayout oldLayout, VkImageLayout newLayout, VkImageAspectFlags aspectFlags, int flags, VkCommandBuffer cmd)
{
	//IDVK_CHECK_RENDERPASS_IDLE();

	if(image->layout == newLayout)
		return;

	VKASSERT(image->layout == oldLayout);

    if (aspectFlags == 0)
        aspectFlags = image->aspectFlags;

    VkAccessFlags srcAccess = 0; // 等待的写入操作
    VkAccessFlags dstAccess = 0; // 之后的读取操作
	VkPipelineStageFlags srcStages = 0;
	VkPipelineStageFlags dstStages = 0;

	VK_ImageStageAccessFlags(image->layout, newLayout, flags, &srcAccess, &dstAccess, &srcStages, &dstStages);

	int layerCount = image->cubeMap ? 6 : image->layers;

    VkImageSubresourceRange subresourceRange;
    //VKZERO(subresourceRange);
    subresourceRange.aspectMask = aspectFlags;
    subresourceRange.baseMipLevel = 0;
    subresourceRange.levelCount = image->mipLevels;
    subresourceRange.baseArrayLayer = 0;
    subresourceRange.layerCount = layerCount;

    VkImageMemoryBarrier imageMemoryBarrier;
    VKZERO(imageMemoryBarrier);
    imageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    imageMemoryBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imageMemoryBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imageMemoryBarrier.image = image->image;
    imageMemoryBarrier.subresourceRange = subresourceRange;
    imageMemoryBarrier.srcAccessMask = srcAccess;
    imageMemoryBarrier.dstAccessMask = dstAccess;
    imageMemoryBarrier.oldLayout = image->layout;
    imageMemoryBarrier.newLayout = newLayout;

    vkCmdPipelineBarrier(cmd, 
			srcStages,
			dstStages, 
			0, 0, NULL, 0, NULL, 1, &imageMemoryBarrier);

	image->layout = newLayout;
}

void VK_ChangeImageLayout2(VKImage_t *image, VkImageLayout oldLayout, VkImageLayout newLayout, uint32_t oldQueueFamilyIndex, uint32_t newQueueFamilyIndex, VkImageAspectFlags aspectFlags, int flags, VkCommandBuffer cmd)
{
	IDVK_CHECK_RENDERPASS_IDLE();

	if(image->layout == newLayout // layout not change
			&& (IDVK_TRANSFER_QUEUE_GRAPHICS // in same queue family
				|| newQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED // not set new queue family
				|| image->queueFamilyIndex == newQueueFamilyIndex) // queue family not change
			)
		return;

	VKASSERT(image->layout == oldLayout);

	const bool needMoveQueueFamily = IDVK_TRANSFER_QUEUE_STANDALONE // transfer queue is different from graphics queue
		&& newQueueFamilyIndex != VK_QUEUE_FAMILY_IGNORED // new queue family
		&& (image->queueFamilyIndex != VK_QUEUE_FAMILY_IGNORED && newQueueFamilyIndex != image->queueFamilyIndex) // queue family change
		;

	uint32_t srcQueueFamilyIndex;
	uint32_t dstQueueFamilyIndex;
	if (needMoveQueueFamily)
	{
		if (oldQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED)
			srcQueueFamilyIndex = image->queueFamilyIndex;
		else
			srcQueueFamilyIndex = oldQueueFamilyIndex;
		dstQueueFamilyIndex = newQueueFamilyIndex;
	}
	else
	{
		srcQueueFamilyIndex = dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	}

	if (aspectFlags == 0)
		aspectFlags = image->aspectFlags;

	VkAccessFlags srcAccess = 0; // 等待的写入操作
	VkAccessFlags dstAccess = 0; // 之后的读取操作
	VkPipelineStageFlags srcStages = 0;
	VkPipelineStageFlags dstStages = 0;

	VK_ImageStageAccessFlags(image->layout, newLayout, flags, &srcAccess, &dstAccess, &srcStages, &dstStages);

	int layerCount = image->cubeMap ? 6 : image->layers;

	VkImageSubresourceRange subresourceRange;
	//VKZERO(subresourceRange);
	subresourceRange.aspectMask = aspectFlags;
	subresourceRange.baseMipLevel = 0;
	subresourceRange.levelCount = image->mipLevels;
	subresourceRange.baseArrayLayer = 0;
	subresourceRange.layerCount = layerCount;

	VkImageMemoryBarrier imageMemoryBarrier;
	VKZERO(imageMemoryBarrier);
	imageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	imageMemoryBarrier.srcQueueFamilyIndex = srcQueueFamilyIndex;
	imageMemoryBarrier.dstQueueFamilyIndex = dstQueueFamilyIndex;
	imageMemoryBarrier.image = image->image;
	imageMemoryBarrier.subresourceRange = subresourceRange;
	imageMemoryBarrier.srcAccessMask = srcAccess;
	imageMemoryBarrier.dstAccessMask = dstAccess;
	imageMemoryBarrier.oldLayout = image->layout;
	imageMemoryBarrier.newLayout = newLayout;

	vkCmdPipelineBarrier(cmd,
			srcStages,
			dstStages,
			0, 0, NULL, 0, NULL, 1, &imageMemoryBarrier);

	image->layout = newLayout;

	if(newQueueFamilyIndex != VK_QUEUE_FAMILY_IGNORED && image->queueFamilyIndex != newQueueFamilyIndex)
		image->queueFamilyIndex = newQueueFamilyIndex;
}

/**
 * 提交命令缓冲区到队列
 * @param queue 队列
 * @param commandBuffer 命令缓冲区
 * @param numWaits 等待信号量的数量
 * @param waitSemaphores 等待的信号量
 * @param waitStages 等待的管线阶段
 * @param numSignals 触发信号量的数量
 * @param signalSemaphores 触发的信号量
 * @param fence 栅栏
 */
void VK_QueueSubmit(const VKQueue_t *queue, VKCommandBuffer_t *commandBuffer, int numWaits, const VkSemaphore *waitSemaphores, const VkPipelineStageFlags *waitStages, int numSignals, const VkSemaphore *signalSemaphores, VKFence_t *fence)
{
    VkResult result;

	VKASSERT(commandBuffer->state == CBS_END);
	VKASSERT(!fence || fence->state == FS_RESET);
	//VKASSERT(commandBuffer->queueFamilyIndex == queue->familyIndex);

	VkSubmitInfo submitInfo;
	VKZERO(submitInfo);
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.waitSemaphoreCount = numWaits; // 等待的信号量数量
	submitInfo.pWaitSemaphores = waitSemaphores; // 等待交换链图像准备完成的信号量
	submitInfo.pWaitDstStageMask = waitStages;
	submitInfo.signalSemaphoreCount = numSignals; // 触发的信号量数量
	submitInfo.pSignalSemaphores = signalSemaphores; // 触发渲染命令提交完成的信号量
	submitInfo.commandBufferCount = 1; // 提交的命令缓冲区数量
	submitInfo.pCommandBuffers = &commandBuffer->commandBuffer; // 提交的命令缓冲区

	result = vkQueueSubmit(queue->queue, 1, &submitInfo, fence ? fence->fence : VK_NULL_HANDLE);
	HANDLE_VK_ERROR_EXIT(result, "vkQueueSubmit");

	commandBuffer->state = CBS_SUBMITTED;
	if (fence)
		fence->state = FS_SIGNALED;
}

char * VK_DebugContext(void)
{
	char *str = VKSTR();

    VKSTR_APPEND(str, "Frame: %u\n", vk_context.frameIndex);
    VKSTR_APPEND(str, "Image index: %d/%d\n", vk_context.swapchain.imageIndex, vk_context.swapchain.numImages);
    VKSTR_APPEND(str, "Sample count: %d\n", vk_context.multiSample);
    VKSTR_APPEND(str, "Samplers: %d/%d\n", vk_context.samplers.num, vk_context.samplers.size);
    VKSTR_APPEND(str, "Image views: %d/%d\n", vk_context.imageViews.num, vk_context.imageViews.size);
    VKSTR_APPEND(str, "Fences: %d/%d\n", vk_context.fences.num, vk_context.fences.size);
    VKSTR_APPEND(str, "Render passes: %d/%d\n", vk_context.renderPasses.num, vk_context.renderPasses.size);
    VKSTR_APPEND(str, "Framebuffers: %d/%d\n", vk_context.framebuffers.num, vk_context.framebuffers.size);
    VKSTR_APPEND(str, "Command pools: %d/%d\n", vk_context.commandPools.num, vk_context.commandPools.size);
    VKSTR_APPEND(str, "Shaders: %d/%d\n", vk_context.shaders.num, vk_context.shaders.size);
    for(int m = 0; m < NUM_INFLIGHT_FRAME; m++)
    {
        VKSTR_APPEND(str, "Descriptor pools(%d): %d/%d\n", m, vk_context.descriptorPools[m].num, vk_context.descriptorPools[m].size);
	    VKQUEUE_FOREACH(VKDescriptorPool_t, vk_context.descriptorPools[m], i)
	    {
            VKSTR_APPEND(str, "Descriptor pool(%d): %d/%d, uniform: %d/%d, sampler: %d/%d\n", i,
                vk_context.descriptorPools[m].list[i].usedDescriptorSets, IDVK_MAX_DESCRIPTOR_POOL_SETS,
                vk_context.descriptorPools[m].list[i].usedUniforms, IDVK_DESCRIPTOR_POOL_SIZE_UBO,
                vk_context.descriptorPools[m].list[i].usedSamplers, IDVK_DESCRIPTOR_POOL_SIZE_SAMPLER
                );
	    }
    }
    VKSTR_APPEND(str, "Images: %d/%d\n", vk_context.images.num, vk_context.images.size);
    VKSTR_APPEND(str, "Buffers: %d/%d\n", vk_context.buffers.num, vk_context.buffers.size);
    VKSTR_APPEND(str, "Query pools: %d/%d\n", vk_context.querys.num, vk_context.querys.size);
    VKSTR_APPEND(str, "Pipeline layouts: %d/%d\n", vk_context.pipelineLayouts.num, vk_context.pipelineLayouts.size);
    VKSTR_APPEND(str, "Pipelines: %d/%d\n", vk_context.pipelines.num, vk_context.pipelines.size);

#define VKPOOL_CHECK_OPT(...) VKSTR_APPEND(str, __VA_ARGS__)
    VKPOOL2_CHECK(VKQueryPool_t, vk_context.querys, VKPOOL_CHECK_OPT);
    VKPOOL2_CHECK(VKImage_t, vk_context.images, VKPOOL_CHECK_OPT);
    VKPOOL2_CHECK(VKBuffer_t, vk_context.buffers, VKPOOL_CHECK_OPT);

	return str;
}

static void VK_PrintContext(void)
{
    char *str = VK_DebugContext();
    Sys_Printf("%s", str);
    VKSTR_FREE(str);
}

/**
 * 初始化Vulkan
 */
void VK_Init()
{
    if (vk_context.initialized)
        return;

    // 全局环境内存初始化
    VKZERO(vk_context);

    // base is 1
    VKPOOL2_INIT(VKImage_t, vk_context.images, IDVK_IMAGE_INIT_SIZE, IDVK_IMAGE_GRANULARITY, 1);
    VKPOOL2_INIT(VKBuffer_t, vk_context.buffers, IDVK_BUFFER_INIT_SIZE, IDVK_BUFFER_GRANULARITY, 1);
    // base is 0
    VKPTRLIST_INIT(VKPipelineLayout_t, vk_context.pipelineLayouts, IDVK_PIPELINE_LAYOUT_INIT_SIZE, IDVK_PIPELINE_LAYOUT_GRANULARITY);
    VKPTRLIST_INIT(VKPipeline_t, vk_context.pipelines, IDVK_PILELINE_INIT_SIZE, IDVK_PIPELINE_GRANULARITY);
    VKLIST_INIT(VkSampler, vk_context.samplers, IDVK_SAMPLER_INIT_SIZE, IDVK_SAMPLER_GRANULARITY);
    VKLIST_INIT(VkImageView, vk_context.imageViews, IDVK_IMAGEVIEW_INIT_SIZE, IDVK_IMAGEVIEW_GRANULARITY);
    VKLIST_INIT(VkShaderModule, vk_context.shaders, IDVK_SHADER_INIT_SIZE, IDVK_SHADER_GRANULARITY);
    VKLIST_INIT(VkFence, vk_context.fences, IDVK_FENCE_INIT_SIZE, IDVK_FENCE_GRANULARITY);
    VKPTRLIST_INIT(VKCommandPool_t, vk_context.commandPools, IDVK_COMMANDPOOL_INIT_SIZE, IDVK_COMMANDPOOL_GRANULARITY);
    VKPTRLIST_INIT(VKRenderPass_t, vk_context.renderPasses, IDVK_RENDERPASS_INIT_SIZE, IDVK_RENDERPASS_GRANULARITY);
    VKPTRLIST_INIT(VKFramebuffer_t, vk_context.framebuffers, IDVK_FRAMEBUFFER_INIT_SIZE, IDVK_FRAMEBUFFER_GRANULARITY);
    VKPOOL2_INIT(VKQueryPool_t, vk_context.querys, IDVK_QUERYPOOL_INIT_SIZE, IDVK_QUERYPOOL_GRANULARITY, 0);
    VKLIST_INIT(VKSemaphorePair_t, vk_context.commandSubmitSemaphorePairs, 1, 1);

    for (int i = 0; i < NUM_INFLIGHT_FRAME; i++)
    {
        VKQUEUE_INIT(VKDescriptorPool_t, vk_context.descriptorPools[i], IDVK_DESCRIPTORPOOL_INIT_SIZE, IDVK_DESCRIPTORPOOL_GRANULARITY);
        //VKQUEUE_INIT(VKDescriptorPool_t, vk_context.staticDescriptorPools[i], IDVK_DESCRIPTORPOOL_INIT_SIZE, IDVK_DESCRIPTORPOOL_GRANULARITY);
    }

    // 获取所有支持的验证层
    VK_EnumerateInstanceValidationLayers();
    // 获取所有支持的扩展
    VK_EnumerateInstanceExtensions();
    // 创建Vulkan实例
    VK_CreateInstance();
    // 获取所有物理设备
    VK_EnumeratePhysicalDevices();
    // 选择物理设备
    VK_ChoosePhysicalDevice();
    // 创建本地渲染图层
    VK_CreateSurface(vk_initParms.nativeWindow);
    // 创建逻辑设备
    VK_CreateDevice();
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
    // 创建VMA内存分配器
	VMA_CreatrAlloctor();
#endif
    // 创建交换链
    VK_CreateSwapchain();
    // 创建主渲染通道(渲染到交换链帧缓冲区)
    VK_CreateRenderPass();
    // 创建交换链帧缓冲区(需要渲染通道)
    VK_CreateSwapchainFramebuffers();
    // 创建同步信号量
    VK_CreateSemaphores();
    // 创建同步栅栏
    VK_CreateFences();
    // 创建命令池/命令缓冲区
    VK_CreateCommands();
    // 创建描述符池
    VK_CreateDescriptorPools();

    vk_context.initialized = true;
}

/**
 * 销毁Vulkan
 */
void VK_Destroy()
{
    if (!vk_context.initialized)
        return;

    VK_PrintContext();
    // 等待设备空闲
    VK_WaitDeviceIdle();
    // 销毁采样器
    VK_DestroySamplers();
    // 销毁图像视图
    VK_DestroyImageViews();
    // 销毁图像
    VK_DestroyImages();
    // 销毁缓冲区
    VK_DestroyBuffers();
    // 销毁描述符
    VK_DestroyDescriptors();
    // 销毁栅栏
    VK_DestroyFences();
    // 销毁渲染管线
    VK_DestroyRenderPasses();
    // 销毁帧缓冲区
    VK_DestroyFramebuffers();
    // 销毁命令池
    VK_DestroyCommandPools();
    // 销毁命令池/命令缓冲区
    VK_DestroyCommands();
    // 销毁渲染管线
    VK_DestroyPipelines();
    // 销毁渲染管线布局
    VK_DestroyPipelineLayouts();
    // 销毁着色器
    VK_DestroyShaders();
	// 销毁管线缓存
	VK_DestroyPipelineCache();
	// 销毁查询池
    VK_DestroyQueryPools();
    // 销毁同步信号量
    VK_DestroySemaphores();
    // 销毁交换链(完整)
    VK_DestroySwapchain(false);
    // 销毁渲染管线布局
    VK_DestroyRenderPass();
    // 销毁同步栅栏
    VK_DestroyInFlightFences();
    // 销毁渲染图层
    VK_DestroySurface();
#ifdef AMD_VULKAN_MEMORY_ALLOCATOR_H
    // 销毁VMA内存分配器
	VMA_DestroyAllocator();
#endif
    // 销毁逻辑设备
    VK_DestroyDevice();
    // 销毁物理设备
	VK_DestroyPhysicalDevices();
	// 销毁调试信息
	VK_DestroyDebugUtilsMessenger();
    // 销毁Vulkan实例
    VK_DestroyInstance();

    VKZERO(vk_context);

    vk_context.initialized = false;
}

#ifdef _VULKAN_MEM_H
#define _VK_MEM_IMPL
//#define _VK_MEM_VERBOSE
#include "vk_mem.inc.h"
#endif
