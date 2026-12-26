#ifndef _VULKAN_VKGLSL_H
#define _VULKAN_VKGLSL_H

#include <stdint.h>

typedef enum VKShaderStageType_e
{
    SST_VERTEX = 1,
    SST_FRAGMENT,
    SST_COMPUTE,
} VKShaderStageType_t;

#define VKSPIRV_NAME_LENGTH 32
typedef char VKSpirvName_t[VKSPIRV_NAME_LENGTH];

typedef enum VKSpirvType_e
{
    ST_UNIFORM = 0,
    ST_SAMPLER,
    ST_TOTAL,
} VKSpirvType_t;

typedef enum VKSpirvVarType_e
{
    SVT_float = 1,
    SVT_vec2,
    SVT_vec4,
    SVT_mat4,
    SVT_mat4_array,
    SVT_ivec4,
    SVT_int = SVT_ivec4,
    SVT_bvec4,
    SVT_bool = SVT_bvec4,
    SVT_sampler2D,
    SVT_samplerCube,
    SVT_sampler2DArray,
    SVT_sampler2DArrayShadow,
    SVT_usampler2D,
} VKSpirvVarType_t;

typedef struct VKSpirvUniformMember_s
{
    VKSpirvVarType_t type;
	int index;
    VKSpirvName_t name;
    int offset;
    int size;
    int rawSize;
} VKSpirvUniformMember_t;

typedef struct VKSpirvUniformBlock_s
{
    VKSpirvType_t type;
    int set;
    int binding;
    VKSpirvName_t name;
    int size;
    int rawSize;
    VKSpirvUniformMember_t *members;
    int numMembers;
} VKSpirvUniformBlock_t;

typedef struct VKSpirvUniformSampler_s
{
    VKSpirvType_t type;
    VKSpirvVarType_t samplerType;
    int set;
    int binding;
    VKSpirvName_t name;
} VKSpirvUniformSampler_t;

typedef union VKSpirvBinding_u
{
    VKSpirvType_t type;
    VKSpirvUniformBlock_t uniformBlock;
    VKSpirvUniformSampler_t sampler;
} VKSpirvBinding_t;

typedef struct VKSpirvSet_s
{
    int set;
    VKSpirvBinding_t *bindings;
    int count;
} VKSpirvSet_t;

typedef struct VKSpirvResource_s
{
    VKSpirvSet_t *sets;
    int count;
} VKSpirvResource_t;

typedef enum VKSpirvOptLevel_s
{
    SOL_NONE = 0,
    SOL_PERFORMANCE = 1, // -O
    SOL_SIZE = 1 << 1, // -Os
} VKSpirvOptLevel_t;

// int VK_LoadFile(const char *path, uint8_t **data);
// int VK_SaveFile(const char *path, uint8_t *data, int length);

int VK_GLSL_LoadShaderFile(const char *path, uint8_t **data, int stage, int opt, const char *marcos);
int VK_GLSL_LoadShaderData(const char *path, const char *source, uint8_t **data, int stage, int opt, const char *marcos);

int VK_GLSL_CompileSPIRV( const char* filename, const char* dataGLSL, int stage, int opt, uint32_t** spirvBuffer );
void VK_GLSL_FreeSource(void* spirvBuffer);

void VK_GLSL_GetSpirvResources(const uint32_t *data, int length, VKSpirvResource_t *ret);
void VK_GLSL_FreeSpirvResource(VKSpirvResource_t *set);
void VK_GLSL_PrintSpirvResource(const VKSpirvResource_t *resource);

#endif //_VULKAN_VKGLSL_H
