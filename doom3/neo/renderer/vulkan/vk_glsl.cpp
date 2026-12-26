#include "vk_glsl.h"

#define SPIRV_REFLECT 1
#define SPIRV_CROSS 2
//#define _SPIRV_PARSER SPIRV_CROSS

#include <algorithm>
#include <map>
#include <assert.h>

#include <glslang/Public/ShaderLang.h>
#include <glslang/Include/ResourceLimits.h>
#include <SPIRV/GlslangToSpv.h>
#if _SPIRV_PARSER == SPIRV_CROSS
#include <SPIRV-Cross/spirv_cross.hpp>
#else
#include <SPIRV-Reflect/spirv_reflect.h>
#endif

#ifdef _SPIRV_OPTIMIZER
#include <spirv-tools/optimizer.hpp>
#endif

#include "vk_container.h"

#define MAX_OSPATH 1024

#if 1
#define VKMALLOC(size, tag) malloc(size)
#define VKMALLOCT(size, tag) malloc(size)
#define VKFREE(ptr) free(ptr)
#else
#define _VULKAN_MEM_H
#define _VK_MEM_IMPL static
#include "vk_mem.inc.h"
#endif

static bool glslangInitialized = false;

const char *VKSpirvVarTypeNames[] = {
	NULL,
    "float",
    "vec2",
    "vec4",
    "mat4",
    "mat4[]",
    "int",
    "bool",
    "sampler2D",
    "samplerCube",
    "sampler2DArray",
    "sampler2DArrayShadow",
    "usampler2D",
};

//#define ID_VK_SAVE_SPV 1

/**
 * 直接读取文件内容
 * @param path 文件路径
 * @param data 返回字节数据
 * @return 文件长度
 */
int VK_GLSL_LoadFile(const char *path, uint8_t **data)
{
    FILE *file = fopen(path, "rb");
    if(!file)
        return -1;

    fseek(file, 0, SEEK_END);
    int length = (int)ftell(file);
    if(data && length > 0)
    {
        *data = (uint8_t *)VKMALLOC(length * sizeof(uint8_t), path);
        fseek(file, 0, SEEK_SET);
        fread(*data, sizeof(uint8_t), length, file);
    }
    fclose(file);
    return length;
}

int VK_GLSL_SaveFile(const char *path, uint8_t *data, int length)
{
    FILE *file = fopen(path, "wb");
    if(!file)
        return -1;

    fwrite(data, sizeof(uint8_t), length, file);
    int cur = ftell(file);
    fclose(file);
    return cur;
}

static int VK_GLSL_StrSplit(const char *str, char delim, char **tokens)
{
    if(!str || !str[0])
        return 0;

    const char *start = str;
    const char *index;
    int length = (int)strlen(str);
    int counter = 0;
    while((index = strchr(start, delim)))
    {
        if(index - start > 0)
        {
            counter++;
        }
        start = index + 1;
        if(index == str + length - 1)
            break;
    }
    if(start <= str + length - 1)
    {
        counter++;
    }

    if (tokens)
    {
        char *tmp = VKSTRDUP(str);
        int i = 0;
        char ch;
        char *cur = tmp;
        char *idx = tmp;
        while((idx = strchr(cur, delim)))
        {
            if(idx - cur > 0)
            {
                ch = cur[idx - cur];
                cur[idx - cur] = '\0';
                tokens[i] = VKSTRDUP(cur);
                cur[idx - cur] = ch;
                i++;
            }
            cur = idx + 1;
            if(idx == tmp + length - 1)
                break;
        }
        if(cur <= tmp + length - 1)
        {
            idx = tmp + length;
            ch = cur[idx - cur];
            cur[idx - cur] = '\0';
            tokens[i] = VKSTRDUP(cur);
            cur[idx - cur] = ch;
            i++;
        }
        free(tmp);
    }

    return counter;
}

static int VK_GLSL_FindNextLinePositionOfVersion(const char *res)
{
    const char *index = strstr(res, "#version");
    if(!index)
    {
        printf("GLSL shader source can not find '#version'\n.");
        return -1;
    }
    index = strchr(index, '\n');
    if(!index || index + 1 == res + strlen(res))
    {
        printf("GLSL shader source '#version' not completed\n.");
        return -1;
    }
    return (int)(index - res + 1); // previous char is '\n'
}

/**
#version XXX\n
\n
#define list[n]\n
\n
void main() {...}
 */
static char * VK_GLSL_InsertGlobalDefines(const char *res, const char *list[], int n)
{
    int index = VK_GLSL_FindNextLinePositionOfVersion(res);

    int grow = 1; // \n
    for (int i = 0; i < n; i++)
    {
    	// #define list[i]\n
        grow += (int)strlen("#define ");
        grow += (int)strlen(list[i]);
		grow += 1; // \n
    }
	grow += 1; // \n

    char *str = (char *)VKMALLOCT(strlen(res) + grow + 1, VK_GLSL_InsertGlobalDefines);
    *str = '\0';

    strncat(str, res, index);
    strcat(str, "\n");
    for (int i = 0; i < n; i++)
    {
        strcat(str, "#define ");
        strcat(str, list[i]);
        strcat(str, "\n");
    }
    strcat(str, "\n");

    strcat(str, res + index);

    return str;
}

static char * VK_GLSL_ExpandMacros(const char *source, const char *macros)
{
    if(!macros || !macros[0])
        return NULL;

    char **list;
    int n = VK_GLSL_StrSplit(macros, ',', NULL);
    if(0 == n)
        return NULL;
    list = (char **)VKMALLOCT(sizeof(*list) * n, VK_GLSL_ExpandMacros);
    VK_GLSL_StrSplit(macros, ',', list);

    char *str = VK_GLSL_InsertGlobalDefines(source, (const char **)list, n);

    for (int i = 0; i < n; i++)
    {
        free(list[i]);
    }
    VKFREE(list);

    return str;
}

static void VK_SaveSpvShaderFile(const char *path, const uint32_t *data, int length)
{
    const char *lastSlash = strrchr(path, '/');
    const char *lastBackSlash = strrchr(path, '\\');
    const char *lastSlashRes = NULL;
    if (lastSlash && lastBackSlash)
        lastBackSlash = lastBackSlash > lastSlash ? lastBackSlash : lastSlash;
    else if (lastSlash)
        lastSlashRes = lastSlash;
    else if (lastBackSlash)
        lastSlashRes = lastBackSlash;

    char tmp[MAX_OSPATH] = {0};
    if (lastSlashRes)
    {
        strncat(tmp, path, lastSlashRes - path + 1);
    }
    strcat(tmp, "spv/");
    strcat(tmp, lastSlashRes + 1);
    strcat(tmp, ".spv");

    printf("Save spirv %s\n", tmp);
    VK_GLSL_SaveFile(tmp, (uint8_t *)data, length);
}

int VK_GLSL_LoadShaderData(const char *path, const char *glslData, uint8_t **data, int stage, int opt, const char *marcos)
{
	int glslLength = (int)strlen(glslData);
	if (glslLength <= 0)
		return glslLength;

	char *glslText = (char *)VKMALLOC(glslLength + 1, path);
	snprintf(glslText, glslLength + 1, "%s", (char *)glslData);
	glslText[glslLength] = '\0';

	if (marcos && marcos[0])
	{
		char *str = VK_GLSL_ExpandMacros(glslText, marcos);
		if (str)
		{
			VKFREE(glslText);
			glslText = str;
		}
	}

	//printf("|%s|\n", glslText);
	uint32_t** data32 = (uint32_t**)data;
	int res = VK_GLSL_CompileSPIRV(path, glslText, stage, opt, data32);
	VKFREE(glslText);
#ifdef ID_VK_SAVE_SPV
	if (res > 0)
	{
		VK_SaveSpvShaderFile(path, *data32, res);
	}
#endif
	return res;
}

int VK_GLSL_LoadShaderFile(const char *path, uint8_t **data, int stage, int opt, const char *marcos)
{
    uint8_t *glslData = NULL;
    int glslLength = VK_GLSL_LoadFile(path, &glslData);
    if (glslLength <= 0)
        return glslLength;

    char *glslText = (char *)VKMALLOC(glslLength + 1, path);
    snprintf(glslText, glslLength + 1, "%s", (char *)glslData);
    glslText[glslLength] = '\0';
    VKFREE(glslData);

    if (marcos && marcos[0])
    {
        char *str = VK_GLSL_ExpandMacros(glslText, marcos);
        if (str)
        {
            VKFREE(glslText);
            glslText = str;
        }
    }

    //printf("|%s|\n", glslText);
    uint32_t** data32 = (uint32_t**)data;
    int res = VK_GLSL_CompileSPIRV(path, glslText, stage, opt, data32);
    VKFREE(glslText);
#ifdef ID_VK_SAVE_SPV
    if (res > 0)
    {
        VK_SaveSpvShaderFile(path, *data32, res);
    }
#endif
    return res;
}

static void VK_GLSL_InitCompiler()
{
	if( !glslangInitialized )
	{
		glslang::InitializeProcess();
		glslangInitialized = true;
	}
}

static void VK_GLSL_FreeSpirvBinding(VKSpirvBinding_t *binding)
{
	if (binding->type == ST_UNIFORM && binding->uniformBlock.members)
		free(binding->uniformBlock.members);
}

static void VK_GLSL_FreeSpirvSet(VKSpirvSet_t *set)
{
	for (int i = 0; i < set->count; i++)
		VK_GLSL_FreeSpirvBinding(&set->bindings[i]);
	free(set->bindings);
}

static void VK_GLSL_FreeSpirvSets(VKSpirvSet_t *sets, int count)
{
	for(int i = 0; i < count; i++)
		VK_GLSL_FreeSpirvSet(&sets[i]);
	free(sets);
}

void VK_GLSL_FreeSpirvResource(VKSpirvResource_t *set)
{
	VK_GLSL_FreeSpirvSets(set->sets, set->count);
}

void VK_GLSL_PrintSpirvResource(const VKSpirvResource_t *resource)
{
	for (int i_set = 0; i_set < resource->count; i_set++) {
		const VKSpirvSet_t *set = &resource->sets[i_set];

		printf("Set: %d, binding count=%d\n", set->set, set->count);

		for (int i_binding = 0; i_binding < set->count; i_binding++) {
			const VKSpirvBinding_t *layout_binding = &set->bindings[i_binding];

			if(layout_binding->type == ST_UNIFORM)
			{
				printf("  layout(set=%d,binding=%d) uniform block %s { // size=%d(%d)\n", layout_binding->uniformBlock.set, layout_binding->uniformBlock.binding, layout_binding->uniformBlock.name, layout_binding->uniformBlock.size, layout_binding->uniformBlock.rawSize);

				for (int i_member = 0; i_member < layout_binding->uniformBlock.numMembers; i_member++) {
					const VKSpirvUniformMember_t *member = &layout_binding->uniformBlock.members[i_member];

					printf("  %2d: %s %s; // offset=%d, size=%d(%d)\n", member->index, VKSpirvVarTypeNames[member->type], member->name, member->offset, member->size, member->rawSize);
				}

				printf("  };\n");
			}
			else
			{
				printf("  layout(set=%d,binding=%d) uniform %s %s;\n", layout_binding->sampler.set, layout_binding->sampler.binding, VKSpirvVarTypeNames[layout_binding->sampler.samplerType], layout_binding->sampler.name);
			}
		}
	}
}

#if _SPIRV_PARSER == SPIRV_CROSS
static void VK_GLSL_SortResources(SPIRV_CROSS_NAMESPACE::SmallVector<SPIRV_CROSS_NAMESPACE::Resource> &resources, SPIRV_CROSS_NAMESPACE::Compiler &compiler)
{
	std::sort(resources.begin(), resources.end(),
	          [&compiler](const SPIRV_CROSS_NAMESPACE::Resource& a, const SPIRV_CROSS_NAMESPACE::Resource& b) -> bool
	          {
		          auto set_a = compiler.get_decoration(a.id, SPIRV_CROSS_NAMESPACE::DecorationDescriptorSet);
		          auto set_b = compiler.get_decoration(b.id, SPIRV_CROSS_NAMESPACE::DecorationDescriptorSet);
		          if (set_a == set_b)
		          {
			          auto binding_a = compiler.get_decoration(a.id, SPIRV_CROSS_NAMESPACE::DecorationBinding);
			          auto binding_b = compiler.get_decoration(b.id, SPIRV_CROSS_NAMESPACE::DecorationBinding);
			          return binding_a < binding_b;
		          }
		          else
		          {
			          return set_a < set_b;
		          }
	          });
}

int VK_GLSL_GetSpirvSamplers(const uint32_t *data, int length, char ***ret)
{
	SPIRV_CROSS_NAMESPACE::Compiler compiler(data, length);
	auto resources = compiler.get_shader_resources();
	if(resources.sampled_images.size() == 0)
		return 0;

	if(ret)
	{
		VK_GLSL_SortResources(resources.sampled_images, compiler);

		*ret = (char **)VKMALLOCT(sizeof(char *) * resources.sampled_images.size(), VK_GLSL_GetSpirvSamplers);

		char **ptr = &(*ret)[0];
		for(auto &sampler : resources.sampled_images)
		{
			*ptr++ = VKSTRDUP(sampler.name.c_str());
		}
	}

	return (int)resources.sampled_images.size();
}

void VK_GLSL_GetSpirvResources(const uint32_t *data, int length, VKSpirvResource_t *ret)
{
	SPIRV_CROSS_NAMESPACE::Compiler compiler(data, length);
	auto resources = compiler.get_shader_resources();

	VK_GLSL_SortResources(resources.sampled_images, compiler);
	VK_GLSL_SortResources(resources.uniform_buffers, compiler);

	std::map<uint32_t, std::map<uint32_t, VKSpirvBinding_t>> map;

	for (const auto &sampled_image : resources.sampled_images)
	{
		auto setNum = compiler.get_decoration(sampled_image.id, SPIRV_CROSS_NAMESPACE::DecorationDescriptorSet);

		auto &set = map[setNum];
		auto bindingNum = compiler.get_decoration(sampled_image.id, SPIRV_CROSS_NAMESPACE::DecorationBinding);

		VKSpirvBinding_t binding = {};
		binding.type = ST_SAMPLER;
		binding.sampler.set = (int)setNum;
		binding.sampler.binding = (int)bindingNum;
		strncpy(binding.sampler.name, sampled_image.name.c_str(), sizeof(binding.sampler.name) - 1);
		set[bindingNum] = binding;
	}

	for (const auto &uniform_buffer : resources.uniform_buffers)
	{
		auto setNum = compiler.get_decoration(uniform_buffer.id, SPIRV_CROSS_NAMESPACE::DecorationDescriptorSet);

		auto &set = map[setNum];
		auto bindingNum = compiler.get_decoration(uniform_buffer.id, SPIRV_CROSS_NAMESPACE::DecorationBinding);

		VKSpirvBinding_t binding = {};
		binding.type = ST_UNIFORM;
		binding.uniformBlock.set = (int)setNum;
		binding.uniformBlock.binding = (int)bindingNum;
		binding.uniformBlock.size = 0;
		strncpy(binding.uniformBlock.name, uniform_buffer.name.c_str(), sizeof(binding.uniformBlock.name) - 1);
		set[bindingNum] = binding;

#if 0 // has optmized
		auto &type = compiler.get_type(uniform_buffer.type_id);
		if (!type.member_types.empty())
		{
			binding.uniformBlock.numMembers = (int)type.member_types.size();
			binding.uniformBlock.members = (VKSpirvName_t *)VKMALLOCT(sizeof(*binding.uniformBlock.members) * binding.uniformBlock.numMembers, VK_GLSL_GetSpirvResources);
			for (int i = 0; i < type.member_types.size(); i++)
			{
				auto &name = compiler.get_member_name(uniform_buffer.type_id, i);
				strncpy(binding.uniformBlock.members[i], name.c_str(), sizeof(binding.uniformBlock.members[i]) - 1);
			}
		}
#endif
	}

	VKPTRZERO(ret);
	if (map.empty())
		return;

	ret->count = (int)map.size();
	ret->sets = (VKSpirvSet_t *)VKMALLOCT(sizeof(*ret->sets) * ret->count, VK_GLSL_GetSpirvResources);
	VKPTRNZERO(ret->sets, ret->count);

	int i = 0;
	for (const auto &value : map)
	{
		VKSpirvSet_t *set = &ret->sets[i++];
		set->set = (int)value.first;
		set->count = (int)value.second.size();
		if (set->count > 0)
		{
			set->bindings = (VKSpirvBinding_t *)VKMALLOCT(sizeof(*set->bindings) * set->count, VK_GLSL_GetSpirvResources);
			int m = 0;
			for (const auto &binding : value.second)
			{
				set->bindings[m++] = binding.second;
			}
		}
	}
}

#else

void VK_GLSL_GetSpirvResources(const uint32_t *data, int length, VKSpirvResource_t *ret)
{
	VKPTRZERO(ret);

	SpvReflectShaderModule module = {};

	SpvReflectResult result = spvReflectCreateShaderModule(length * 4, data, &module);
	assert(result == SPV_REFLECT_RESULT_SUCCESS);

	uint32_t count = 0;

	result = spvReflectEnumerateDescriptorSets(&module, &count, NULL);
	assert(result == SPV_REFLECT_RESULT_SUCCESS);
	std::vector<SpvReflectDescriptorSet*> sets(count);
	result = spvReflectEnumerateDescriptorSets(&module, &count, sets.data());
	assert(result == SPV_REFLECT_RESULT_SUCCESS);

	if(sets.empty())
		return;

	ret->count = (int)sets.size();
	ret->sets = (VKSpirvSet_t *)VKMALLOCT(sizeof(*ret->sets) * ret->count, VK_GLSL_GetSpirvResources);
	VKPTRNZERO(ret->sets, ret->count);

	for (size_t i_set = 0; i_set < sets.size(); ++i_set) {
		const SpvReflectDescriptorSet& refl_set = *(sets[i_set]);
		VKSpirvSet_t *set = &ret->sets[i_set];

		set->set = refl_set.set;
		set->count = (int)refl_set.binding_count;
		set->bindings = (VKSpirvBinding_t *)VKMALLOCT(sizeof(*set->bindings) * set->count, VK_GLSL_GetSpirvResources);

		for (uint32_t i_binding = 0; i_binding < refl_set.binding_count; ++i_binding) {
			const SpvReflectDescriptorBinding& refl_binding = *(refl_set.bindings[i_binding]);
			VKSpirvBinding_t *layout_binding = &set->bindings[i_binding];

			VKPTRZERO(layout_binding);

			if(refl_binding.descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER || refl_binding.descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC)
			{
				layout_binding->type = ST_UNIFORM;
				layout_binding->uniformBlock.set = refl_set.set;
				layout_binding->uniformBlock.binding = refl_binding.binding;
				layout_binding->uniformBlock.size = refl_binding.block.padded_size;
				layout_binding->uniformBlock.rawSize = refl_binding.block.size;
				strncpy(layout_binding->uniformBlock.name, refl_binding.name, sizeof(layout_binding->uniformBlock.name) - 1);

				layout_binding->uniformBlock.numMembers = refl_binding.block.member_count;
				if(layout_binding->uniformBlock.numMembers > 0)
				{
					layout_binding->uniformBlock.members = (VKSpirvUniformMember_t *)VKMALLOCT(sizeof(*layout_binding->uniformBlock.members) * layout_binding->uniformBlock.numMembers, VK_GLSL_GetSpirvResources);

					for (uint32_t i_member = 0; i_member < refl_binding.block.member_count; ++i_member) {
						const SpvReflectBlockVariable& refl_member = refl_binding.block.members[i_member];
						VKSpirvUniformMember_t *member = &layout_binding->uniformBlock.members[i_member];

						VKPTRZERO(member);

						member->index = i_member;
						member->offset = refl_member.offset;
						member->size = refl_member.padded_size;
						member->rawSize = refl_member.size;
						if(refl_member.type_description)
						{
							switch(refl_member.type_description->op)
							{
								case SpvOpTypeFloat:
									member->type = SVT_float;
									break;
								case SpvOpTypeInt:
									member->type = SVT_int;
									break;
								case SpvOpTypeBool:
									member->type = SVT_bool;
									break;
								case SpvOpTypeMatrix:
									member->type = SVT_mat4;
									break;
								case SpvOpTypeVector:
									if(refl_member.type_description->traits.numeric.vector.component_count == 4)
										member->type = SVT_vec4;
									else if(refl_member.type_description->traits.numeric.vector.component_count == 2)
										member->type = SVT_vec2;
									break;
								case SpvOpTypeArray:
									if(refl_member.type_description->traits.array.dims_count > 0 && refl_member.type_description->traits.numeric.matrix.column_count == 4 && refl_member.type_description->traits.numeric.matrix.row_count == 4)
									member->type = SVT_mat4_array; // mat4[]
									break;
								default:
									break;
							}
						}
						strncpy(member->name, refl_member.name, sizeof(member->name) - 1);
					}
				}
			}
			else
			{
				layout_binding->type = ST_SAMPLER;
				layout_binding->sampler.set = refl_set.set;
				layout_binding->sampler.binding = refl_binding.binding;
				if(refl_binding.image.dim == SpvDimCube)
					layout_binding->sampler.samplerType = SVT_samplerCube;
				else
				{
					if(refl_binding.image.arrayed)
					{
						if(refl_binding.image.depth)
							layout_binding->sampler.samplerType = SVT_sampler2DArrayShadow;
						else
							layout_binding->sampler.samplerType = SVT_sampler2DArray;
					}
					else
					{
						if(refl_binding.type_description && (refl_binding.type_description->type_flags & SPV_REFLECT_TYPE_FLAG_INT))
							layout_binding->sampler.samplerType = SVT_usampler2D;
						else
							layout_binding->sampler.samplerType = SVT_sampler2D;
					}
				}
				strncpy(layout_binding->sampler.name, refl_binding.name, sizeof(layout_binding->sampler.name) - 1);
			}
		}
	}
}
#endif

static void * VK_GLSL_AllocSource(int size)
{
	return VKMALLOCT( size, VK_GLSL_AllocSource );
}

#ifdef _SPIRV_OPTIMIZER
static void VK_GLSL_OptimizerMessageConsumer(spv_message_level_t level, const char* src, const spv_position_t& pos, const char* msg)
{
	const char *levelStr;
	switch (level)
	{
		case SPV_MSG_FATAL: levelStr = "Fatal"; break;
		case SPV_MSG_INTERNAL_ERROR: levelStr = "Internal error"; break;
		case SPV_MSG_ERROR: levelStr = "Error"; break;
		case SPV_MSG_WARNING: levelStr = "Warning"; break;
		case SPV_MSG_INFO: levelStr = "Info"; break;
		case SPV_MSG_DEBUG: levelStr = "Debug"; break;
		default: levelStr = ""; break;
	}

	printf("[SPIRV optimizer %s]: line %zd, column %zd, index %zd - %s\n", levelStr, pos.line, pos.column, pos.index, msg);
}

static bool VK_GLSL_OptimizeSPIRV(const std::vector<uint32_t>& inSpv, std::vector<uint32_t>& outSpv, spv_target_env env, int optArg)
{
	spvtools::Optimizer opt(env);
	opt.SetMessageConsumer(VK_GLSL_OptimizerMessageConsumer);

	if (optArg & SOL_PERFORMANCE)
		opt.RegisterPerformancePasses(); // -O
	if (optArg & SOL_SIZE)
		opt.RegisterSizePasses(); // -Os

	spvtools::OptimizerOptions opts;
	opts.set_run_validator(true);

	return opt.Run(inSpv.data(), inSpv.size(), &outSpv, opts);
}
#endif

int VK_GLSL_CompileSPIRV( const char* filename, const char* dataGLSL, int stage, int opt, uint32_t** spirvBuffer )
{
	VK_GLSL_InitCompiler();

	EShLanguage shaderType;
	if( stage == SST_VERTEX )
	{
		shaderType = EShLangVertex;
	}
	else if( stage == SST_COMPUTE )
	{
		shaderType = EShLangCompute;
	}
	else
	{
		shaderType = EShLangFragment;
	}

	glslang::TShader shader( shaderType );
	shader.setStrings( &dataGLSL, 1 );

	int clientInputSemanticsVersion = 100; // maps to, say, #define VULKAN 100
	glslang::EShTargetClientVersion vulkanClientVersion = glslang::EShTargetVulkan_1_0;
	glslang::EShTargetLanguageVersion targetVersion = glslang::EShTargetSpv_1_0;

	shader.setEnvInput( glslang::EShSourceGlsl, shaderType, glslang::EShClientVulkan, clientInputSemanticsVersion );
	shader.setEnvClient( glslang::EShClientVulkan, vulkanClientVersion );
	shader.setEnvTarget( glslang::EShTargetSpv, targetVersion );

	// RB: see RBDOOM-3-BFG\neo\extern\glslang\StandAlone\ResourceLimits.cpp
	static TBuiltInResource resources;
	resources.maxLights = 32;
	resources.maxClipPlanes = 6;
	resources.maxTextureUnits = 32;
	resources.maxTextureCoords = 32;
	resources.maxVertexAttribs = 64;
	resources.maxVertexUniformComponents = 4096;
	resources.maxVaryingFloats = 64;
	resources.maxVertexTextureImageUnits = 32;
	resources.maxCombinedTextureImageUnits = 80;
	resources.maxTextureImageUnits = 32;
	resources.maxFragmentUniformComponents = 4096;
	resources.maxDrawBuffers = 32;
	resources.maxVertexUniformVectors = 128;
	resources.maxVaryingVectors = 8;
	resources.maxFragmentUniformVectors = 16;
	resources.maxVertexOutputVectors = 16;
	resources.maxFragmentInputVectors = 15;
	resources.minProgramTexelOffset = -8;
	resources.maxProgramTexelOffset = 7;
	resources.maxClipDistances = 8;
	resources.maxComputeWorkGroupCountX = 65535;
	resources.maxComputeWorkGroupCountY = 65535;
	resources.maxComputeWorkGroupCountZ = 65535;
	resources.maxComputeWorkGroupSizeX = 1024;
	resources.maxComputeWorkGroupSizeY = 1024;
	resources.maxComputeWorkGroupSizeZ = 64;
	resources.maxComputeUniformComponents = 1024;
	resources.maxComputeTextureImageUnits = 16;
	resources.maxComputeImageUniforms = 8;
	resources.maxComputeAtomicCounters = 8;
	resources.maxComputeAtomicCounterBuffers = 1;
	resources.maxVaryingComponents = 60;
	resources.maxVertexOutputComponents = 64;
	resources.maxGeometryInputComponents = 64;
	resources.maxGeometryOutputComponents = 128;
	resources.maxFragmentInputComponents = 128;
	resources.maxImageUnits = 8;
	resources.maxCombinedImageUnitsAndFragmentOutputs = 8;
	resources.maxCombinedShaderOutputResources = 8;
	resources.maxImageSamples = 0;
	resources.maxVertexImageUniforms = 0;
	resources.maxTessControlImageUniforms = 0;
	resources.maxTessEvaluationImageUniforms = 0;
	resources.maxGeometryImageUniforms = 0;
	resources.maxFragmentImageUniforms = 8;
	resources.maxCombinedImageUniforms = 8;
	resources.maxGeometryTextureImageUnits = 16;
	resources.maxGeometryOutputVertices = 256;
	resources.maxGeometryTotalOutputComponents = 1024;
	resources.maxGeometryUniformComponents = 1024;
	resources.maxGeometryVaryingComponents = 64;
	resources.maxTessControlInputComponents = 128;
	resources.maxTessControlOutputComponents = 128;
	resources.maxTessControlTextureImageUnits = 16;
	resources.maxTessControlUniformComponents = 1024;
	resources.maxTessControlTotalOutputComponents = 4096;
	resources.maxTessEvaluationInputComponents = 128;
	resources.maxTessEvaluationOutputComponents = 128;
	resources.maxTessEvaluationTextureImageUnits = 16;
	resources.maxTessEvaluationUniformComponents = 1024;
	resources.maxTessPatchComponents = 120;
	resources.maxPatchVertices = 32;
	resources.maxTessGenLevel = 64;
	resources.maxViewports = 16;
	resources.maxVertexAtomicCounters = 0;
	resources.maxTessControlAtomicCounters = 0;
	resources.maxTessEvaluationAtomicCounters = 0;
	resources.maxGeometryAtomicCounters = 0;
	resources.maxFragmentAtomicCounters = 8;
	resources.maxCombinedAtomicCounters = 8;
	resources.maxAtomicCounterBindings = 1;
	resources.maxVertexAtomicCounterBuffers = 0;
	resources.maxTessControlAtomicCounterBuffers = 0;
	resources.maxTessEvaluationAtomicCounterBuffers = 0;
	resources.maxGeometryAtomicCounterBuffers = 0;
	resources.maxFragmentAtomicCounterBuffers = 1;
	resources.maxCombinedAtomicCounterBuffers = 1;
	resources.maxAtomicCounterBufferSize = 16384;
	resources.maxTransformFeedbackBuffers = 4;
	resources.maxTransformFeedbackInterleavedComponents = 64;
	resources.maxCullDistances = 8;
	resources.maxCombinedClipAndCullDistances = 8;
	resources.maxSamples = 4;
	resources.maxMeshOutputVerticesNV = 256;
	resources.maxMeshOutputPrimitivesNV = 512;
	resources.maxMeshWorkGroupSizeX_NV = 32;
	resources.maxMeshWorkGroupSizeY_NV = 1;
	resources.maxMeshWorkGroupSizeZ_NV = 1;
	resources.maxTaskWorkGroupSizeX_NV = 32;
	resources.maxTaskWorkGroupSizeY_NV = 1;
	resources.maxTaskWorkGroupSizeZ_NV = 1;
	resources.maxMeshViewCountNV = 4;

	resources.limits.nonInductiveForLoops = true;
	resources.limits.whileLoops = true;
	resources.limits.doWhileLoops = true;
	resources.limits.generalUniformIndexing = true;
	resources.limits.generalAttributeMatrixVectorIndexing = true;
	resources.limits.generalVaryingIndexing = true;
	resources.limits.generalSamplerIndexing = true;
	resources.limits.generalVariableIndexing = true;
	resources.limits.generalConstantMatrixVectorIndexing = true;

	EShMessages messages = ( EShMessages )( EShMsgSpvRules | EShMsgVulkanRules );

	const int defaultVersion = 100;

	if( !shader.parse( &resources, defaultVersion, false, messages ) )
	{
		printf( "GLSL parsing failed for: %s\n", filename );
		printf( "%s\n", shader.getInfoLog() );
		printf( "%s\n", shader.getInfoDebugLog() );

		//*spirvBuffer = NULL;
		//return 0;

		return -1;
	}

	glslang::TProgram program;
	program.addShader( &shader );

	if( !program.link( messages ) )
	{
		printf( "GLSL linking failed for: %s\n", filename );
		printf( "%s\n", shader.getInfoLog() );
		printf( "%s\n", shader.getInfoDebugLog() );

		return -1;
	}

	// All that's left to do now is to convert the program's intermediate representation into SpirV:
	std::vector<unsigned int>	spirV;
	spv::SpvBuildLogger			logger;
	glslang::SpvOptions			spvOptions;

	glslang::GlslangToSpv( *program.getIntermediate( shaderType ), spirV, &logger, &spvOptions );

#ifdef _SPIRV_OPTIMIZER
	if (opt)
	{
		std::vector<unsigned int> spirVOpt;
		if (VK_GLSL_OptimizeSPIRV(spirV, spirVOpt, SPV_ENV_VULKAN_1_0, opt))
		{
			printf("Optimize SPIRV: size: %zd -> %zd\n", spirV.size(), spirVOpt.size());
			spirV.swap(spirVOpt);
		}
	}
#endif

	int32_t spirvLen = (int32_t)(spirV.size() * sizeof( unsigned int ));

	void* buffer = VK_GLSL_AllocSource( spirvLen );
	memcpy( buffer, spirV.data(), spirvLen );

	*spirvBuffer = ( uint32_t* ) buffer;
	return spirvLen;
}

void VK_GLSL_FreeSource(void* spirvBuffer)
{
	VKFREE( spirvBuffer );
#ifdef _VULKAN_MEM_H
	//VK_ListMemory(true);
#endif
}

void VK_GLSL_FreeStrings(char **arr, int num)
{
	for(int i = 0; i < num; i++)
	{
		VKFREE( arr[i] );
	}
	VKFREE(arr);
#ifdef _VULKAN_MEM_H
	//VK_ListMemory(true);
#endif
}
