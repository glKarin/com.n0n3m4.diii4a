#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"

void idFramebuffer::Bind_VK()
{
}

void idFramebuffer::Unbind_VK()
{
}

void idFramebuffer::BindDirectly_VK()
{
}

void idFramebuffer::UnbindDirectly_VK()
{
}

void idFramebuffer::AddColorBuffer_VK( int format, int index )
{
	bool notCreatedYet = colorBuffers[index] == 0;
	if( notCreatedYet )
	{
		VkFormat vkFormat = R_VK_GLColorFormat(format);
		colorBuffers[index] = VK_AllocImage(&vk_colorBuffers[index]);

		int scaled_width = MakePowerOfTwo(width);
		int scaled_height = MakePowerOfTwo(height);
		VK_CreateImage(vk_colorBuffers[index], scaled_width, scaled_height, vkFormat, false, 1, 1, IU_SAMPLER | IU_ATTACHMENT, 0, false);
		vk_colorBuffers[index]->sampler = R_VK_AllocSampler(true, true, false, true, true, true, false, 0);
	}

	vk_framebuffer.colorImage = vk_colorBuffers[index];
}

void idFramebuffer::AddDepthStencilBuffer_VK( int format )
{
	bool notCreatedYet = depthBuffer == 0;
	if( notCreatedYet )
	{
		VkFormat vkFormat = R_VK_GLDepthStencilFormat(format);
		depthBuffer = VK_AllocImage(&vk_depthBuffer);

		int scaled_width = MakePowerOfTwo(width);
		int scaled_height = MakePowerOfTwo(height);
		VK_CreateImage(vk_depthBuffer, scaled_width, scaled_height, vkFormat, false, 1, 1, IU_SAMPLER | IU_ATTACHMENT, 0, false);
		vk_depthBuffer->sampler = R_VK_AllocSampler(true, true, false, true, true, true, false, 0);
	}

	vk_framebuffer.depthStencilImage = vk_depthBuffer;
	vk_framebuffer.layer = 0;
}

void idFramebuffer::AttachImage2D_VK( int target, const idImage* image, int index )
{
}

void idFramebuffer::AttachImageDepth_VK( const idImage* image )
{
}

void idFramebuffer::AttachImageDepthStencil_VK( const idImage* image )
{
	vk_framebuffer.depthStencilImage = image->vk_image;
	vk_framebuffer.layer = 0;
}

void idFramebuffer::AttachImageDepthLayer_VK( const idImage* image, int layer )
{
	vk_framebuffer.depthStencilImage = image->vk_image;
	vk_framebuffer.layer = layer;
}

void idFramebuffer::AttachImage2DLayer_VK( const idImage* image, int layer )
{
}

void idFramebuffer::AttachImage2D_VK( const idImage* image )
{
}

void idFramebuffer::AttachImageDepthSide_VK( const idImage* image, int side )
{
}

void idFramebuffer::AttachImage2DSide_VK( const idImage* image, int side )
{
}

void idFramebuffer::Reset_VK( void )
{
	VKZERO(vk_framebuffer);
    vk_framebuffer.layer = -1;
}

void idFramebuffer::SetClear_VK(bool on)
{
    vk_framebuffer.clear = on;
}

void idFramebuffer::BeginRenderPass_VK()
{
    if (vk_framebuffer.layer < 0)
        return;

	vk_framebuffer.stage = vk_framebuffer.clear ? RSS_CLEAR_OR_DONT_CARE : RSS_LOAD;

    CreateFramebuffer_VK();

    if (vk_context.inCommandRecording)
    {
        if (!vk_framebuffer.renderPassBegin)
        {
            VKRenderFramebufferStage_t *stage = &vk_framebuffer.framebuffers[vk_framebuffer.stage];

			if(VKDYNAMIC_RENDERING_ENABLED)
			{
				VkRenderingInfo renderingInfo;
				VKZERO(renderingInfo);
				renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
				renderingInfo.renderArea.offset.x = 0;
				renderingInfo.renderArea.offset.y = 0;
				renderingInfo.renderArea.extent.width = width;
				renderingInfo.renderArea.extent.height = height;
				renderingInfo.layerCount = 1;
				renderingInfo.viewMask = 0;

				VkRenderingAttachmentInfo colorAttachmentInfo;
				if (vk_framebuffer.colorImage)
				{
					VKZERO(colorAttachmentInfo);
					colorAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
				}

				VkRenderingAttachmentInfo depthStencilAttachmentInfo;
				if (vk_framebuffer.depthStencilImage)
				{
					VKZERO(depthStencilAttachmentInfo);
					depthStencilAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
				}

				if(vk_framebuffer.stage == RSS_CLEAR_OR_DONT_CARE)
				{
					if (vk_framebuffer.colorImage)
					{
						colorAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
						colorAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
						colorAttachmentInfo.clearValue.color.float32[0] = 1.0f;
						colorAttachmentInfo.clearValue.color.float32[1] = 1.0f;
						colorAttachmentInfo.clearValue.color.float32[2] = 1.0f;
						colorAttachmentInfo.clearValue.color.float32[3] = 1.0f;
					}

					if (vk_framebuffer.depthStencilImage)
					{
						depthStencilAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
						depthStencilAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
						depthStencilAttachmentInfo.clearValue.depthStencil.depth = 1.0f;
						depthStencilAttachmentInfo.clearValue.depthStencil.stencil = 128;
					}
				}
				else // otherelse using load on beginning
				{
					if (vk_framebuffer.colorImage)
					{
						colorAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
						colorAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
					}

					if (vk_framebuffer.depthStencilImage)
					{
						depthStencilAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
						depthStencilAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
					}
				}

				if (vk_framebuffer.colorImage)
				{
					colorAttachmentInfo.imageView = vk_framebuffer.colorImage->imageView;
					colorAttachmentInfo.imageLayout = vk_framebuffer.colorImage->layout;
					colorAttachmentInfo.resolveMode = VK_RESOLVE_MODE_NONE;
					colorAttachmentInfo.resolveImageView = VK_NULL_HANDLE;
					colorAttachmentInfo.resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;

					renderingInfo.colorAttachmentCount = 1;
					renderingInfo.pColorAttachments = &colorAttachmentInfo;
				}

				if (vk_framebuffer.depthStencilImage)
				{
					depthStencilAttachmentInfo.imageView = vk_framebuffer.depthStencilImage->layerImageViews[vk_framebuffer.layer];
					depthStencilAttachmentInfo.imageLayout = vk_framebuffer.depthStencilImage->layout;
					depthStencilAttachmentInfo.resolveMode = VK_RESOLVE_MODE_NONE;
					depthStencilAttachmentInfo.resolveImageView = VK_NULL_HANDLE;
					depthStencilAttachmentInfo.resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;

					renderingInfo.pDepthAttachment = &depthStencilAttachmentInfo;
					if(vk_framebuffer.depthStencilImage->type & IA_STENCIL)
						renderingInfo.pStencilAttachment = &depthStencilAttachmentInfo;
				}

				vkCmdBeginRendering(vk_context.currentFrameCommandBuffer, &renderingInfo);
			}
			else
			{
				VkClearValue clearValues[2];
				VKARRZERO(clearValues);
				int numClearValues = 0;

				if (vk_framebuffer.colorImage)
				{
					clearValues[numClearValues].color.float32[0] = 1.0f;
					clearValues[numClearValues].color.float32[1] = 1.0f;
					clearValues[numClearValues].color.float32[2] = 1.0f;
					clearValues[numClearValues].color.float32[3] = 1.0f;
					numClearValues++;
				}
				if (vk_framebuffer.depthStencilImage)
				{
					clearValues[numClearValues].depthStencil.depth = 1.0f;
					clearValues[numClearValues].depthStencil.stencil = 128;
					numClearValues++;
				}

				VkRenderPassBeginInfo renderPassBeginInfo;
				VKZERO(renderPassBeginInfo);
				renderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;

				renderPassBeginInfo.renderPass = stage->renderPass->renderPass;
				renderPassBeginInfo.framebuffer = stage->framebuffer[vk_framebuffer.layer]->framebuffer;

				renderPassBeginInfo.clearValueCount = numClearValues;
				renderPassBeginInfo.pClearValues = clearValues;
				renderPassBeginInfo.renderArea.offset.x = 0;
				renderPassBeginInfo.renderArea.offset.y = 0;
				renderPassBeginInfo.renderArea.extent.width = width;
				renderPassBeginInfo.renderArea.extent.height = height;

				vkCmdBeginRenderPass(vk_context.currentFrameCommandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
			}

			stage->renderPass->start = true;

			R_VK_SetRenderPass(stage->renderPass, width, height);
            vk_framebuffer.renderPassBegin = true;
        }
    }
}

void idFramebuffer::EndRenderPass_VK()
{
    if (vk_framebuffer.layer < 0 || !vk_framebuffer.framebuffers[vk_framebuffer.stage].framebuffer[vk_framebuffer.layer])
        return;

    if (vk_context.inCommandRecording)
    {
        if (vk_framebuffer.renderPassBegin)
        {
        	if (VKDYNAMIC_RENDERING_ENABLED)
				vkCmdEndRendering(vk_context.currentFrameCommandBuffer);
        	else
				vkCmdEndRenderPass(vk_context.currentFrameCommandBuffer);
			R_VK_SetRenderPass(NULL, 0, 0);
			VKRenderFramebufferStage_t *stage = &vk_framebuffer.framebuffers[vk_framebuffer.stage];
			stage->renderPass->start = false;
            vk_framebuffer.renderPassBegin = false;
        }
    }
}

void idFramebuffer::CreateFramebuffer_VK( void )
{
    VkResult result;

    VKASSERT(vk_framebuffer.layer >= 0 && vk_framebuffer.layer < 6);

    VKRenderFramebufferStage_t *stage = &vk_framebuffer.framebuffers[vk_framebuffer.stage];

    if (!stage->framebuffer[vk_framebuffer.layer])
	{
		VK_AllocFramebuffer(&stage->framebuffer[vk_framebuffer.layer]);

		if (!stage->renderPass)
		{
			if (vk_framebuffer.colorImage)
				stage->renderPass = R_VK_GetRenderPass(vk_framebuffer.clear ? RST_MAIN_CLEAR : RST_MAIN_LOAD);
			else
				stage->renderPass = R_VK_GetRenderPass(vk_framebuffer.clear ? RST_SHADOW_MAPPING_CLEAR : RST_SHADOW_MAPPING_LOAD);
		}

		VkImageView attachments[2];
		int numAttachments = 0;

		if (vk_framebuffer.colorImage)
			attachments[numAttachments++] = vk_framebuffer.colorImage->imageView;
		if (vk_framebuffer.depthStencilImage)
			attachments[numAttachments++] = vk_framebuffer.depthStencilImage->layerImageViews[vk_framebuffer.layer];

		VkFramebufferCreateInfo createInfo;
		VKZERO(createInfo);
		createInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		createInfo.renderPass = stage->renderPass->renderPass; // 渲染通道
		createInfo.attachmentCount = numAttachments; // 帧缓冲区附件数量
		createInfo.pAttachments = attachments; // 帧缓冲区附件
		createInfo.width = width; // 宽度
		createInfo.height = height; // 高度
		createInfo.layers = 1;

		result = vkCreateFramebuffer(vk_context.device, &createInfo, VK_GetAllocator(), &stage->framebuffer[vk_framebuffer.layer]->framebuffer);
		HANDLE_VK_ERROR_EXIT(result, "vkCreateFramebuffer");
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_FRAMEBUFFER, (uint64_t)stage->framebuffer[vk_framebuffer.layer]->framebuffer, "framebuffer_%s_%s::framebuffer_%d", fboName.c_str(), vk_framebuffer.clear ? "clear" : "load", vk_framebuffer.layer);
	}

	if (vk_framebuffer.depthStencilImage)
	{
		stage->framebuffer[vk_framebuffer.layer]->depthStencilImage = *vk_framebuffer.depthStencilImage;
	}
	if (vk_framebuffer.colorImage)
	{
		stage->framebuffer[vk_framebuffer.layer]->image = *vk_framebuffer.colorImage;
	}
}

void idFramebuffer::BeginRendering_VK()
{
	//if (vk_context.inRenderFrame && vk_context.inCommandRecording)
    {
    	R_VK_EndMainRenderPass();

    	if(vk_framebuffer.colorImage)
    	{
    		VKASSERT(vk_framebuffer.colorImage->layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_framebuffer.colorImage->layout == vk_framebuffer.colorImage->samplerLayout || vk_framebuffer.colorImage->layout == vk_framebuffer.colorImage->attachmentLayout);
    		VK_ChangeImageLayout(vk_framebuffer.colorImage, vk_framebuffer.colorImage->layout, vk_framebuffer.colorImage->attachmentLayout, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);
    	}

    	if(vk_framebuffer.depthStencilImage)
    	{
    		VKASSERT(vk_framebuffer.depthStencilImage->layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_framebuffer.depthStencilImage->layout == vk_framebuffer.depthStencilImage->samplerLayout || vk_framebuffer.depthStencilImage->layout == vk_framebuffer.depthStencilImage->attachmentLayout);
    		VK_ChangeImageLayout(vk_framebuffer.depthStencilImage, vk_framebuffer.depthStencilImage->layout, vk_framebuffer.depthStencilImage->attachmentLayout, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);
    	}
    }
}

void idFramebuffer::EndRendering_VK()
{
	//if (vk_context.inRenderFrame && vk_context.inCommandRecording)
	{
		vk_framebuffer.layer = -1;

		if(vk_framebuffer.colorImage)
		{
			VKASSERT(vk_framebuffer.colorImage->layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_framebuffer.colorImage->layout == vk_framebuffer.colorImage->attachmentLayout || vk_framebuffer.colorImage->layout == vk_framebuffer.colorImage->samplerLayout);
			VK_ChangeImageLayout(vk_framebuffer.colorImage, vk_framebuffer.colorImage->layout, vk_framebuffer.colorImage->samplerLayout, 0, IFC_SRC_AT_TOP, vk_context.currentFrameCommandBuffer);
		}
		if(vk_framebuffer.depthStencilImage)
		{
			VKASSERT(vk_framebuffer.depthStencilImage->layout == VK_IMAGE_LAYOUT_UNDEFINED || vk_framebuffer.depthStencilImage->layout == vk_framebuffer.depthStencilImage->attachmentLayout || vk_framebuffer.depthStencilImage->layout == vk_framebuffer.depthStencilImage->samplerLayout);
			VK_ChangeImageLayout(vk_framebuffer.depthStencilImage, vk_framebuffer.depthStencilImage->layout, vk_framebuffer.depthStencilImage->samplerLayout, 0, IFC_SRC_AT_TOP | IFC_SRC_DEPTHSTENCIL_WRITE_ONLY, vk_context.currentFrameCommandBuffer);
		}
		R_VK_BeginMainRenderPass();
	}
}
