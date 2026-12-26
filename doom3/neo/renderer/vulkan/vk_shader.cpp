#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"

#define PIPELINE_POOL_INIT_SIZE 1
#define PIPELINE_POOL_GRANULARITY 1

#define GLSL_STD140_MEM_ALIGN(x) VKMEM_ALIGN(x, 16) // align16

#define GLSL_SHADER_BINARY_HEADER_EXT "glslbinh"
#define GLSL_SHADER_BINARY_DATA_EXT "glslbin"
#define GLSL_VERTEX_SHADER_BINARY_DATA_EXT ".vert.spv." GLSL_SHADER_BINARY_DATA_EXT
#define GLSL_FRAGMENT_SHADER_BINARY_DATA_EXT ".frag.spv." GLSL_SHADER_BINARY_DATA_EXT

#define VKGLSL_SPIRV_OPTIMIZATION r_vkOptimizeSPIRV.GetInteger()

#undef snprintf
#define snprintf idStr::snPrintf

extern idCVar harm_r_useGLSLShaderBinaryCache;

extern bool RB_GLSL_CacheShaderBinary(GLuint program, const char *name, const idStr &vertexSource, const idStr &fragmentSource, int type, bool external);
extern bool RB_GLSL_LoadShaderBinaryCache(shaderProgram_t *shaderProgram, const char *name, const idStr &vertexSource, const idStr &fragmentSource, int type, bool external);
extern bool RB_GLSL_LoadShaderBinaryCacheUncheck(shaderProgram_t *shaderProgram, const char *name, int type, bool external);
extern void RB_GLSL_PrintShaderSource(const char *filename, const char *source);

extern bool shaderRequired;
#if !defined(_MSC_VER)
#define SHADER_ERROR(fmt, args...) { \
	if(shaderRequired) {               \
		common->Error(fmt, ##args); \
	} else {                           \
		common->Warning(fmt, ##args);   \
	}                                    \
}
#else
#define SHADER_ERROR(fmt, ...) { \
	if(shaderRequired) {               \
		common->Error(fmt, __VA_ARGS__); \
	} else {                           \
		common->Warning(fmt, __VA_ARGS__);   \
	}                                    \
}
#endif

typedef struct VKShaderHandle_s
{
	VKHandle_t vertexHandle;
	VKHandle_t fragmentHandle;
	VkShaderModule vertexShader;
	VkShaderModule fragmentShader;

	VKUniformBlockMemberMap_t *shaderUBO_vertex;
	VKUniformBlockMemberMap_t *shaderUBO_fragment;
	int numShaderUBO_vertex;
	int numShaderUBO_fragment;
	int uboSize_vertex;
	int uboSize_fragment;

	VKUniformSamplerMap_t samplers[VKBINDING_MAX_TRXTURE_UNITS];
	int numSamplers;
	int maxSamplerUnit;
} VKShaderHandle_t;

extern int RB_GLSL_ReadExternalShaderSource(idStr &fullPath, idStr &buffer);
extern void RB_GLSL_ExpandMacros(idStr &res, const char *source, const char *macros, int highp = 0);

static void R_VK_TransformShaderUniform1i(VKUniformBlockMemberMap_t *memory, void *dst, int size)
{
	VKASSERT(memory->uboOffset >= 0);
	VKASSERT(memory->offset + memory->size <= size);

	R_VK_TransformUniform1i(memory->offset, memory->uboOffset, dst);
}

static void R_VK_TransformShaderUniform1f(VKUniformBlockMemberMap_t *memory, void *dst, int size)
{
	VKASSERT(memory->uboOffset >= 0);
	VKASSERT(memory->offset + memory->size <= size);

	R_VK_TransformUniform1f(memory->offset, memory->uboOffset, dst);
}

static void R_VK_TransformShaderUniform4f(VKUniformBlockMemberMap_t *memory, void *dst, int size)
{
	VKASSERT(memory->uboOffset >= 0);
	VKASSERT(memory->offset + memory->size <= size);

	R_VK_TransformUniform4f(memory->offset, memory->uboOffset, dst);
}

static void R_VK_TransformShaderUniform2f(VKUniformBlockMemberMap_t *memory, void *dst, int size)
{
	VKASSERT(memory->uboOffset >= 0);
	VKASSERT(memory->offset + memory->size <= size);

	R_VK_TransformUniform2f(memory->offset, memory->uboOffset, dst);
}

static void R_VK_TransformShaderUniformMatrix4f(VKUniformBlockMemberMap_t *memory, void *dst, int size)
{
	VKASSERT(memory->uboOffset >= 0);
	VKASSERT(memory->offset + memory->size <= size);

	R_VK_TransformUniformMatrix4f(memory->offset, memory->uboOffset, dst);
}

static void R_VK_TransformShaderUniform(VKUniformBlockMemberMap_t *memory, void *dst, int size)
{
	VKASSERT(memory->uboOffset >= 0);
	VKASSERT(memory->offset + memory->size <= size);

	R_VK_TransformUniform(memory->offset, memory->uboOffset, dst, memory->size);
}



void R_VK_CreateVertexShader(VkPipelineShaderStageCreateInfo *createInfo, VkShaderModule module)
{
    createInfo->sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    createInfo->stage = VK_SHADER_STAGE_VERTEX_BIT; // 着色器阶段
    createInfo->module = module; // 着色器模块
    createInfo->pName = "main"; // 入口函数名
}

void R_VK_CreateFragmentShader(VkPipelineShaderStageCreateInfo *createInfo, VkShaderModule module)
{
    createInfo->sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    createInfo->stage = VK_SHADER_STAGE_FRAGMENT_BIT; // 着色器阶段
    createInfo->module = module; // 着色器模块
    createInfo->pName = "main"; // 入口函数名
}

VkShaderModule R_CompileShader(const char *path, int stage, const char *marcos)
{
	uint8_t *data;
	int shaderLength = VK_GLSL_LoadShaderFile(path, &data, stage, VKGLSL_SPIRV_OPTIMIZATION, marcos);
	if (shaderLength <= 0)
		return VK_NULL_HANDLE;

	VkShaderModule *shaderModule;
	VKHandle_t handle = VK_AllocShader(&shaderModule);

	*shaderModule = VK_CreateShaderModule(data, shaderLength);
	VK_GLSL_FreeSource(data);
	return vk_context.shaders.list[handle];
}

//#undef VKGLOBAL_PARM_OFFSET
//#undef VKGLOBAL_PARMS_OFFSET
//#define VKGLOBAL_PARM_OFFSET(p) (int)offsetof(VKGlobalUniformObject_t, p); printf("yyy " #p " %d\n", offsetof(VKGlobalUniformObject_t, p));
//#define VKGLOBAL_PARMS_OFFSET(p,n) (int)(offsetof(VKGlobalUniformObject_t, p) + (n) * sizeof(((VKGlobalUniformObject_t *)0)->p[0])); printf("yyy " #p "[%d] %d\n",n, (offsetof(VKGlobalUniformObject_t, p) + (n) * sizeof(((VKGlobalUniformObject_t *)0)->p[0])));
static void RB_VK_GetOffsets(shaderProgram_t *shader)
{
	shader->localLightOrigin = VKGLOBAL_PARM_OFFSET(lightOrigin);
	shader->localViewOrigin = VKGLOBAL_PARM_OFFSET(viewOrigin);
	shader->lightProjectionS = VKGLOBAL_PARM_OFFSET(lightProjectionS);
	shader->lightProjectionT = VKGLOBAL_PARM_OFFSET(lightProjectionT);
	shader->lightProjectionQ = VKGLOBAL_PARM_OFFSET(lightProjectionQ);
	shader->lightFalloff = VKGLOBAL_PARM_OFFSET(lightFalloff);
	shader->bumpMatrixS = VKGLOBAL_PARM_OFFSET(bumpMatrixS);
	shader->bumpMatrixT = VKGLOBAL_PARM_OFFSET(bumpMatrixT);
	shader->diffuseMatrixS = VKGLOBAL_PARM_OFFSET(diffuseMatrixS);
	shader->diffuseMatrixT = VKGLOBAL_PARM_OFFSET(diffuseMatrixT);
	shader->specularMatrixS = VKGLOBAL_PARM_OFFSET(specularMatrixS);
	shader->specularMatrixT = VKGLOBAL_PARM_OFFSET(specularMatrixT);
	shader->colorModulate = VKGLOBAL_PARM_OFFSET(colorModulate);
	shader->colorAdd = VKGLOBAL_PARM_OFFSET(colorAdd);
	shader->diffuseColor = VKGLOBAL_PARM_OFFSET(diffuseColor);
	shader->specularColor = VKGLOBAL_PARM_OFFSET(specularColor);
	shader->glColor = VKGLOBAL_PARM_OFFSET(glColor);
	shader->alphaTest = VKGLOBAL_PARM_OFFSET(alphaTest);
	shader->specularExponent = VKGLOBAL_PARM_OFFSET(specularExponent);

	shader->eyeOrigin = VKGLOBAL_PARM_OFFSET(viewOrigin); // TODO
	shader->localEyeOrigin = VKGLOBAL_PARM_OFFSET(viewOrigin); // TODO
	shader->nonPowerOfTwo = VKGLOBAL_PARM_OFFSET(nonPowerOfTwo);
	shader->windowCoords = VKGLOBAL_PARM_OFFSET(windowCoords);

	shader->modelViewProjectionMatrix = VKGLOBAL_PARM_OFFSET(modelViewProjectionMatrix);

	shader->modelMatrix = VKGLOBAL_PARM_OFFSET(modelMatrix);
	shader->textureMatrix = VKGLOBAL_PARM_OFFSET(textureMatrix);
	//k: add modelView matrix uniform
	shader->modelViewMatrix = VKGLOBAL_PARM_OFFSET(modelViewMatrix);
	shader->projectionMatrix = VKGLOBAL_PARM_OFFSET(projectionMatrix);
	//k: add clip plane uniform
	shader->clipPlane = VKGLOBAL_PARM_OFFSET(clipPlane);
	//k: add fog matrix uniform
	shader->fogMatrix = VKGLOBAL_PARM_OFFSET(fogMatrix);
	//k: add fog color uniform
	shader->fogColor = VKGLOBAL_PARM_OFFSET(fogColor);
	//k: add texgen S T Q uniform
	shader->texgenS = VKGLOBAL_PARM_OFFSET(texgenS);
	shader->texgenT = VKGLOBAL_PARM_OFFSET(texgenT);
	shader->texgenQ = VKGLOBAL_PARM_OFFSET(texgenQ);

	int i;
	for (i = 0; i < MAX_VERTEX_PARMS; i++) {
		shader->u_vertexParm[i] = VKGLOBAL_PARMS_OFFSET(vertexParm, i);
	}
#if defined(_GLSL_PROGRAM) || defined(_RAVEN) || defined(_HUMANHEAD) //karin: fragment shader parms //karin: fragment shader parms
    for (i = 0; i < MAX_FRAGMENT_PARMS; i++) {
		shader->u_fragmentParm[i] = VKGLOBAL_PARMS_OFFSET(fragmentParm, i);
    }
#endif

	for (i = 0; i < MAX_FRAGMENT_IMAGES; i++) {
		shader->u_fragmentMap[i] = i;
	}
	//k: add cubemap texture units
	for ( i = 0; i < MAX_FRAGMENT_IMAGES; i++ ) {
		shader->u_fragmentCubeMap[i] = i;
	}

	for (i = 0; i < MAX_UNIFORM_PARMS; i++) {
		shader->u_uniformParm[i] = VKGLOBAL_PARMS_OFFSET(uniformParm, i);
	}

    for (i = 0; i < MAX_MEGATEXTURE_PARMS; i++) {
        shader->u_megaTextureLevel[i] = VKGLOBAL_PARMS_OFFSET(megaTextureLevel, i);
    }

#ifdef _SHADOW_MAPPING
	shader->shadowMVPMatrix = VKGLOBAL_PARM_OFFSET(shadowMVPMatrix);
    shader->globalLightOrigin = VKGLOBAL_PARM_OFFSET(globalLightOrigin);
#endif

	// get attribute location
	shader->attr_TexCoord = PC_ATTRIB_INDEX_ST;
	shader->attr_Tangent = PC_ATTRIB_INDEX_TANGENT;
	shader->attr_Bitangent = PC_ATTRIB_INDEX_BITANGENT;
	shader->attr_Normal = PC_ATTRIB_INDEX_NORMAL;
	shader->attr_Vertex = PC_ATTRIB_INDEX_VERTEX;
	shader->attr_Color = PC_ATTRIB_INDEX_COLOR;

#if 0
	for(int i = offsetof(shaderProgram_t, glColor); i < offsetof(shaderProgram_t, name); i += 4)
	{
		Sys_Printf("Uniform location: %d -> %d\n", i, *(int*)(((char *)shader) +i));
	}
#endif
}

// Only for compat with OpenGL
static idList<byte> cacheBinary;
static VKShaderHandle_t cacheShader;

int RB_VK_GetCacheShaderBinary(byte **ret)
{
	const int len = cacheBinary.Num();

	if (ret)
	{
		if (len == 0)
			*ret = NULL;
		else
		{
			*ret = (byte *)malloc(len);
			memcpy(*ret, cacheBinary.Ptr(), len);
		}
	}

	cacheBinary.Clear();
	return len;
}

void RB_VK_WriteCacheShaderBinary(const char *path, const byte *binary, int length)
{
	idStr vertexFullPath = path;
	vertexFullPath.SetFileExtension(GLSL_VERTEX_SHADER_BINARY_DATA_EXT);
	idStr fragmentFullPath = path;
	fragmentFullPath.SetFileExtension(GLSL_FRAGMENT_SHADER_BINARY_DATA_EXT);
	common->Printf("    Write GLSL spirv shader data: %s, %s\n", vertexFullPath.c_str(), fragmentFullPath.c_str());
	const byte *ptr = binary;
	int vertexLength = *(int *)ptr;
	ptr += 4;
	fileSystem->WriteFile(vertexFullPath, ptr, vertexLength);
	ptr += vertexLength;
	int fragmentLength = *(int *)ptr;
	ptr += 4;
	fileSystem->WriteFile(fragmentFullPath, ptr, fragmentLength);
	VKASSERT(ptr + fragmentLength == binary + length);
}

int RB_VK_ReadShaderBinaryData(const char *path, byte **ret)
{
	idStr vertexFullPath = path;
	vertexFullPath.SetFileExtension(GLSL_VERTEX_SHADER_BINARY_DATA_EXT);
	idStr fragmentFullPath = path;
	fragmentFullPath.SetFileExtension(GLSL_FRAGMENT_SHADER_BINARY_DATA_EXT);

	idFile *vertexFile = NULL;
	idFile *fragmentFile = NULL;
	int vertexLength = 0;
	int fragmentLength = 0;
	int length = -1;

	do
	{
		vertexFile = fileSystem->OpenFileRead(vertexFullPath, false);
		if(!vertexFile)
		{
			common->Printf("    Can not load GLSL vertex shader spirv file: %s\n", vertexFullPath.c_str());
			break;
		}

		vertexLength = vertexFile->Length();
		if (vertexLength == 0)
		{
			break;
		}

		fragmentFile = fileSystem->OpenFileRead(fragmentFullPath, false);
		if(!fragmentFile)
		{
			common->Printf("    Can not load GLSL fragment shader spirv file: %s\n", fragmentFullPath.c_str());
			break;
		}

		fragmentLength = fragmentFile->Length();
		if (fragmentLength == 0)
		{
			break;
		}

		length = vertexLength + fragmentLength + 4 * 2;
		if (ret)
		{
			*ret = (byte *)malloc(length);
			byte *ptr = *ret;
			*(int *)ptr = vertexLength;
			ptr += 4;
			if(vertexFile->Read(ptr, vertexLength) != vertexLength)
			{
				common->Printf("    Can not read GLSL vertex shader spirv file: %s\n", vertexFullPath.c_str());
				length = -2;
				break;
			}

			ptr += vertexLength;
			*(int *)ptr = fragmentLength;
			ptr += 4;
			if(fragmentFile->Read(ptr, fragmentLength) != fragmentLength)
			{
				common->Printf("    Can not read GLSL fragment shader spirv file: %s\n", fragmentFullPath.c_str());
				length = -3;
				break;
			}
		}

	} while (false);

	if (vertexFile)
		fileSystem->CloseFile(vertexFile);
	if (fragmentFile)
		fileSystem->CloseFile(fragmentFile);

	if (length <= 0 && *ret)
	{
		free(*ret);
		*ret = NULL;
	}

	return length;
}

void RB_VK_RemoveShaderBinaryCache(const char *path)
{
	idStr fullPath = path;
    bool p = false;

    const char *exts[] = {
    	GLSL_SHADER_BINARY_HEADER_EXT,
        GLSL_VERTEX_SHADER_BINARY_DATA_EXT,
        GLSL_FRAGMENT_SHADER_BINARY_DATA_EXT,
    };

	for(int i = 0; i < sizeof(exts) / sizeof(exts[0]); i++)
	{
		fullPath.SetFileExtension(exts[i]);
		if(fileSystem->ReadFile(fullPath, NULL, NULL) >= 0)
		{
			fileSystem->RemoveFile(fullPath);
			p = true;
		}
	}

	if(p)
		common->Printf("    Remove GLSL shader spirv cache file: %s" "/" GLSL_VERTEX_SHADER_BINARY_DATA_EXT ", " GLSL_FRAGMENT_SHADER_BINARY_DATA_EXT "\n", fullPath.c_str());
}

static int RB_VK_ParseSpirvUniformBlock(const VKSpirvResource_t *resource, VKUniformBlockMemberMap_t **ret, int *num)
{
	for (int i_set = 0; i_set < resource->count; i_set++) {
		const VKSpirvSet_t *set = &resource->sets[i_set];

		for (int i_binding = 0; i_binding < set->count; i_binding++) {
			const VKSpirvBinding_t *layout_binding = &set->bindings[i_binding];

			if(layout_binding->type == ST_UNIFORM)
			{
				if (layout_binding->uniformBlock.numMembers > 0)
				{
					VKUniformBlockMemberMap_t *members = (VKUniformBlockMemberMap_t *)VKMALLOCT(sizeof(*members) * layout_binding->uniformBlock.numMembers, RB_VK_ParseSpirvUniformBlock);

					for (int i_member = 0; i_member < layout_binding->uniformBlock.numMembers; i_member++) {
						const VKSpirvUniformMember_t *member = &layout_binding->uniformBlock.members[i_member];
						VKUniformBlockMemberMap_t *map = &members[i_member];
						VKASSERT(member->name[0]);

						int uboOffset = R_VK_GetGlobalUBOShaderOffset(member->name);
						VKASSERT(uboOffset >= 0);

						map->name = MD5_BlockChecksum(member->name, (int)strlen(member->name));
						map->uboOffset = uboOffset;
						map->offset = member->offset;
						map->size = member->size;
						switch (member->type)
						{
							case SVT_vec4:
								map->transform = &R_VK_TransformShaderUniform4f;
								break;
							case SVT_mat4:
								map->transform = &R_VK_TransformShaderUniformMatrix4f;
								break;
							case SVT_float:
								map->transform = &R_VK_TransformShaderUniform1f;
								break;
							case SVT_mat4_array:
								map->transform = &R_VK_TransformShaderUniform;
								break;
							case SVT_vec2:
								map->transform = &R_VK_TransformShaderUniform2f;
								break;
							case SVT_bool:
							case SVT_int:
								map->transform = &R_VK_TransformShaderUniform1i;
								break;
							default:
								Sys_Error("Unexpected uniform block member type %d\n", member->type);
								break;
						}
						Sys_Printf("GetUniformLocation %2d %s: offset=%d, size=%d, global=%d\n", i_member, member->name, map->offset, map->size, map->uboOffset);
					}

					*ret = members;
					*num = layout_binding->uniformBlock.numMembers;
				}

				return layout_binding->uniformBlock.size;
			}
		}
	}

	*ret = NULL;
	*num = 0;
	return 0;
}

static int RB_VK_ParseSpirvSamplers(const VKSpirvResource_t *resource, VKUniformSamplerMap_t ret[], int *maxSamplerUnit)
{
	int num = 0;
	int maxUnit = -1;

	for (int i_set = 0; i_set < resource->count; i_set++) {
		const VKSpirvSet_t *set = &resource->sets[i_set];

		for (int i_binding = 0; i_binding < set->count; i_binding++) {
			const VKSpirvBinding_t *layout_binding = &set->bindings[i_binding];

			if(layout_binding->type == ST_SAMPLER)
			{
				VKUniformSamplerMap_t *map = &ret[num++];
				VKASSERT(layout_binding->sampler.name[0]);

				int texnum = VKBINDING_TRXTURES_INDEX(layout_binding->sampler.binding);
				VKASSERT(texnum >= 0 && texnum < VKBINDING_MAX_TRXTURE_UNITS);

				if (texnum > maxUnit)
					maxUnit = texnum;

				map->name = MD5_BlockChecksum(layout_binding->sampler.name, (int)strlen(layout_binding->sampler.name));
				map->index = texnum;
				switch (layout_binding->sampler.samplerType)
				{
					case SVT_sampler2D:
					case SVT_usampler2D:
						map->samplerType = TUT_2D;
						break;
					case SVT_samplerCube:
						map->samplerType = TUT_CUBEMAP;
						break;
					case SVT_sampler2DArrayShadow:
					case SVT_sampler2DArray:
						map->samplerType = TUT_2D_ARRAY;
						break;
					default:
						Sys_Error("Unexpected sampler type %d\n", layout_binding->sampler.type);
						break;
				}
				Sys_Printf("GetSamplerLocation %2d %s: index=%d, type=%s\n", i_binding, layout_binding->sampler.name, map->index, map->samplerType == TUT_2D_ARRAY ? "2DArray" : (map->samplerType == TUT_CUBEMAP ? "Cube" : "2D"));
			}
		}
	}

	*maxSamplerUnit = maxUnit;
	return num;
}

static void RB_VK_ParseShaderProgramSpirv(const uint8_t *vertexSpirv, int vertexSpirvLength, const uint8_t *fragmentSpirv, int fragmentSpirvLength, VKShaderHandle_t &ret)
{
	VKSpirvResource_t resource;
	VK_GLSL_GetSpirvResources((const uint32_t *)vertexSpirv, vertexSpirvLength / 4, &resource);
	VK_GLSL_PrintSpirvResource(&resource);
	ret.uboSize_vertex = RB_VK_ParseSpirvUniformBlock(&resource, &ret.shaderUBO_vertex, &ret.numShaderUBO_vertex);
	VK_GLSL_FreeSpirvResource(&resource);

	VK_GLSL_GetSpirvResources((const uint32_t *)fragmentSpirv, fragmentSpirvLength / 4, &resource);
	VK_GLSL_PrintSpirvResource(&resource);
	ret.uboSize_fragment = RB_VK_ParseSpirvUniformBlock(&resource, &ret.shaderUBO_fragment, &ret.numShaderUBO_fragment);
	ret.numSamplers = RB_VK_ParseSpirvSamplers(&resource, ret.samplers, &ret.maxSamplerUnit);
	VK_GLSL_FreeSpirvResource(&resource);
}

static void RB_VK_ParseSpirvUniformLocation(const VKUniformBlockBlockMap_t *block, VKGlobalUniformObjectLocation_t *ret)
{
	UBOX_LOCATION_NAME_ALL_CLEAR(ret);

	if (block)
	{
		for (int i = 0; i < block->num; i++)
		{
			*(int *)(((char *)ret) + block->members[i].uboOffset) = block->members[i].offset;
		}
	}
}

static bool RB_VK_CreateShaderSpirv(const char *name, const uint8_t *vertexSpirv, int vertexSpirvLength, const uint8_t *fragmentSpirv, int fragmentSpirvLength, VKShaderHandle_t &ret)
{
	if (vertexSpirvLength <= 0 || !vertexSpirv || fragmentSpirvLength <= 0 || !fragmentSpirv)
		return false;

	VkShaderModule *vertexShaderModule = NULL;
	VkShaderModule *fragmentShaderModule = NULL;
	VKHandle_t vertexHandle = VKHANDLE_INVALID;
	VKHandle_t fragmentHandle = VKHANDLE_INVALID;

	vertexHandle = VK_AllocShader(&vertexShaderModule);
	*vertexShaderModule = VK_CreateShaderModule(vertexSpirv, vertexSpirvLength);

	if (!*vertexShaderModule)
		return false;

	fragmentHandle = VK_AllocShader(&fragmentShaderModule);
	*fragmentShaderModule = VK_CreateShaderModule(fragmentSpirv, fragmentSpirvLength);

	if (!*fragmentShaderModule)
		return false;

	if (*vertexShaderModule && *fragmentShaderModule)
	{
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_SHADER_MODULE, (uint64_t)*vertexShaderModule, "shader::vertex%d::%s", vertexHandle, name);
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_SHADER_MODULE, (uint64_t)*fragmentShaderModule, "shader::fragment%d::%s", fragmentHandle, name);

		RB_VK_ParseShaderProgramSpirv(vertexSpirv, vertexSpirvLength, fragmentSpirv, fragmentSpirvLength, ret);

		ret.vertexHandle = vertexHandle;
		ret.fragmentHandle = fragmentHandle;
		ret.vertexShader = *vertexShaderModule;
		ret.fragmentShader = *fragmentShaderModule;
		return true;
	}

	return true;
}

bool RB_VK_CreateShaderProgramFromBinary(const char *name, const byte *binary, int length)
{
	const byte *ptr = binary;
	int vertexSpirvLength = *(int *)ptr;
	ptr += 4;
	const uint8_t *vertexSpirv = (const uint8_t *)ptr;

	ptr += vertexSpirvLength;
	int fragmentSpirvLength = *(int *)ptr;
	ptr += 4;
	const uint8_t *fragmentSpirv = (const uint8_t *)ptr;

	VKASSERT(fragmentSpirv + fragmentSpirvLength == binary + length);

	VKZERO(cacheShader);
	bool success = RB_VK_CreateShaderSpirv(name, vertexSpirv, vertexSpirvLength, fragmentSpirv, fragmentSpirvLength, cacheShader);

	if (!success)
		VKZERO(cacheShader);

	return success;
}



ID_INLINE static void R_VK_TransformUniformObjectDynamic(VKUniformBlockBlockMap_t *block, void *dst, int size)
{
	for (int i = 0; i < block->num; i++)
	{
		block->members[i].transform(&block->members[i], dst, size);
	}
}

void R_VK_TransformVertexUniformDynamic(VKShaderProgram_t *program)
{
	VKASSERT(program->shaderUBO_vertex);
	R_VK_TransformUniformObjectDynamic(program->shaderUBO_vertex, program->ubo_vertex, program->uboSize_vertex);
}

void R_VK_TransformFragmentUniformDynamic(VKShaderProgram_t *program)
{
	VKASSERT(program->shaderUBO_fragment);
	R_VK_TransformUniformObjectDynamic(program->shaderUBO_fragment, program->ubo_fragment, program->uboSize_fragment);
}

static void R_VK_TransformUniformDynamic(VKShaderProgram_t *program)
{
	R_VK_TransformVertexUniformDynamic(program);
	R_VK_TransformFragmentUniformDynamic(program);
}


ID_INLINE static void R_VK_ClearUniformObjectDynamic(VKUniformBlockBlockMap_t *block)
{
	for (int i = 0; i < block->num; i++)
	{
		R_VK_ClearUniform(block->members[i].uboOffset);
	}
}

void R_VK_ClearVertexUniformDynamic(VKShaderProgram_t *program)
{
	VKASSERT(program->shaderUBO_vertex);
	R_VK_ClearUniformObjectDynamic(program->shaderUBO_vertex);
}

void R_VK_ClearFragmentUniformDynamic(VKShaderProgram_t *program)
{
	VKASSERT(program->shaderUBO_fragment);
	R_VK_ClearUniformObjectDynamic(program->shaderUBO_fragment);
}

static void R_VK_ClearUniformDynamic(VKShaderProgram_t *program)
{
	R_VK_ClearVertexUniformDynamic(program);
	R_VK_ClearFragmentUniformDynamic(program);
}


ID_INLINE static void R_VK_CheckUniformObjectDynamic(VKUniformBlockBlockMap_t *block)
{
	for (int i = 0; i < block->num; i++)
	{
		R_VK_CheckUniform(block->members[i].uboOffset);
	}
}

void R_VK_CheckVertexUniformDynamic(VKShaderProgram_t *program)
{
	VKASSERT(program->shaderUBO_vertex);
	R_VK_CheckUniformObjectDynamic(program->shaderUBO_vertex);
}

void R_VK_CheckFragmentUniformDynamic(VKShaderProgram_t *program)
{
	VKASSERT(program->shaderUBO_fragment);
	R_VK_CheckUniformObjectDynamic(program->shaderUBO_fragment);
}

static void R_VK_CheckUniformDynamic(VKShaderProgram_t *program)
{
	R_VK_CheckVertexUniformDynamic(program);
	R_VK_CheckFragmentUniformDynamic(program);
}



ID_INLINE static void RB_VK_LoadCacheShader(VKShaderHandle_t &ret)
{
	ret = cacheShader;
	VKZERO(cacheShader);
}

static bool RB_VK_CacheShaderBinary(uint8_t *vertexSpirv, int vertexSpirvLength, uint8_t *fragmentSpirv, int fragmentSpirvLength)
{
	cacheBinary.Clear();

	cacheBinary.AppendPODData(&vertexSpirvLength, 4);
	cacheBinary.AppendPODData(vertexSpirv, vertexSpirvLength);
	cacheBinary.AppendPODData(&fragmentSpirvLength, 4);
	cacheBinary.AppendPODData(fragmentSpirv, fragmentSpirvLength);

	return cacheBinary.Num() > 0;
}

static int RB_VK_LoadShaderProgram(
		const char *name,
        int type,
		shaderProgram_t * const program,
		const char *default_vertex_shader_source,
		const char *default_fragment_shader_source,
		const char *vertex_shader_source_file,
		const char *fragment_shader_source_file,
		const char *macros,
		VKShaderHandle_t &ret
		)
{
    enum {
        VK_LOAD_EXTERNAL_SOURCE = 1,
        VK_LOAD_BUILT_IN_SOURCE = 2,
        VK_LOAD_EXTERNAL_SPIRV = 3,
        VK_LOAD_BUILT_IN_SPIRV = 4,
    };
	// R_InitShaderProgram(program)
	VkShaderModule *vertexShaderModule = NULL;
	VkShaderModule *fragmentShaderModule = NULL;
	VKHandle_t vertexHandle = VKHANDLE_INVALID;
	VKHandle_t fragmentHandle = VKHANDLE_INVALID;

	common->Printf("\nLoad Vulkan GLSL shader program: %s -> %d\n", name, type);
    int step = 1;

    if(harm_r_useGLSLShaderBinaryCache.GetInteger() == 2)
    {
        common->Printf(" %d. Load external shader spirv:\n", step);
        if(RB_GLSL_LoadShaderBinaryCacheUncheck(program, name, type, true))
        {
        	RB_VK_LoadCacheShader(ret);
            common->Printf("    Load external shader spirv success!\n");
            return VK_LOAD_EXTERNAL_SPIRV;
        }
        step++;

        common->Printf(" %d. Load built-in shader spirv:\n", step);
        if(RB_GLSL_LoadShaderBinaryCacheUncheck(program, name, type, false))
        {
        	RB_VK_LoadCacheShader(ret);
            common->Printf("    Load built-in shader spirv success!\n");
            return VK_LOAD_EXTERNAL_SPIRV;
        }
        step++;
    }

	common->Printf(" %d. Load external shader source: Vertex(%s), Fragment(%s)\n", step, vertex_shader_source_file, fragment_shader_source_file);

    // Load external GLSL shader source
    idStr vertexShaderStr;
    idStr vertexFullPath = vertex_shader_source_file;
    int vertexFileBuffer = RB_GLSL_ReadExternalShaderSource(vertexFullPath, vertexShaderStr);
    common->Printf("    Load Vulkan GLSL shader file: %s -> %s\n", vertexFullPath.c_str(), vertexFileBuffer ? "success" : "fail");
    idStr fragmentShaderStr;
    idStr fragmentFullPath = fragment_shader_source_file;
    int fragmentFileBuffer = RB_GLSL_ReadExternalShaderSource(fragmentFullPath, fragmentShaderStr);
	common->Printf("    Load Vulkan GLSL shader file: %s -> %s\n", fragmentFullPath.c_str(), fragmentFileBuffer ? "success" : "fail");

	uint8_t *vertexSpirv = NULL;
	int vertexSpirvLength = 0;
	uint8_t *fragmentSpirv = NULL;
	int fragmentSpirvLength = 0;
	bool success = false;

    if(vertexFileBuffer && fragmentFileBuffer)
    {
        // Create external GLSL shader with spirv
        if(harm_r_useGLSLShaderBinaryCache.GetBool())
        {
            common->Printf("    Load and check external shader spirv: Vertex(%s), Fragment(%s)\n", vertex_shader_source_file, fragment_shader_source_file);
            if(RB_GLSL_LoadShaderBinaryCache(program, name, vertexShaderStr, fragmentShaderStr, type, true))
            {
        		RB_VK_LoadCacheShader(ret);
                common->Printf("    Load and check external shader spirv success!\n");
                return VK_LOAD_EXTERNAL_SPIRV;
            }
        }

        // Create external GLSL shader with source
    	do
    	{
    		vertexSpirvLength = VK_GLSL_LoadShaderData(vertexFullPath.c_str(), vertexShaderStr.c_str(), &vertexSpirv, SST_VERTEX, VKGLSL_SPIRV_OPTIMIZATION, macros);
    		if (vertexSpirvLength <= 0)
			{
				RB_GLSL_PrintShaderSource(vertexFullPath, vertexShaderStr);
    			break;
			}

    		fragmentSpirvLength = VK_GLSL_LoadShaderData(fragmentFullPath.c_str(), fragmentShaderStr.c_str(), &fragmentSpirv, SST_FRAGMENT, VKGLSL_SPIRV_OPTIMIZATION, macros);
    		if (fragmentSpirvLength <= 0)
			{
				RB_GLSL_PrintShaderSource(fragmentFullPath, fragmentShaderStr);
    			break;
			}

    		success = RB_VK_CreateShaderSpirv(name, vertexSpirv, vertexSpirvLength, fragmentSpirv, fragmentSpirvLength, ret);
    		if (!success)
    			break;

    		common->Printf("    Load external shader program success!\n");

    		// Cache external GLSL shader spirv
    		if(harm_r_useGLSLShaderBinaryCache.GetBool())
    		{
				RB_VK_CacheShaderBinary(vertexSpirv, vertexSpirvLength, fragmentSpirv, fragmentSpirvLength);
    			RB_GLSL_CacheShaderBinary(program->program, name, vertexShaderStr, fragmentShaderStr, type, true);
    		}
    	} while (false);

    	if (vertexSpirv)
    	{
    		VK_GLSL_FreeSource(vertexSpirv);
    	}
    	if (fragmentSpirv)
    	{
    		VK_GLSL_FreeSource(fragmentSpirv);
    	}

    	if (success)
    	{
    		return VK_LOAD_EXTERNAL_SOURCE;
    	}
    }

    step++;
    // Load built-in GLSL shader source
    common->Printf(" %d. Load built-in shader source\n", step);
    idStr vs;
    RB_GLSL_ExpandMacros(vs, default_vertex_shader_source, macros, harm_r_useHighPrecision.GetInteger());
    idStr fs;
    RB_GLSL_ExpandMacros(fs, default_fragment_shader_source, macros, harm_r_useHighPrecision.GetInteger());

    // Create built-in GLSL shader with spirv
    if(harm_r_useGLSLShaderBinaryCache.GetBool())
    {
        common->Printf("    Load and check built-in shader spirv\n");
        if(RB_GLSL_LoadShaderBinaryCache(program, name, vs, fs, type, false))
        {
        	RB_VK_LoadCacheShader(ret);
            common->Printf("    Load and check built-in shader spirv success!\n");
            return VK_LOAD_BUILT_IN_SPIRV;
        }
    }

	// Create built-in GLSL shader with source
	do
	{
		vertexSpirvLength = VK_GLSL_LoadShaderData(vertexFullPath.c_str(), vs.c_str(), &vertexSpirv, SST_VERTEX, VKGLSL_SPIRV_OPTIMIZATION, macros);
		if (vertexSpirvLength <= 0)
		{
			idStr innerName("<builtin>/");
			innerName.Append(name);
			innerName.Append(".vert");
			RB_GLSL_PrintShaderSource(innerName.c_str(), vs);
			break;
		}

		fragmentSpirvLength = VK_GLSL_LoadShaderData(fragmentFullPath.c_str(), fs.c_str(), &fragmentSpirv, SST_FRAGMENT, VKGLSL_SPIRV_OPTIMIZATION, macros);
		if (fragmentSpirvLength <= 0)
		{
			idStr innerName("<builtin>/");
			innerName.Append(name);
			innerName.Append(".frag");
			RB_GLSL_PrintShaderSource(innerName.c_str(), fs);
			break;
		}

		success = RB_VK_CreateShaderSpirv(name, vertexSpirv, vertexSpirvLength, fragmentSpirv, fragmentSpirvLength, ret);

		if (!success)
			break;

		// Cache built-in GLSL shader spirv
		if(harm_r_useGLSLShaderBinaryCache.GetBool())
		{
			RB_VK_CacheShaderBinary(vertexSpirv, vertexSpirvLength, fragmentSpirv, fragmentSpirvLength);
			RB_GLSL_CacheShaderBinary(program->program, name, vs, fs, type, false);
		}

		common->Printf("    Load built-in shader program success!\n");

	} while (false);

	if (vertexSpirv)
	{
		VK_GLSL_FreeSource(vertexSpirv);
	}
	if (fragmentSpirv)
	{
		VK_GLSL_FreeSource(fragmentSpirv);
	}

	if (success)
	{
		return VK_LOAD_BUILT_IN_SOURCE;
	}

	SHADER_ERROR("    Load built-in shader program fail!\n");
	return -1;
}

#define SHADER_PROGRAM_SAMPLERS_DECL(texUnits, ...) texUnits, { __VA_ARGS__ }

typedef struct VKShaderProp_t
{
	const char *name;
	int type;
	int uboSize_vertex;
	int uboSize_fragment;
#if VKUSING_PRECOMPILED_SHADER_INFO
	VKCopyUniform_f copyUniform_vertex;
	VKCopyUniform_f copyUniform_fragment;
	VKClearUniformState_f clearUniformState_vertex;
	VKClearUniformState_f clearUniformState_fragment;
	VKCheckUniformState_f checkUniformState_vertex;
	VKCheckUniformState_f checkUniformState_fragment;
	VKGetProgramLocation_f getUniformLocation_vertex;
	VKGetProgramLocation_f getUniformLocation_fragment;
#else
#undef VERTEX_UBO_DEFINE
#undef FRAGMENT_UBO_DEFINE
#undef UBO0_TRANSFORM_NAME
#undef UBO1_TRANSFORM_NAME
#undef UBO0_CLEAR_NAME
#undef UBO1_CLEAR_NAME
#undef UBO0_CHECK_NAME
#undef UBO1_CHECK_NAME
#undef UBO0_LOCATION_NAME
#undef UBO1_LOCATION_NAME
#undef UBOX_LOCATION_NAME_ALL_CLEAR

#define VERTEX_UBO_DEFINE(x) 0
#define FRAGMENT_UBO_DEFINE(x) 0
#define UBO0_TRANSFORM_NAME(x) vk_backend
#define UBO1_TRANSFORM_NAME(x) vk_backend
#define UBO0_CLEAR_NAME(x) vk_backend
#define UBO1_CLEAR_NAME(x) vk_backend
#define UBO0_CHECK_NAME(x) vk_backend
#define UBO1_CHECK_NAME(x) vk_backend
#define UBO0_LOCATION_NAME(x) vk_backend
#define UBO1_LOCATION_NAME(x) vk_backend
#define UBOX_LOCATION_NAME_ALL_CLEAR vk_backend
	void *copyUniform_vertex_placeholder;
	void *copyUniform_fragment_placeholder;
	void *clearUniformState_vertex_placeholder;
	void *clearUniformState_fragment_placeholder;
	void *checkUniformState_vertex_placeholder;
	void *checkUniformState_fragment_placeholder;
	void *getUniformLocation_vertex_placeholder;
	void *getUniformLocation_fragment_placeholder;
#endif
    globalState_t vertexInputAttribute;
#if VKUSING_PRECOMPILED_SHADER_INFO
	int numTextureUnits;
    int textureTypes[VKBINDING_MAX_TRXTURE_UNITS];
#else
#undef SHADER_PROGRAM_SAMPLERS_DECL
#define SHADER_PROGRAM_SAMPLERS_DECL(texUnits, ...) 0
	int numTextureUnits_placeholder;
#endif
} VKShaderProp_t;

#define SHADER_PROGRAM_PROP_DECL(nameVal, type, attrs, texUnits, ...) { \
	#nameVal, type, \
	sizeof(VERTEX_UBO_DEFINE(nameVal)), sizeof(FRAGMENT_UBO_DEFINE(nameVal)), \
	&UBO0_TRANSFORM_NAME(nameVal), &UBO1_TRANSFORM_NAME(nameVal), \
	&UBO0_CLEAR_NAME(nameVal), &UBO1_CLEAR_NAME(nameVal), \
	&UBO0_CHECK_NAME(nameVal), &UBO1_CHECK_NAME(nameVal), \
	&UBO0_LOCATION_NAME(nameVal), &UBO1_LOCATION_NAME(nameVal), \
	attrs, \
	SHADER_PROGRAM_SAMPLERS_DECL(texUnits, __VA_ARGS__) \
},

#define SHADER_PROGRAM_VERTEX_PROP_DECL(nameVal, type, attrs, texUnits, ...) { \
	#nameVal, type, \
	sizeof(VERTEX_UBO_DEFINE(nameVal)), 0, \
	&UBO0_TRANSFORM_NAME(nameVal), NULL, \
	&UBO0_CLEAR_NAME(nameVal), NULL, \
	&UBO0_CHECK_NAME(nameVal), NULL, \
	&UBO0_LOCATION_NAME(nameVal), &UBOX_LOCATION_NAME_ALL_CLEAR, \
	attrs, \
	SHADER_PROGRAM_SAMPLERS_DECL(texUnits, __VA_ARGS__) \
},

#define SHADER_PROGRAM_FRAGMENT_PROP_DECL(nameVal, type, attrs, texUnits, ...) { \
	#nameVal, type, \
	0, sizeof(FRAGMENT_UBO_DEFINE(nameVal)), \
	NULL, &UBO1_TRANSFORM_NAME(nameVal), \
	NULL, &UBO1_CLEAR_NAME(nameVal), \
	NULL, &UBO1_CHECK_NAME(nameVal), \
	&UBOX_LOCATION_NAME_ALL_CLEAR, &UBO1_LOCATION_NAME(nameVal), \
	attrs, \
	SHADER_PROGRAM_SAMPLERS_DECL(texUnits, __VA_ARGS__) \
},

static const VKShaderProp_t shaderProps[] = {
	SHADER_PROGRAM_PROP_DECL(interaction, SHADER_INTERACTION,
		VIA_ALL_BIT,
		6, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D )
	SHADER_PROGRAM_VERTEX_PROP_DECL(shadow, SHADER_SHADOW,
		VIA_VERTEX_BIT | VIA_VERTEX4_BIT,
		0)
	SHADER_PROGRAM_PROP_DECL(default, SHADER_DEFAULT,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_COLOR_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(zfill, SHADER_ZFILL,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(zfillClip, SHADER_ZFILLCLIP,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		2, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(cubemap, SHADER_CUBEMAP,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_COLOR_BIT | VIA_TEXCOORD3_BIT,
		1, TUT_CUBEMAP)
	SHADER_PROGRAM_PROP_DECL(environment, SHADER_ENVIRONMENT,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_COLOR_BIT | VIA_NORMAL_BIT,
		1, TUT_CUBEMAP)
	SHADER_PROGRAM_PROP_DECL(bumpyEnvironment, SHADER_BUMPY_ENVIRONMENT,
		VIA_ALL_BIT,
		2, TUT_CUBEMAP, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(fog, SHADER_FOG,
		VIA_VERTEX_BIT,
		2, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionPBR, SHADER_INTERACTION_PBR,
		VIA_ALL_BIT,
		6, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(blendLight, SHADER_BLENDLIGHT,
		VIA_VERTEX_BIT,
		2, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionBlinnPhong, SHADER_INTERACTION_BLINNPHONG,
		VIA_ALL_BIT,
		6, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(ambientLighting, SHADER_AMBIENT_LIGHTING,
		VIA_ALL_BIT,
		5, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_CUBEMAP)

#ifdef _GLOBAL_ILLUMINATION
	SHADER_PROGRAM_PROP_DECL(globalIllumination, SHADER_GLOBAL_ILLUMINATION,
		VIA_ALL_BIT,
		3, TUT_2D, TUT_2D, TUT_2D)
#endif

	SHADER_PROGRAM_PROP_DECL(diffuseCubemap, SHADER_DIFFUSECUBEMAP,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_COLOR_BIT | VIA_TEXCOORD3_BIT,
		1, TUT_CUBEMAP)
	SHADER_PROGRAM_PROP_DECL(texgen, SHADER_TEXGEN,
		VIA_VERTEX_BIT | VIA_COLOR_BIT,
		1, TUT_2D)

#if !defined(_SPLASHDAMAGE)
	SHADER_PROGRAM_PROP_DECL(colorProcess, SHADER_COLORPROCESS,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(heatHaze, SHADER_HEATHAZE,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		2, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(heatHazeWithMask, SHADER_HEATHAZE_WITH_MASK,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		3, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(heatHazeWithMaskAndVertex, SHADER_HEATHAZE_WITH_MASK_AND_VERTEX,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_COLOR_BIT,
		3, TUT_2D, TUT_2D, TUT_2D)
#endif

	SHADER_PROGRAM_VERTEX_PROP_DECL(megaTexture, SHADER_MEGATEXTURE,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_COLOR_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)

#ifdef _SHADOW_MAPPING
	SHADER_PROGRAM_VERTEX_PROP_DECL(depth, SHADER_DEPTH,
		VIA_VERTEX_BIT | VIA_VERTEX4_BIT,
		0)
	SHADER_PROGRAM_PROP_DECL(depthPerforated, SHADER_DEPTH_PERFORATED,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingPointLight, SHADER_INTERACTION_POINT_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingBlinnPhongPointLight, SHADER_INTERACTION_BLINNPHONG_POINT_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingPBRPointLight, SHADER_INTERACTION_PBR_POINT_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(ambientLightingShadowMappingPointLight, SHADER_AMBIENT_LIGHTING_POINT_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_CUBEMAP, TUT_NONE, TUT_2D_ARRAY, TUT_2D)

	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingParallelLight, SHADER_INTERACTION_PARALLEL_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingBlinnPhongParallelLight, SHADER_INTERACTION_BLINNPHONG_PARALLEL_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingPBRParallelLight, SHADER_INTERACTION_PBR_PARALLEL_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(ambientLightingShadowMappingParallelLight, SHADER_AMBIENT_LIGHTING_PARALLEL_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_CUBEMAP, TUT_NONE, TUT_2D_ARRAY, TUT_2D)

	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingSpotLight, SHADER_INTERACTION_SPOT_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingBlinnPhongSpotLight, SHADER_INTERACTION_BLINNPHONG_SPOT_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionShadowMappingPBRSpotLight, SHADER_INTERACTION_PBR_SPOT_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D_ARRAY, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(ambientLightingShadowMappingSpotLight, SHADER_AMBIENT_LIGHTING_SPOT_LIGHT,
		VIA_ALL_BIT,
		8, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_CUBEMAP, TUT_NONE, TUT_2D_ARRAY, TUT_2D)
#endif

#ifdef _STENCIL_SHADOW_IMPROVE
	SHADER_PROGRAM_PROP_DECL(interactionTranslucent, SHADER_INTERACTION_TRANSLUCENT,
		VIA_ALL_BIT,
		6, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionBlinnPhongTranslucent, SHADER_INTERACTION_PBR_TRANSLUCENT,
		VIA_ALL_BIT,
		6, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionPBRTranslucent, SHADER_INTERACTION_BLINNPHONG_TRANSLUCENT,
		VIA_ALL_BIT,
		6, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(ambientLightingTranslucent, SHADER_AMBIENT_LIGHTING_TRANSLUCENT,
		VIA_ALL_BIT,
		5, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_CUBEMAP)

	SHADER_PROGRAM_PROP_DECL(interactionSoft, SHADER_INTERACTION_SOFT,
		VIA_ALL_BIT,
		7, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionBlinnPhongSoft, SHADER_INTERACTION_PBR_SOFT,
		VIA_ALL_BIT,
		7, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(interactionPBRSoft, SHADER_INTERACTION_BLINNPHONG_SOFT,
		VIA_ALL_BIT,
		7, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(ambientLightingSoft, SHADER_AMBIENT_LIGHTING_SOFT,
		VIA_ALL_BIT,
		7, TUT_2D, TUT_2D, TUT_2D, TUT_2D, TUT_CUBEMAP, TUT_NONE, TUT_2D)
#endif

#ifdef _POSTPROCESS
	SHADER_PROGRAM_FRAGMENT_PROP_DECL(retro2Bit, SHADER_RETRO_2BIT,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_VERTEX2_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_FRAGMENT_PROP_DECL(retroC64, SHADER_RETRO_C64,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_VERTEX2_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_FRAGMENT_PROP_DECL(retroCPC, SHADER_RETRO_CPC,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_VERTEX2_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_FRAGMENT_PROP_DECL(retroGenesis, SHADER_RETRO_GENESIS,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_VERTEX2_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_FRAGMENT_PROP_DECL(retroPS1, SHADER_RETRO_PSX,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_VERTEX2_BIT,
		1, TUT_2D)
#endif

	SHADER_PROGRAM_PROP_DECL(depthToColor, SHADER_DEPTH_TO_COLOR,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_VERTEX2_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(stencilToColor, SHADER_STENCIL_TO_COLOR,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_VERTEX2_BIT,
		1, TUT_2D)

	SHADER_PROGRAM_PROP_DECL(enviroSuit, SHADER_ENVIROSUIT,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		2, TUT_2D, TUT_2D)

#ifdef _RAVEN
	SHADER_PROGRAM_PROP_DECL(displacement, SHADER_DISPLACEMENT,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		2, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(displacementcube, SHADER_DISPLACEMENTCUBE,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_NORMAL_BIT,
		3, TUT_CUBEMAP, TUT_2D, TUT_2D)
	SHADER_PROGRAM_VERTEX_PROP_DECL(multiplyblend, SHADER_MULTIPLYBLEND,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(sniperstretch2, SHADER_SNIPERSTRETCH2,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		2, TUT_2D, TUT_2D)
#endif

#ifdef _HUMANHEAD
	SHADER_PROGRAM_PROP_DECL(screeneffect, SHADER_SCREENEFFECT,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_COLOR_BIT,
		3, TUT_2D, TUT_NONE, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(radialblur, SHADER_RADIALBLUR,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_COLOR_BIT,
		1, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(liquid, SHADER_LIQUID,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_NORMAL_BIT | VIA_TANGENT_BIT | VIA_BITANGENT_BIT,
		3, TUT_CUBEMAP, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(membrane, SHADER_MEMBRANE,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_NORMAL_BIT | VIA_TANGENT_BIT | VIA_BITANGENT_BIT,
		5, TUT_NONE, TUT_2D, TUT_2D, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(distort, SHADER_DISTORT,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT | VIA_NORMAL_BIT | VIA_TANGENT_BIT | VIA_BITANGENT_BIT,
		2, TUT_2D, TUT_2D)
	SHADER_PROGRAM_PROP_DECL(screenprocess, SHADER_SCREENPROCESS,
		VIA_VERTEX_BIT | VIA_TEXCOORD_BIT,
		1, TUT_2D)
#endif
};

static const VKShaderProp_t * RB_VK_FindShaderProp(int type)
{
	const VKShaderProp_t *ptr = &shaderProps[0];
	for (int i = 0; i < COUNT_OF(shaderProps); i++, ptr++)
	{
		if (ptr->type == type)
			return ptr;
	}
	return NULL;
}

static const VKShaderProp_t * RB_VK_FindShaderProp(const char *name)
{
	const VKShaderProp_t *ptr = &shaderProps[0];
	for (int i = 0; i < COUNT_OF(shaderProps); i++, ptr++)
	{
		if (strcmp(ptr->name, name) == 0)
			return ptr;
	}
	return NULL;
}

static void RB_VK_CreatePipelineLayoutFromShaderProp(VKShaderProgram_t *program, const VKShaderProp_t *prop, const char *name, int type, const VKShaderHandle_t *shaderHandle)
{
	VKPTRZERO(program);

	program->vertexShader = shaderHandle->vertexShader;
	program->fragmentShader = shaderHandle->fragmentShader;
	program->vertexShaderHandle = shaderHandle->vertexHandle;
	program->fragmentShaderHandle = shaderHandle->fragmentHandle;

	program->vertexInputAttribute = prop->vertexInputAttribute;

	if (shaderHandle->numSamplers > 0)
	{
		program->samplers = (VKUniformSamplersMap_t *)VKMALLOCT(sizeof(*program->samplers), samplers);
		program->samplers->num = shaderHandle->numSamplers;

		for(int i = 0; i < shaderHandle->numSamplers; i++)
			program->samplers->samplers[i] = shaderHandle->samplers[i];
	}

#if VKUSING_PRECOMPILED_SHADER_INFO
	program->uboSize_vertex = GLSL_STD140_MEM_ALIGN(prop->uboSize_vertex);
	program->uboSize_fragment = GLSL_STD140_MEM_ALIGN(prop->uboSize_fragment);

	program->clearUniformState_vertex = prop->clearUniformState_vertex;
	program->clearUniformState_fragment = prop->clearUniformState_fragment;
	program->checkUniformState_vertex = prop->checkUniformState_vertex;
	program->checkUniformState_fragment = prop->checkUniformState_fragment;

	program->numTextureUnits = prop->numTextureUnits;
	for(int i = 0; i < program->numTextureUnits; i++)
		program->textureTypes[i] = prop->textureTypes[i];
#else
	program->uboSize_vertex = GLSL_STD140_MEM_ALIGN(shaderHandle->uboSize_vertex);
	program->uboSize_fragment = GLSL_STD140_MEM_ALIGN(shaderHandle->uboSize_fragment);

	program->numTextureUnits = shaderHandle->maxSamplerUnit + 1;
	for(int i = 0; i < program->numTextureUnits; i++)
		program->textureTypes[i] = TUT_NONE;
	for(int i = 0; i < shaderHandle->numSamplers; i++)
		program->textureTypes[shaderHandle->samplers[i].index] = shaderHandle->samplers[i].samplerType;
#endif

	program->numUBO = 0;
	program->ubo_vertex = program->uboSize_vertex > 0 ? VKMALLOC(program->uboSize_vertex, name) : NULL;
	program->ubo_fragment = program->uboSize_fragment > 0 ? VKMALLOC(program->uboSize_fragment, name) : NULL;
	if (program->ubo_vertex) program->numUBO++;
	if (program->ubo_fragment) program->numUBO++;

	if (shaderHandle->shaderUBO_vertex)
	{
		program->shaderUBO_vertex = (VKUniformBlockBlockMap_t *)VKMALLOCT(sizeof(*program->shaderUBO_vertex), shaderUBO_vertex);
		program->shaderUBO_vertex->members = shaderHandle->shaderUBO_vertex;
		program->shaderUBO_vertex->num = shaderHandle->numShaderUBO_vertex;
	}
	if (shaderHandle->shaderUBO_fragment)
	{
		program->shaderUBO_fragment = (VKUniformBlockBlockMap_t *)VKMALLOCT(sizeof(*program->shaderUBO_fragment), shaderUBO_fragment);
		program->shaderUBO_fragment->members = shaderHandle->shaderUBO_fragment;
		program->shaderUBO_fragment->num = shaderHandle->numShaderUBO_fragment;
	}

#if VKUSING_PRECOMPILED_SHADER_INFO
	program->copyUniform_vertex = prop->copyUniform_vertex;
	program->copyUniform_fragment = prop->copyUniform_fragment;

	prop->getUniformLocation_vertex(&program->uboLocation_vertex);
	prop->getUniformLocation_fragment(&program->uboLocation_fragment);
#else
	RB_VK_ParseSpirvUniformLocation(program->shaderUBO_vertex, &program->uboLocation_vertex);
	RB_VK_ParseSpirvUniformLocation(program->shaderUBO_fragment, &program->uboLocation_fragment);
#endif

	idStr::Copynz(program->name, name, sizeof(program->name));
	program->type = type;
	R_VK_CreatePipelineLayout(program);
	VKMAP_INIT(VKPipeline_t *, VKPipelineStateSet_t, program->pipelinePool, PIPELINE_POOL_INIT_SIZE, PIPELINE_POOL_GRANULARITY);
	Sys_Printf("Create shader: %d %s\n", prop->type, program->name);
}

static void RB_VK_InitShaderProgram(shaderProgram_t *shader, VKShaderHandle_t *shaderHandle)
{
	const VKShaderProp_t *prop = RB_VK_FindShaderProp(shader->type);
	if (!prop)
	{
#ifdef _RAVEN //karin: glsl/XXX
		const char *fullName = strrchr(shader->name, '/');
		prop = RB_VK_FindShaderProp(fullName + 1);
		if(!prop)
#endif
		return;
	}

	shader->vk_shader = (VKShaderProgram_t *)VKMALLOC(sizeof(*shader->vk_shader), shader->name);
	RB_VK_CreatePipelineLayoutFromShaderProp(shader->vk_shader, prop, shader->name, shader->type, shaderHandle);

	RB_VK_GetOffsets(shader);

	VKLIST_ALLOC(VKShaderProgram_t *, vk_backend.programs);
	*_vkc_value = shader->vk_shader;
}

bool RB_VK_LoadShaderProgramFromProp(const GLSLShaderProp *prop)
{
	if (!glConfig.isInitialized) {
		return false;
	}

	const char *vs;
	const char *fs;

	vs = prop->default_vertex_shader_source.c_str();
	fs = prop->default_fragment_shader_source.c_str();
	idStr macros = "_VULKAN";
	if(!prop->macros.IsEmpty())
	{
		macros.Append(",");
		macros.Append(prop->macros);
	}

	VKShaderHandle_t shaderHandle;
	VKZERO(shaderHandle);
	if(RB_VK_LoadShaderProgram(
			prop->name.c_str(),
			prop->type,
			prop->program,
			vs,
			fs,
			prop->vertex_shader_source_file.c_str(),
			prop->fragment_shader_source_file.c_str(),
			macros.c_str(),
			shaderHandle
	) < 0)
		return false;

	shaderProgram_t *shaderProgram = prop->program;
	int type = prop->type;
	const char *name = prop->name;

	idStr::Copynz(shaderProgram->name, name, sizeof(shaderProgram->name));
	shaderProgram->type = type;
	shaderProgram->program = vk_backend.programs.num;

	RB_VK_InitShaderProgram(shaderProgram, &shaderHandle);

	return true;
}

void R_VK_ResetShaderProgram(VKShaderProgram_t *program)
{
	program->descriptorSet[LS_UNIFORM] = VK_NULL_HANDLE;
	program->descriptorSet[LS_SAMPLER] = VK_NULL_HANDLE;
	VKZERO(program->uniformBuffer_vertex);
	VKZERO(program->uniformBuffer_fragment);
}

void R_VK_ListPipeline(const idCmdArgs &)
{
	common->Printf("Pipeline pool usage: %d/%d\n", vk_backend.programs.num, vk_backend.programs.size);

	VKShaderProgram_t *program;
	idStr str;
	VKLIST_FOREACH(VKShaderProgram_t *, vk_backend.programs, i)
	{
		program = vk_backend.programs.list[i];
		str.Clear();
		for (int n = 0; n < program->numTextureUnits; n++)
		{
			switch (program->textureTypes[n])
			{
				case TUT_CUBEMAP:
					str.Append("CubeMap");
					break;
				case TUT_2D_ARRAY:
					str.Append("2DArray");
					break;
				case TUT_2D:
					str.Append("2D");
					break;
				case TUT_NONE:
					str.Append("None");
					break;
			}
			str.Append(" ");
		}
		common->Printf("%3d: %s %p -> pipelines=%d/%d; UBO(%d) size: vertex=%d, fragment=%d; textures(%d): %s\n", i + 1, program->name, program->pipelineLayout->pipelineLayout,
			program->pipelinePool.num, program->pipelinePool.size,
			program->numUBO, program->uboSize_vertex, program->uboSize_fragment,
			program->numTextureUnits, str.c_str()
		);

		VKPipelineStateSet_t *st;
		VKMAP_FOREACH(VKPipeline_t *, VKPipelineStateSet_t, program->pipelinePool, i)
		{
			st = &program->pipelinePool.keys[i];
			str = R_VK_StateStr(*st);
			common->Printf("    %2d: %p -> %s\n", i + 1, program->pipelinePool.list[i]->pipeline, str.c_str());
		}
	}
}

void R_VK_FreeShaderProgram(VKShaderProgram_t *program)
{
	VKMAP_FREE(VKPipeline_t *, VKPipelineStateSet_t, program->pipelinePool);
	if (program->ubo_vertex)
		VKFREE(program->ubo_vertex);
	if (program->ubo_fragment)
		VKFREE(program->ubo_fragment);
	if (program->shaderUBO_vertex)
	{
		VKFREE(program->shaderUBO_vertex->members);
		VKFREE(program->shaderUBO_vertex);
	}
	if (program->shaderUBO_fragment)
	{
		VKFREE(program->shaderUBO_fragment->members);
		VKFREE(program->shaderUBO_fragment);
	}
	if (program->samplers)
		VKFREE(program->samplers);
	VKFREE(program);
}

void RB_VK_DeleteShaderProgram(shaderProgram_t *shaderProgram, bool deleteProgram)
{
	if (deleteProgram)
		return;

	if (!shaderProgram->vk_shader)
		return;

	common->Printf("Purge GLSL shader '%s': %d\n", shaderProgram->name, shaderProgram->program);

	VKShaderProgram_t *program = shaderProgram->vk_shader;
	VK_WaitDeviceIdle();

	VKMAP_FOREACH(VKPipeline_t *, VKPipelineStateSet_t, program->pipelinePool, i)
	{
		if(vk_backend.currentPipeline == program->pipelinePool.list[i])
			vk_backend.currentPipeline = NULL;
		VK_FreePipelineObject(program->pipelinePool.list[i]);
	}
	VKMAP_FREE(VKPipeline_t, VKPipelineStateSet_t, program->pipelinePool);

	VK_FreeShaderObject(program->pipelineLayout->vertexShader);
	VK_FreeShaderObject(program->pipelineLayout->fragmentShader);
	VK_FreePipelineLayoutObject(program->pipelineLayout);

	if(vk_backend.currentProgram == program)
		R_VK_UseProgram(NULL);

	VKLIST_FINDINDEX(VKShaderProgram_t *, vk_backend.programs, program, VKCMP_EQUALS);
	VKLIST_FREESLOT(VKShaderProgram_t *, vk_backend.programs, _vkc_index);
	R_VK_FreeShaderProgram(program);

	shaderProgram->vk_shader = NULL;
}

