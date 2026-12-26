//karin: Raven newShaderStage
#ifndef RV_NEWSHADERSTAGE_H
#define RV_NEWSHADERSTAGE_H

#define MAX_SHADER_PARMS 16
#define MAX_SHADER_TEXTURES 8

class idMaterial;
class idImage;
class idLexer;

class rvNewShaderStage
{
public:
    rvNewShaderStage();

    // parse
    bool ParseShaderParm(idLexer &src, idMaterial *material);
    bool ParseShaderTexture(idLexer &src, idMaterial *material);
    bool ParseGLSLProgram(idLexer &src, idMaterial *material);
	void ReloadImages(bool force);

    // bind
    bool Bind(const float *regs);
    void Unbind(void);

    // state
    bool IsValid(void) const {
        return SHADER_HANDLE_IS_VALID(shaderProgram);
    }

    template<class T>
    struct rvNewShaderStageParm {
        int index; // order, start with 0
        idStr name; // uniform variant name
        T value; // pointer type data
        int numValue; // data value count; uniform variant maybe not vec4 in GLSL shader
        GLint location; // uniform variant location
        bool isSet;
    };
    shaderHandle_t 				                    shaderProgram;
    rvNewShaderStageParm<int[4]>					shaderParms[MAX_SHADER_PARMS];
    int					                            numShaderParms;
    rvNewShaderStageParm<idImage *> 			    shaderTextures[MAX_SHADER_TEXTURES];
    int					                            numShaderTextures;

private:
    bool LoadSource(const char *name, const char *extension, idStr &ret);
    bool LoadGLSLProgram(const char *name);
    void BindUniform(const shaderProgram_t *shader, const float *regs);
    void UnbindUniform(void);

    template<class T>
    GLint GetLocation(const shaderProgram_t *shader, rvNewShaderStageParm<T> *p) {
        if(p->location >= 0 || p->isSet)
            return p->location;
        
        p->location = qglGetUniformLocation(shader->program, p->name.c_str());
        p->isSet = true;
        return p->location;
    }

#ifdef _VULKAN
    template<class T>
    GLint GetLocation_VK(const shaderProgram_t *shader, rvNewShaderStageParm<T> *p, int type) {
        if(p->location >= 0 || p->isSet)
            return p->location;

        if (type == LS_UNIFORM)
            p->location = R_VK_GetGlobalUBOOffset(p->name.c_str(), -1);
        else if (shader->vk_shader->samplers)
        {
            unsigned int checksum = MD5_BlockChecksum(p->name.c_str(), p->name.Length());
            for (int i = 0; i < shader->vk_shader->samplers->num; i++)
            {
                if (shader->vk_shader->samplers->samplers[i].name == checksum)
                {
                    p->location = i;
                    break;
                }
            }
        }
        //Sys_Printf("GetLocation_VK: name=%s, location=%d, checksum=%u\n", p->name.c_str(), p->location, MD5_BlockChecksum(p->name.c_str(), p->name.Length()));
        p->isSet = true;
        return p->location;
    }
#endif
};

#endif //RV_NEWSHADERSTAGE_H
