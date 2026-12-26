#ifndef _VULKAN_VKGL_H
#define _VULKAN_VKGL_H

#include <Volk/volk.h>

#include "../qgl.h"


#if 1
#define VKGL_FUNC(x) vk##x
#else
#define VKGL_FUNC(x) x
#endif

#define QGLPROC(name, rettype, args) rettype (vk##name) args;
#include "../qgl_proc.h"

void VKGL_FUNC(glPolygonMode)(GLenum face, GLenum mode);

VkFormat R_VK_GLDepthStencilFormat(GLenum glFormat);
VkFormat R_VK_GLColorFormat(GLenum glFormat);
void R_VK_LoadOpenGLCompatFunc();

#endif //_VULKAN_VKGL_H
