#ifndef _VULKAN_VKSHADER_H
#define _VULKAN_VKSHADER_H

#define VKBINDING_TRXTURES_START LB_SAMPLER_1 // 着色器纹理绑定的偏移(1顶点着色器Uniform + 1片段着色器Uniform)

#define VKBINDING_TRXTURES_SLOT(x) (VKBINDING_TRXTURES_START + (x))
#define VKBINDING_TRXTURES_INDEX(x) ((x) - VKBINDING_TRXTURES_START)
#define VKBINDING_NUM LB_TOTAL // 全部着色器绑定数

typedef void (*transformUniformVar_f)(struct VKUniformBlockMemberMap_s *memory, void *dst, int size);

/**
 * uniform块成员
 */
typedef struct VKUniformBlockMemberMap_s
{
	unsigned int name; // 名称摘要
	int uboOffset; // 全局UBO偏移(程序)
	int offset; // 偏移(着色器)
	int size; // 真实大小, 非对齐大小(着色器)
	transformUniformVar_f transform;
} VKUniformBlockMemberMap_t;

/**
 * uniform块
 */
typedef struct VKUniformBlockBlockMap_s
{
	VKUniformBlockMemberMap_t *members; // uniform块成员
	int num; // uniform块成员数量
} VKUniformBlockBlockMap_t;

/**
 * 采样器
 */
typedef struct VKUniformSamplerMap_s
{
	unsigned int name; // 名称摘要
	int samplerType; // 采样器类型 VKTextureUnitType_t
	int index; // 索引(着色器绑定 - 2)
} VKUniformSamplerMap_t;

/**
 * 采样器组
 */
typedef struct VKUniformSamplersMap_s
{
	VKUniformSamplerMap_t samplers[VKBINDING_MAX_TRXTURE_UNITS]; // 采样器
	int num; // 采样器数量
} VKUniformSamplersMap_t;

typedef struct VKShaderProgram_t
{
    char name[64]; // 着色器名称
    int type; // 着色器类型
    VKPipeline_t *pipeline; // 当前的渲染管线
    VKPipelineStateSet_t currentState; // 当前的状态码

    // 只在创建渲染管线布局时使用(3)
    VKHandle_t vertexShaderHandle; // 顶点着色器
    VKHandle_t fragmentShaderHandle; // 片段着色器
    VkShaderModule vertexShader; // 顶点着色器
    VkShaderModule fragmentShader; // 片段着色器
    globalState_t vertexInputAttribute; // 启用的顶点参数

    VKPipelineLayout_t *pipelineLayout; // 渲染管线布局(唯一)

    void *ubo_vertex; // CPU端顶点着色器Uniform缓冲区
    int uboSize_vertex; // CPU端顶点着色器Uniform缓冲区大小(未对齐)
    void *ubo_fragment; // CPU端片段着色器Uniform缓冲区
    int uboSize_fragment; // CPU端片段着色器Uniform缓冲区大小(未对齐)

    int textureTypes[VKBINDING_MAX_TRXTURE_UNITS]; // 绑定的纹理图像
    VKImage_t *textures[VKBINDING_MAX_TRXTURE_UNITS]; // 绑定的纹理图像
    int numTextureUnits; // 最大使用的纹理图像数
    int numUBO; // Uniform对象数量

    // 用于数据脏检
    bool uboUpdate; // 是否更新
    //int uboUpdateMask; // 更新类型

    // 用于数据脏检
    uint32_t frameCount; // 帧数
	// 1. 使用全局UBO时:
	VKGlobalUniformObjectState_t uboState; // 着色器程序本地数据状态(用于脏检)
	// 拷贝数据函数: 可能为NULL
#if VKUSING_PRECOMPILED_SHADER_INFO
	// 使用预编译的拷贝函数
	VKCopyUniform_f copyUniform_vertex; // CPU端从全局Uniform内存复制到此顶点着色器内存
	VKCopyUniform_f copyUniform_fragment; // CPU端从全局Uniform内存复制到此片段着色器内存
#endif

	// 2. 直接使用着色器本地UBO时
	VKGlobalUniformObjectLocation_t uboLocation_vertex; // 顶点着色器本地UBO属性内存偏移
	VKGlobalUniformObjectLocation_t uboLocation_fragment; // 片段着色器本地UBO属性内存偏移
#if VKUSING_PRECOMPILED_SHADER_INFO
	VKClearUniformState_f clearUniformState_vertex; // 清除顶点着色器本地数据脏状态
	VKClearUniformState_f clearUniformState_fragment; // 清除片段着色器本地数据脏状态
	VKCheckUniformState_f checkUniformState_vertex; // 检查顶点着色器本地数据是否脏
	VKCheckUniformState_f checkUniformState_fragment; // 检查片段着色器本地数据是否脏
#endif

	// 从着色器动态获取
	VKUniformBlockBlockMap_t *shaderUBO_vertex; // 顶点着色器uniform块对象映射
	VKUniformBlockBlockMap_t *shaderUBO_fragment; // 片段着色器uniform块对象映射
	VKUniformSamplersMap_t *samplers; // 所有采样器

    // 如果数据未脏, 则使用旧的缓冲区
    VKBufferMap_t uniformBuffer_vertex; // 顶点着色器当前引用的Uniform缓冲区映射
    VKBufferMap_t uniformBuffer_fragment; // 片段着色器当前引用的Uniform缓冲区映射
	VkDescriptorSet descriptorSet[LS_TOTAL]; // 上次绑定的描述符, 如果和当前全局的相同, 则无需重新调用vkCmdBindDescriptorSets

    VKMAP(VKPipeline_t *, VKPipelineStateSet_t) pipelinePool; // 渲染管线布局创建的各个状态的渲染管线池
} VKShaderProgram_t;

void R_VK_TransformVertexUniformDynamic(VKShaderProgram_t *program);
void R_VK_TransformFragmentUniformDynamic(VKShaderProgram_t *program);
void R_VK_CheckVertexUniformDynamic(VKShaderProgram_t *program);
void R_VK_CheckFragmentUniformDynamic(VKShaderProgram_t *program);
void R_VK_ClearVertexUniformDynamic(VKShaderProgram_t *program);
void R_VK_ClearFragmentUniformDynamic(VKShaderProgram_t *program);

void RB_VK_DeleteShaderProgram(shaderProgram_t *shaderProgram, bool deleteProgram);
void R_VK_FreeShaderProgram(VKShaderProgram_t *program);
void R_VK_CreateVertexShader(VkPipelineShaderStageCreateInfo *createInfo, VkShaderModule module);
void R_VK_CreateFragmentShader(VkPipelineShaderStageCreateInfo *createInfo, VkShaderModule module);
void R_VK_ResetShaderProgram(VKShaderProgram_t *program);

void R_VK_ListPipeline(const idCmdArgs &);

#endif //_VULKAN_VKSHADER_H
