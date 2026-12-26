#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"

#include "vk_gl.h"

extern int GL_GetDrawMode(GLenum mode);

void VKGL_FUNC(glVertexAttribPointer) (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *pointer)
{
	VKUNUSED(size);
	VKUNUSED(type);
	VKUNUSED(normalized);
	VKUNUSED(stride);

	if (index == PC_ATTRIB_INDEX_VERTEX) // only binding if vertex position(xyz is starting in idDrawVert)
	{
		//printf("xxx %p %p\n", pointer,vertexCache.BufferBinding_VK());
		R_VK_CmdBindVertexBuffer(vertexCache.BufferBinding_VK(), (uintptr_t)pointer);
		//printf("yyy %p %p\n", pointer,vertexCache.BufferBinding_VK());
	}
}

void VKGL_FUNC(glDrawElements) (GLenum mode, GLsizei count, GLenum type, const void *indices)
{
	const int size = type == GL_UNSIGNED_SHORT ? sizeof(unsigned short) : sizeof(unsigned int);
	const bool indexCacheBinding = VK_NULL_HANDLE != vertexCache.IndexBufferBinding_VK(); // indices are in GPU memory

	if (indexCacheBinding)
		R_VK_CmdBindIndexBuffer(vertexCache.IndexBufferBinding_VK(), (uintptr_t)indices);
	else // indices are in CPU memory, transfer to GPU temp memory
	{
		vertCache_t *indexCache = vertexCache.AllocFrameTempInRendering_VK((void *)indices, count * size, true);
		void *mustFirstCallThisAndCannotInline = vertexCache.Position(indexCache);
		//printf("qqq %p %p\n", indices,vertexCache.IndexBufferBinding_VK());
		R_VK_CmdBindIndexBuffer(vertexCache.IndexBufferBinding_VK(), (uintptr_t)mustFirstCallThisAndCannotInline);
		//printf("www %p %p\n", indices,vertexCache.IndexBufferBinding_VK());
	}

	globalState_t lastSt1 = vk_backend.state.st1;
	R_VK_Begin(GL_GetDrawMode(mode));
    R_VK_CmdDrawIndexed(count, 0/*offset / size*/, 0);
	vk_backend.state.st1 = lastSt1;

	if (!indexCacheBinding) // reset if indices are in CPU memory
		vertexCache.UnbindIndex();
}

void VKGL_FUNC(glBindBuffer) (GLenum target, GLuint buffer)
{
	VKBuffer_t *buf = vk_context.buffers.list[buffer];
	if(target == GL_ELEMENT_ARRAY_BUFFER)
		vertexCache.BindIndexBuffer_VK(buffer && buf ? buf->buffer : NULL);
	else
		vertexCache.BindBuffer_VK(buffer && buf ? buf->buffer : NULL);
}

static int GL_GetTextureType(GLenum target)
{
	switch(target)
	{
		case GL_TEXTURE_2D:
			return TUT_2D;
		case GL_TEXTURE_CUBE_MAP:
			return TUT_CUBEMAP;
		case GL_TEXTURE_2D_ARRAY:
			return TUT_2D_ARRAY;
		default:
			return -1;
	}
}

static VKImage_t * R_VK_GetBindTexture(GLenum target)
{
	int tut = GL_GetTextureType(target);
	if (tut == -1)
		return NULL;

	return vk_backend.tmu[tut][vk_backend.currenttmu];
}

void VKGL_FUNC(glBindTexture)( GLenum target, GLuint texture )
{
	int tut = GL_GetTextureType(target);
	if (tut == -1)
		return;

	if (*((int *)&texture) != VKHANDLE_INVALID)
		R_VK_BindType(tut, vk_context.images.list[texture]);
	else
		R_VK_BindType(tut, NULL);
}

void R_VK_BindTexture( GLenum target, VKImage_t *image )
{
	int tut = GL_GetTextureType(target);
	if (tut == -1)
		return;

	R_VK_BindType(tut, image);
}

// pointer must in CPU
void * R_VK_VertexAttribPointer (GLint size, const void *pointer)
{
	vertCache_t *vertCache = vertexCache.AllocFrameTempInRendering_VK((void *)pointer, size, false);
	return (idDrawVert *)vertexCache.Position_VK(vertCache);
}

//bool fff;
//idStr nnn;
void VKGL_FUNC(glReadPixels) (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels)
{
	VKUNUSED(format);
	VKUNUSED(type);

	int size = width * height * 4;
	VKBufferMap_t map;
	VKZERO(map);

	//VK_WaitDeviceIdle();
	R_VK_BeginStagingReadBuffer();

	R_VK_AllocStagingReadBuffer(size, &map);

	VK_CopyColorAttachmentImageToBuffer(map.buffer, NULL, x, vk_backend.dynamicState.renderHeight - y - height, width, height, map.offset, width, height, vk_buffer.stagingReadBuffer.currentStagingCommandBuffer);

	R_VK_EndStagingReadBuffer(true);

	//VK_WaitDeviceIdle();

	//VK_ReadBuffer(map.buffer, pixels, map.offset, map.size, map.ptr);
	memcpy(pixels, map.ptr, size);

#if 0
	static int iii;
	R_WritePNG(va("pp/ccc_%d_%s_%d_%s_%d_%d_%d_%d.png",iii++, fff?"FFF":"___", vk_backend.frameCount, nnn.c_str(), x,y,width,height), (const byte *)pixels, width, height, 4, false);
#endif
}

void VKGL_FUNC(glPixelStorei) (GLenum pname, GLint param)
{
	VKUNUSED(pname);
	VKUNUSED(param);
}

GLsizei vkgl_getTexImageSize = 0;

void VKGL_FUNC(glGetTexImage) (GLenum target, GLint level, GLenum format, GLenum type, GLvoid *pixels)
{
	VKUNUSED(format);
	VKUNUSED(type);

	VKImage_t *image = R_VK_GetBindTexture(target);
	if (!image)
		return;

	VKBufferMap_t map;
	VKZERO(map);

	R_VK_BeginStagingReadBuffer();

	R_VK_AllocStagingReadBuffer(vkgl_getTexImageSize, &map);

	VK_CopyImageToBuffer(map.buffer, image, level, image->width, image->height, map.offset, vk_buffer.stagingReadBuffer.currentStagingCommandBuffer);

	R_VK_EndStagingReadBuffer(true);

	memcpy(pixels, map.ptr, vkgl_getTexImageSize);
}

void VKGL_FUNC(glGetCompressedTexImage) (GLenum target, GLint lod, GLvoid *img)
{
	vkglGetTexImage(target, lod, 0, GL_UNSIGNED_BYTE, img);
}

/**
1    0    0    0
0   -1    0    0
0    0  0.5  0.5
0    0    0    1
 */
void R_VK_ClipSpaceZAndFlipY( float dst[ 16 ], const float src[ 16 ] )
{
	if ( dst != src )
	{
		memcpy( dst, src, 16 * sizeof( float ) );
	}
	for ( int col = 0; col < 4; col++ )
	{
		// Clip Z: [-1,1] -> [0,1]
		dst[ col * 4 + 2 ] = 0.5f * ( src[ col * 4 + 2 ] + src[ col * 4 + 3 ] );
		// Flip Y: NDC Y = -Y
		dst[ col * 4 + 1 ] = -src[ col * 4 + 1 ];
	}
}

/**
1    0    0    0
0   -1    0    0
0    0  0.5  0.5
0    0    0    1
 */
void R_VK_ClipSpaceZAndFlipY_RowMajor( float dst[ 16 ], const float src[ 16 ] )
{
	if (dst != src) memcpy(dst, src, 16 * sizeof(float));

	// Row-major: m[row*4+col]
	for (int col = 0; col < 4; col++)
	{
		// Clip Z: [-1,1] -> [0,1]
		dst[2 * 4 + col] = 0.5f * (src[2 * 4 + col] + src[3 * 4 + col]);
		// Flip Y: NDC Y = -Y
		dst[1 * 4 + col] = -src[1 * 4 + col];
	}
}

void R_VK_ClipSpaceZ( float dst[ 16 ], const float src[ 16 ] )
{
	if ( dst != src )
	{
		memcpy( dst, src, 16 * sizeof( float ) );
	}
	for ( int col = 0; col < 4; col++ )
	{
		// Clip Z: [-1,1] -> [0,1]
		dst[ col * 4 + 2 ] = 0.5f * ( src[ col * 4 + 2 ] + src[ col * 4 + 3 ] );
	}
}

void R_VK_FlipY( float dst[ 16 ], const float src[ 16 ] )
{
	if ( dst != src )
	{
		memcpy( dst, src, 16 * sizeof( float ) );
	}
	for ( int col = 0; col < 4; col++ )
	{
		// Flip Y: NDC Y = -Y
		dst[ col * 4 + 1 ] = -src[ col * 4 + 1 ];
	}
}

void RB_RenderDepthToColor_VK(bool notPack)
{
	VKStateAttrib_t attrib;
    R_VK_DumpState(&attrib, SAT_STATIC);
    qglDisable(GL_STENCIL_TEST);
    qglDisable(GL_DEPTH_TEST);
    qglDepthMask(GL_FALSE);
    qglDisable(GL_BLEND);

    GL_UseProgram(&depthToColorShader);

	depthStencilRenderer.Blit(GL_DEPTH_BUFFER_BIT);

    GL_SelectTextureNoClient(0);
	depthStencilRenderer.BindDepth();

    float tcw, tch;
    if(depthStencilRenderer.Width() == depthStencilRenderer.UploadWidth())
        tcw = 1.0f;
    else
        tcw = (float)depthStencilRenderer.Width() / (float)depthStencilRenderer.UploadWidth();
    if(depthStencilRenderer.Height() == depthStencilRenderer.UploadHeight())
        tch = 1.0f;
    else
        tch = (float)depthStencilRenderer.Height() / (float)depthStencilRenderer.UploadHeight();

	idDrawVert vs[4];
	vs[0].xyz[0] = 0.0f; vs[0].xyz[1] = 0.0f; vs[0].xyz[2] = 0.0f;
	vs[1].xyz[0] = 0.0f; vs[1].xyz[1] = 1.0f; vs[1].xyz[2] = 0.0f;
	vs[2].xyz[0] = 1.0f; vs[2].xyz[1] = 0.0f; vs[2].xyz[2] = 0.0f;
	vs[3].xyz[0] = 1.0f; vs[3].xyz[1] = 1.0f; vs[3].xyz[2] = 0.0f;

	vs[0].st[0] = 0.0f; vs[0].st[1] = tch;
	vs[1].st[0] = 0.0f; vs[1].st[1] = 0.0f;
	vs[2].st[0] = tcw; vs[2].st[1] = tch;
	vs[3].st[0] = tcw; vs[3].st[1] = 0.0f;

	vertexCache.BindBuffer_VK(NULL);
    GL_EnableVertexAttribArray(offsetof(shaderProgram_t, attr_Vertex));
    GL_EnableVertexAttribArray(offsetof(shaderProgram_t, attr_TexCoord));

	idDrawVert *ptr = (idDrawVert *)R_VK_VertexAttribPointer(sizeof(vs), vs);

	GL_VertexAttribPointer(offsetof(shaderProgram_t, attr_Vertex), 2, GL_FLOAT, false, sizeof(idDrawVert), &ptr->xyz);
	GL_VertexAttribPointer(offsetof(shaderProgram_t, attr_TexCoord), 2, GL_FLOAT, false, sizeof(idDrawVert), &ptr->st);

    GLfloat	mvp[16];
    esMatrixLoadIdentity((ESMatrix *)mvp);
	esOrtho((ESMatrix *)mvp, 0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 1.0f);
	float vk_mvpMatrix[16];
	R_VK_ClipSpaceZAndFlipY(vk_mvpMatrix, mvp);
    GL_UniformMatrix4fv(SHADER_PARM_ADDR(modelViewProjectionMatrix), vk_mvpMatrix);

    GL_Uniform1i(SHADER_PARMS_ADDR(u_uniformParm, 0), int(notPack));

    qglDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    GL_DisableVertexAttribArray(offsetof(shaderProgram_t, attr_Vertex));
    GL_DisableVertexAttribArray(offsetof(shaderProgram_t, attr_TexCoord));

    GL_UseProgram(NULL);

	R_VK_RestoreState(&attrib, SAT_NONE);
}

void RB_RenderStencilToColor_VK(int comp)
{
	VKStateAttrib_t attrib;
    R_VK_DumpState(&attrib, SAT_STATIC);
    qglDisable(GL_STENCIL_TEST);
    qglDisable(GL_DEPTH_TEST);
    qglDepthMask(GL_FALSE);
    qglDisable(GL_BLEND);

    GL_UseProgram(&stencilToColorShader);

	depthStencilRenderer.Blit(GL_STENCIL_BUFFER_BIT);

    GL_SelectTextureNoClient(0);
	depthStencilRenderer.BindStencil();

    float tcw, tch;
    if(depthStencilRenderer.Width() == depthStencilRenderer.UploadWidth())
        tcw = 1.0f;
    else
        tcw = (float)depthStencilRenderer.Width() / (float)depthStencilRenderer.UploadWidth();
    if(depthStencilRenderer.Height() == depthStencilRenderer.UploadHeight())
        tch = 1.0f;
    else
        tch = (float)depthStencilRenderer.Height() / (float)depthStencilRenderer.UploadHeight();

	idDrawVert vs[4];
	vs[0].xyz[0] = 0.0f; vs[0].xyz[1] = 0.0f; vs[0].xyz[2] = 0.0f;
	vs[1].xyz[0] = 0.0f; vs[1].xyz[1] = 1.0f; vs[1].xyz[2] = 0.0f;
	vs[2].xyz[0] = 1.0f; vs[2].xyz[1] = 0.0f; vs[2].xyz[2] = 0.0f;
	vs[3].xyz[0] = 1.0f; vs[3].xyz[1] = 1.0f; vs[3].xyz[2] = 0.0f;

	vs[0].st[0] = 0.0f; vs[0].st[1] = tch;
	vs[1].st[0] = 0.0f; vs[1].st[1] = 0.0f;
	vs[2].st[0] = tcw; vs[2].st[1] = tch;
	vs[3].st[0] = tcw; vs[3].st[1] = 0.0f;

	vertexCache.BindBuffer_VK(NULL);
    GL_EnableVertexAttribArray(offsetof(shaderProgram_t, attr_Vertex));
    GL_EnableVertexAttribArray(offsetof(shaderProgram_t, attr_TexCoord));

	idDrawVert *ptr = (idDrawVert *)R_VK_VertexAttribPointer(sizeof(vs), vs);

	GL_VertexAttribPointer(offsetof(shaderProgram_t, attr_Vertex), 2, GL_FLOAT, false, sizeof(idDrawVert), &ptr->xyz);
	GL_VertexAttribPointer(offsetof(shaderProgram_t, attr_TexCoord), 2, GL_FLOAT, false, sizeof(idDrawVert), &ptr->st);

    GLfloat	mvp[16];
    esMatrixLoadIdentity((ESMatrix *)mvp);
	esOrtho((ESMatrix *)mvp, 0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 1.0f);
	float vk_mvpMatrix[16];
	R_VK_ClipSpaceZAndFlipY(vk_mvpMatrix, mvp);
    GL_UniformMatrix4fv(SHADER_PARM_ADDR(modelViewProjectionMatrix), vk_mvpMatrix);

    GL_Uniform1i(SHADER_PARMS_ADDR(u_uniformParm, 0), comp);

    qglDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    GL_DisableVertexAttribArray(offsetof(shaderProgram_t, attr_Vertex));
    GL_DisableVertexAttribArray(offsetof(shaderProgram_t, attr_TexCoord));

    GL_UseProgram(NULL);

	R_VK_RestoreState(&attrib, SAT_NONE);
}
