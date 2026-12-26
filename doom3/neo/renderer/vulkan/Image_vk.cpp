#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"
#include "../image/Image_load_compression.h"

typedef struct VKImageFilter_s
{
	bool minLinear;
	bool magLinear;
	bool mipmapLinear;
	bool usingMipmap;
} VKImageFilter_t;

typedef struct VKImageRepeat_s
{
	int repeatS;
	int repeatT;
	int repeatU;
} VKImageRepeat_t;

typedef struct VKActuallyLoadImage_s
{
	idImage *image;
	bool checkForPrecompressed;
	void *cinData;
	int cols;
	int rows;

	VKActuallyLoadImage_s( idImage *image, bool checkForPrecompressed )
			: image( image ),
			  checkForPrecompressed( checkForPrecompressed ),
			  cinData(NULL),
			  cols(-1),
			  rows(-1)
	{}

	VKActuallyLoadImage_s( idImage *image, byte *data, int cols, int rows )
			: image( image ),
			  checkForPrecompressed( false ),
			  cinData(data),
			  cols(cols),
			  rows(rows)
	{}

	VKActuallyLoadImage_s( idImage *image, idCinematic *cinematic, int time )
			: image( image ),
			  checkForPrecompressed( false ),
			  cinData(cinematic),
			  cols(-1),
			  rows(time)
	{}

	VKActuallyLoadImage_s()
			: image( NULL ),
			  checkForPrecompressed( false ),
			  cinData(NULL),
			  cols(NULL),
			  rows(NULL)
	{}

} VKActuallyLoadImage_t;

static idList<VKActuallyLoadImage_t> loadImages[NUM_INFLIGHT_FRAME];
static bool imageHandled[NUM_INFLIGHT_FRAME];

void R_VK_AddLoadImageList( idImage *image, bool checkForPrecompressed )
{
	//printf("aaa %d %d %d %p %s\n", loadImages[vk_context.frameIndex].Num(), vk_backend.frameCount, vk_context.frameIndex, image, image->imgName.c_str());
    loadImages[vk_context.frameIndex].Append( VKActuallyLoadImage_t( image, checkForPrecompressed ) );
}

void R_VK_AddUploadScratchImageList( idImage * image, byte *data, int cols, int rows )
{
	//printf("uuu %d %d %d %p\n", loadImages[vk_context.frameIndex].Num(), vk_backend.frameCount, vk_context.frameIndex, image);
    loadImages[vk_context.frameIndex].Append( VKActuallyLoadImage_t( image, data, cols, rows ) );
}

void R_VK_AddUpdateCinematicImageList( idImage * image, idCinematic *cinematic, int time )
{
	//printf("uuu %d %d %d %p %s\n", loadImages[vk_context.frameIndex].Num(), vk_backend.frameCount, vk_context.frameIndex, image, image->imgName.c_str());
    loadImages[vk_context.frameIndex].Append( VKActuallyLoadImage_t( image, cinematic, time ) );
}

void R_VK_RemoveUploadImageList( idImage * image )
{
	//printf("rrr %d %d %d %p %s\n", loadImages[vk_context.frameIndex].Num(), vk_backend.frameCount, vk_context.frameIndex, image, image->imgName.c_str());
	int i = 0;
	while(i < loadImages[vk_context.frameIndex].Num())
	{
		if(loadImages[vk_context.frameIndex][i].image == image)
		{
			loadImages[vk_context.frameIndex].RemoveIndex(i);
		}
		else
			i++;
	}
}

void R_VK_HandleLoadImageList( void )
{
	if (loadImages[vk_context.frameIndex].Num() > 0)
	{
		imageHandled[vk_context.frameIndex] = true;
		VKActuallyLoadImage_t *loadImg = loadImages[vk_context.frameIndex].Ptr();
		for(int i = 0; i < loadImages[vk_context.frameIndex].Num(); i++, loadImg++)
		{
			//if(!loadImg->image)
				//continue;
			if(loadImg->cinData)
			{
				if(loadImg->cols == -1)
				{
					idCinematic *cinematic = (idCinematic *)loadImg->cinData;
					cinData_t cin = cinematic->ImageForTime( loadImg->rows );
					//printf("ttt %d %d %d %p %s\n", i, vk_backend.frameCount, vk_context.frameIndex, loadImg->image, loadImg->image->imgName.c_str());
					if(cin.image)
						loadImg->image->UploadScratch_VK(cin.image, cin.imageWidth, cin.imageHeight);
				}
				else
					loadImg->image->UploadScratch_VK((byte *)loadImg->cinData, loadImg->cols, loadImg->rows);
				//R_WritePNG(va("list/%s_%d.png", loadImg->image->imgName.c_str(), vk_backend.frameCount), loadImg->cinData, loadImg->cols, loadImg->rows, 4);
			}
			else
			{
#ifdef _MULTITHREAD
				loadImg->image->ActuallyLoadImage(loadImg->checkForPrecompressed, false, false);
#else
				loadImg->image->ActuallyLoadImage(loadImg->checkForPrecompressed, false);
#endif
			}
		}
		loadImages[vk_context.frameIndex].SetNum(0);
		imageHandled[vk_context.frameIndex] = false;
	}
}

bool R_VK_DisableUploadImage(void)
{
	return vk_context.inRenderPass && !imageHandled[vk_context.frameIndex];
}

extern byte	mipBlendColors[16][4];

#if 0
static int Image_CalcMipmapLevels(int scaled_width, int scaled_height, int *sizes)
{
	int miplevel = 1;
	if(sizes)
	{
		sizes[0] = scaled_width;
		sizes[1] = scaled_height;
	}

	while (scaled_width > 1 || scaled_height > 1) {
		scaled_width >>= 1;
		scaled_height >>= 1;

		if (scaled_width < 1) {
			scaled_width = 1;
		}

		if (scaled_height < 1) {
			scaled_height = 1;
		}

		if(scaled_width + scaled_height == 2)
			break;

		if(sizes)
		{
			sizes[miplevel * 2] = scaled_width;
			sizes[miplevel * 2 + 1] = scaled_height;
		}
		miplevel++;
	}

	return miplevel;
}

static int Image_CalcMipmapSize(int scaled_width, int scaled_height, bool cube, int *offsets)
{
	int side = (cube ? 6 : 1);
	int mipSize = scaled_width * scaled_height * 4 * side;
	if(offsets)
		*(offsets++) = 0;

	while (scaled_width > 1 || scaled_height > 1) {

		scaled_width >>= 1;
		scaled_height >>= 1;

		if (scaled_width < 1) {
			scaled_width = 1;
		}

		if (scaled_height < 1) {
			scaled_height = 1;
		}

		if(scaled_width + scaled_height == 2)
			break;

		if(offsets)
			*(offsets++) = mipSize;

		int size = scaled_width * scaled_height * 4 * side;

		mipSize += size;
	}

	return mipSize;
}

static int Image_CalcMapmapLevels(int scaled_width, int scaled_height, int *sizes)
{
	int miplevel = 1;
	if(sizes)
	{
		sizes[0] = scaled_width;
		sizes[1] = scaled_height;
	}

	while (scaled_width > 1 || scaled_height > 1) {
		scaled_width >>= 1;
		scaled_height >>= 1;

		if (scaled_width < 1) {
			scaled_width = 1;
		}

		if (scaled_height < 1) {
			scaled_height = 1;
		}

		if(scaled_width + scaled_height == 2)
			break;

		if(sizes)
		{
			sizes[miplevel * 2] = scaled_width;
			sizes[miplevel * 2 + 1] = scaled_height;
		}
		miplevel++;
	}

	return miplevel;
}
#endif

static VkSamplerAddressMode R_VK_ImageSamplerRepeatMode(textureRepeat_t repeat)
{
	switch (repeat) {
		case TR_REPEAT:
			return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		case TR_CLAMP_TO_BORDER:
			return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		case TR_CLAMP_TO_ZERO:
		case TR_CLAMP_TO_ZERO_ALPHA:
		case TR_CLAMP:
#ifdef _SPLASHDAMAGE
		case TR_CLAMP_X:
		case TR_CLAMP_Y:
#endif
			return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
#ifdef _SPLASHDAMAGE
		case TR_MIRROR:
			return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
		case TR_MIRROR_X:
		case TR_MIRROR_Y:
			return VK_SAMPLER_ADDRESS_MODE_MIRROR_CLAMP_TO_EDGE;
#endif
		default:
			common->Warning("R_CreateImage: bad texture repeat %d\n", repeat);
			return VK_SAMPLER_ADDRESS_MODE_REPEAT;
	}
}

static void R_VK_ImageSamplerRepeatModes(textureRepeat_t repeat, VKImageRepeat_t *ret)
{
	ret->repeatS = ret->repeatT = ret->repeatU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	switch (repeat) {
	case TR_REPEAT:
	case TR_CLAMP_TO_BORDER:
	case TR_CLAMP_TO_ZERO:
	case TR_CLAMP_TO_ZERO_ALPHA:
	case TR_CLAMP:
#ifdef _SPLASHDAMAGE
	case TR_MIRROR:
#endif
		ret->repeatS = ret->repeatT = ret->repeatU = R_VK_ImageSamplerRepeatMode(repeat);
		break;
#ifdef _SPLASHDAMAGE
	case TR_CLAMP_X:
	case TR_MIRROR_X:
		ret->repeatS = R_VK_ImageSamplerRepeatMode(repeat);
		break;
	case TR_CLAMP_Y:
	case TR_MIRROR_Y:
		ret->repeatT = R_VK_ImageSamplerRepeatMode(repeat);
		break;
#endif
	default:
		common->Warning("R_CreateImage: bad texture repeat %d\n", repeat);
		break;
	}
}

static void R_VK_ImageSamplerGLFilterMode(int minMode, int magMode, VKImageFilter_t *ret)
{
	switch (minMode) {
		case GL_LINEAR:
			ret->minLinear = true;
			ret->mipmapLinear = false;
			ret->usingMipmap = false;
			break;
		case GL_NEAREST:
			ret->minLinear = false;
			ret->mipmapLinear = false;
			ret->usingMipmap = false;
			break;
		case GL_NEAREST_MIPMAP_NEAREST:
			ret->minLinear = false;
			ret->mipmapLinear = false;
			ret->usingMipmap = true;
			break;
		case GL_NEAREST_MIPMAP_LINEAR:
			ret->minLinear = false;
			ret->mipmapLinear = true;
			ret->usingMipmap = true;
			break;
		case GL_LINEAR_MIPMAP_NEAREST:
			ret->minLinear = true;
			ret->mipmapLinear = false;
			ret->usingMipmap = true;
			break;
		case GL_LINEAR_MIPMAP_LINEAR:
			ret->minLinear = true;
			ret->mipmapLinear = true;
			ret->usingMipmap = true;
			break;
		default:
			common->Warning("R_CreateImage: bad texture GL filter %d\n", minMode);
			ret->minLinear = false;
			ret->mipmapLinear = true;
			ret->usingMipmap = true;
			break;
	}

	switch (magMode) {
		case GL_LINEAR:
			ret->magLinear = true;
			break;
		case GL_NEAREST:
			ret->magLinear = false;
			break;
		default:
			common->Warning("R_CreateImage: bad texture GL filter %d\n", magMode);
			ret->magLinear = true;
			break;
	}
}

static void R_VK_ImageSamplerFilterMode(textureFilter_t filter, VKImageFilter_t *ret)
{
	switch (filter) {
		case TF_LINEAR:
			ret->minLinear = true;
			ret->magLinear = true;
			ret->mipmapLinear = false;
			ret->usingMipmap = false;
			break;
		case TF_NEAREST:
			ret->minLinear = false;
			ret->magLinear = false;
			ret->mipmapLinear = false;
			ret->usingMipmap = false;
			break;
		case TF_DEFAULT:
			R_VK_ImageSamplerGLFilterMode(globalImages->textureMinFilter, globalImages->textureMaxFilter, ret);
			break;
		default:
			common->Warning("R_CreateImage: bad texture filter %d\n", filter);
			ret->minLinear = false;
			ret->magLinear = true;
			ret->mipmapLinear = true;
			ret->usingMipmap = true;
			break;
	}
}

static void R_VK_GenImageSamplerKey(VKSamplerKey_t *key, textureFilter_t linear, textureRepeat_t repeat, bool depthCmp, float lod)
{
	VKImageFilter_t filters;
	VKImageRepeat_t repeats;

	R_VK_ImageSamplerFilterMode(linear, &filters);
	R_VK_ImageSamplerRepeatModes(repeat, &repeats);
	*key = R_VK_GenSamplerKey(filters.minLinear, filters.magLinear, filters.mipmapLinear, repeats.repeatS, repeats.repeatT, repeats.repeatU, depthCmp, filters.usingMipmap ? lod : 0.0f);
}

VkSampler R_VK_GetSampler(textureFilter_t linear, textureRepeat_t repeat, bool depthCmp, float lod)
{
	VKImageFilter_t filters;
	VKImageRepeat_t repeats;

	R_VK_ImageSamplerFilterMode(linear, &filters);
	R_VK_ImageSamplerRepeatModes(repeat, &repeats);
	return R_VK_AllocSampler(filters.minLinear, filters.magLinear, filters.mipmapLinear, repeats.repeatS, repeats.repeatT, repeats.repeatU, depthCmp, filters.usingMipmap ? lod : 0.0f);
}

static int R_VK_AllocImageBuffer(VKImage_t *image, int size, const uint8_t *data, const imageMipmapLevel_t *mipmaps, int numLods)
{
	if(!data)
		return 0;

	if (numLods > 1)
	{
		// 生成mipmap数据
		idList<int> sizes;
		idList<int> offsets;
		sizes.SetNum(numLods * 2);
		offsets.SetNum(numLods);

		for (int i = 0; i < numLods; i++)
		{
			sizes[i * 2] = mipmaps[i].width;
			sizes[i * 2 + 1] = mipmaps[i].height;
			offsets[i] = mipmaps[i].offset;
		}

		// 创建缓冲区
		R_VK_UploadImageData(image, size, data, offsets.Ptr(), sizes.Ptr());

		return size;
	}
	else
	{
		// 创建缓冲区
		R_VK_UploadImageData(image, size, data, NULL, NULL);
		return size;
	}
}

/*
================
GenerateImage_VK

The alpha channel bytes should be 255 if you don't
want the channel.

We need a material characteristic to ask for specific texture modes.

Designed limitations of flexibility:

No support for texture borders.

No support for texture border color.

No support for texture environment colors or GL_BLEND or GL_DECAL
texture environments, because the automatic optimization to single
or dual component textures makes those modes potentially undefined.

No non-power-of-two images.

No palettized textures.

There is no way to specify separate wrap/clamp values for S and T

There is no way to specify explicit mip map levels

================
*/
void idImage::GenerateImage_VK(const byte *pic, int width, int height,
							textureFilter_t filterParm, bool allowDownSizeParm,
							textureRepeat_t repeatParm, textureDepth_t depthParm)
{
	bool	preserveBorder;
	byte		*scaledBuffer;
	int			scaled_width, scaled_height;
	byte		*shrunk;

	PurgeImage_VK();

	filter = filterParm;
	allowDownSize = allowDownSizeParm;
	repeat = repeatParm;
	depth = depthParm;

	// if we don't have a rendering context, just return after we
	// have filled in the parms.  We must have the values set, or
	// an image match from a shader before OpenGL starts would miss
	// the generated texture

	if (!glConfig.isInitialized) {
		return;
	}

	// don't let mip mapping smear the texture into the clamped border
	if (repeat == TR_CLAMP_TO_ZERO) {
		preserveBorder = true;
	} else {
		preserveBorder = false;
	}

	// make sure it is a power of 2
	scaled_width = MakePowerOfTwo(width);
	scaled_height = MakePowerOfTwo(height);
#ifdef _SPLASHDAMAGE
	sourceWidth = scaled_width;
	sourceHeight = scaled_height;
#endif

	if (scaled_width != width || scaled_height != height) {
		common->Error("GenerateImage_VK: not a power of 2 image");
	}

	// Optionally modify our width/height based on options/hardware
	GetDownsize(scaled_width, scaled_height);

	scaledBuffer = NULL;

	// generate the texture number
	texnum = VK_AllocImage(&vk_image);

	// select proper internal format before we resample
	internalFormat = SelectInternalFormat(&pic, 1, width, height, depth);

	// copy or resample data as appropriate for first MIP level
	if ((scaled_width == width) && (scaled_height == height)) {
		// we must copy even if unchanged, because the border zeroing
		// would otherwise modify const data
		scaledBuffer = (byte *)R_StaticAlloc(sizeof(unsigned) * scaled_width * scaled_height);
		memcpy(scaledBuffer, pic, width*height*4);
	} else {
		// resample down as needed (FIXME: this doesn't seem like it resamples anymore!)
		// scaledBuffer = R_ResampleTexture( pic, width, height, width >>= 1, height >>= 1 );
		scaledBuffer = R_MipMap(pic, width, height, preserveBorder);
		width >>= 1;
		height >>= 1;

		if (width < 1) {
			width = 1;
		}

		if (height < 1) {
			height = 1;
		}

		while (width > scaled_width || height > scaled_height) {
			shrunk = R_MipMap(scaledBuffer, width, height, preserveBorder);
			R_StaticFree(scaledBuffer);
			scaledBuffer = shrunk;

			width >>= 1;
			height >>= 1;

			if (width < 1) {
				width = 1;
			}

			if (height < 1) {
				height = 1;
			}
		}

		// one might have shrunk down below the target size
		scaled_width = width;
		scaled_height = height;
	}

	uploadHeight = scaled_height;
	uploadWidth = scaled_width;
	type = TT_2D;

	// zero the border if desired, allowing clamped projection textures
	// even after picmip resampling or careless artists.
	if (repeat == TR_CLAMP_TO_ZERO) {
		byte	rgba[4];

		rgba[0] = rgba[1] = rgba[2] = 0;
		rgba[3] = 255;
		R_SetBorderTexels((byte *)scaledBuffer, width, height, rgba);
	}

	if (repeat == TR_CLAMP_TO_ZERO_ALPHA) {
		byte	rgba[4];

		rgba[0] = rgba[1] = rgba[2] = 255;
		rgba[3] = 0;
		R_SetBorderTexels((byte *)scaledBuffer, width, height, rgba);
	}

#ifdef _SPLASHDAMAGE //karin: image generator functor
	if (generatorFunction == NULL && generatorFunctor == NULL && ( ( depth == TD_BUMP && globalImages->image_writeNormalTGA.GetBool() ) || ( depth != TD_BUMP && globalImages->image_writeTGA.GetBool() ) ))
#else
	if (generatorFunction == NULL && ( ( depth == TD_BUMP && globalImages->image_writeNormalTGA.GetBool() ) || ( depth != TD_BUMP && globalImages->image_writeTGA.GetBool() ) ))
#endif
	{
		// Optionally write out the texture to a .tga
		char filename[MAX_IMAGE_NAME];
		ImageProgramStringToCompressedFileName(imgName, filename);
		char *ext = strrchr(filename, '.');

		if (ext) {
			strcpy(ext, ".tga");
			// swap the red/alpha for the write
			/*
			if ( depth == TD_BUMP ) {
				for ( int i = 0; i < scaled_width * scaled_height * 4; i += 4 ) {
					scaledBuffer[ i ] = scaledBuffer[ i + 3 ];
					scaledBuffer[ i + 3 ] = 0;
				}
			}
			*/
			R_WriteTGA(filename, scaledBuffer, scaled_width, scaled_height, false);

			// put it back
			/*
			if ( depth == TD_BUMP ) {
				for ( int i = 0; i < scaled_width * scaled_height * 4; i += 4 ) {
					scaledBuffer[ i + 3 ] = scaledBuffer[ i ];
					scaledBuffer[ i ] = 0;
				}
			}
			*/
		}
	}

	// swap the red and alpha for rxgb support
	// do this even on tga normal maps so we only have to use
	// one fragment program
	// if the image is precompressed ( either in palletized mode or true rxgb mode )
	// then it is loaded above and the swap never happens here
	if (depth == TD_BUMP && globalImages->image_useNormalCompression.GetInteger() != 1) {
#if 1 //k2023 texture2D().agb
		if(1)
#else
		if (glConfig.textureCompressionAvailable)
#endif
		{
		for (int i = 0; i < scaled_width * scaled_height * 4; i += 4) {
			scaledBuffer[ i + 3 ] = scaledBuffer[ i ];
			scaledBuffer[ i ] = 0;
		}
		}
		else // texture2D().rgb
		{
		for (int i = 0; i < scaled_width * scaled_height * 4; i += 4) {
			scaledBuffer[ i + 3 ] = 255;
		}
		}
	}

	// upload the main image level
	Bind();

	// create and upload the mip map levels, which we do in all cases, even if we don't think they are needed
	int		miplevel;

	miplevel = 0;

	imageMipmap_t imgData;
	imgData.AppendLevel(scaled_width, scaled_height, scaledBuffer);

	int baseWidth = scaled_width;
	int baseHeight = scaled_height;

	while (scaled_width > 1 || scaled_height > 1) {
		// preserve the border after mip map unless repeating
		shrunk = R_MipMap(scaledBuffer, scaled_width, scaled_height, preserveBorder);
		R_StaticFree(scaledBuffer);
		scaledBuffer = shrunk;

		scaled_width >>= 1;
		scaled_height >>= 1;

		if (scaled_width < 1) {
			scaled_width = 1;
		}

		if (scaled_height < 1) {
			scaled_height = 1;
		}

		miplevel++;

#ifdef _SPLASHDAMAGE
		if(mipmapState != defaultMipmapState)
		SetMipmapLevel( scaledBuffer, scaled_width, scaled_height, miplevel, mipmapState );
#endif

		// this is a visualization tool that shades each mip map
		// level with a different color so you can see the
		// rasterizer's texture level selection algorithm
		// Changing the color doesn't help with lumminance/alpha/intensity formats...
		if (depth == TD_DIFFUSE && globalImages->image_colorMipLevels.GetBool()) {
			R_BlendOverTexture((byte *)scaledBuffer, scaled_width * scaled_height, mipBlendColors[miplevel]);
		}

		// upload the mip map
		imgData.AppendLevel(scaled_width, scaled_height, scaledBuffer);

		//R_WritePNG(va("list/%s_%d.png", imgName.c_str(), miplevel + 1), scaledBuffer, scaled_width, scaled_height, 4);
	}

	if (scaledBuffer != 0) {
		R_StaticFree(scaledBuffer);
	}

	VK_CreateImage(vk_image, baseWidth, baseHeight, VK_FORMAT_R8G8B8A8_UNORM, false, 1, miplevel + 1, IU_SAMPLER, 0, false);
	SetDebugInfo_VK(false);
	VkSampler sampler = R_VK_GetSampler(filter, repeat, false, vk_image->mipLevels - 1);
	vk_image->sampler = sampler;

	VKASSERT(imgData.NumLevels() == vk_image->mipLevels);

	R_VK_AllocImageBuffer(vk_image, imgData.DataSize(), imgData.DataPtr(), imgData.LodPtr(), imgData.NumLevels());
}

/*
====================
GenerateCubeImage_VK

Non-square cube sides are not allowed
====================
*/
void idImage::GenerateCubeImage_VK(const byte *pic[6], int size,
                                textureFilter_t filterParm, bool allowDownSizeParm,
                                textureDepth_t depthParm)
{
	int			scaled_width, scaled_height;
	int			width, height;
	int			i;

	PurgeImage_VK();

	filter = filterParm;
	allowDownSize = allowDownSizeParm;
	depth = depthParm;

	type = TT_CUBIC;

	// if we don't have a rendering context, just return after we
	// have filled in the parms.  We must have the values set, or
	// an image match from a shader before OpenGL starts would miss
	// the generated texture
	if (!glConfig.isInitialized) {
		return;
	}

#if 0
	if (! glConfig.cubeMapAvailable) {
		return;
	}
#endif

	width = height = size;
#ifdef _SPLASHDAMAGE
	sourceWidth = width;
	sourceHeight = height;
#endif

	// generate the texture number
	texnum = VK_AllocImage(&vk_image);

	// select proper internal format before we resample
	internalFormat = SelectInternalFormat(pic, 6, width, height, depth);

	// don't bother with downsample for now
	scaled_width = width;
	scaled_height = height;

	uploadHeight = scaled_height;
	uploadWidth = scaled_width;

	Bind();

	// no other clamp mode makes sense
	imageMipmap_t imgData;

	// upload the base level
	imgData.AppendCubeLevel(scaled_width, scaled_height, (const void **)pic);
	int baseWidth = scaled_width;
	int baseHeight = scaled_height;

	// create and upload the mip map levels
	int		miplevel;
	byte	*shrunk[6];

	for (i = 0 ; i < 6 ; i++) {
		shrunk[i] = R_MipMap(pic[i], scaled_width, scaled_height, false);
	}

	miplevel = 1;

	while (scaled_width > 1) {
		int lodWidth = scaled_width / 2;
		int lodHeight = scaled_height / 2;
		imgData.AppendCubeLevel(lodWidth, lodHeight, (const void **)shrunk);

		for (i = 0 ; i < 6 ; i++) {
			byte	*shrunken;

			if (scaled_width > 2) {
				shrunken = R_MipMap(shrunk[i], scaled_width/2, scaled_height/2, false);
			} else {
				shrunken = NULL;
			}

			R_StaticFree(shrunk[i]);
			shrunk[i] = shrunken;
		}

		scaled_width >>= 1;
		scaled_height >>= 1;
		miplevel++;
	}

	VK_CreateImage(vk_image, baseWidth, baseHeight, VK_FORMAT_R8G8B8A8_UNORM, true, 1, miplevel, IU_SAMPLER, 0, false);
	SetDebugInfo_VK(false);
	VkSampler sampler = R_VK_GetSampler(filter, TR_REPEAT, false, vk_image->mipLevels - 1);
	vk_image->sampler = sampler;

	VKASSERT(imgData.NumLevels() == vk_image->mipLevels);

	R_VK_AllocImageBuffer(vk_image, imgData.DataSize(), imgData.DataPtr(), imgData.LodPtr(), imgData.NumLevels());
}

void idImage::GenerateDepthStencilImage_VK( int width, int height, bool allowDownSizeParm, textureFilter_t filterParm, textureRepeat_t repeatParm, int component, int stencilComponent, bool compare )
{
	int			scaled_width, scaled_height;

	PurgeImage_VK();

	filter = TF_NEAREST;
	allowDownSize = allowDownSizeParm;
	repeat = repeatParm;
	depth = TD_HIGH_QUALITY;
	cubeFiles = CF_2D;

	type = TT_2D;

	// if we don't have a rendering context, just return after we
	// have filled in the parms.  We must have the values set, or
	// an image match from a shader before the render starts would miss
	// the generated texture
	if (!glConfig.isInitialized) {
		return;
	}

	// make sure it is a power of 2
	scaled_width = MakePowerOfTwo(width);
	scaled_height = MakePowerOfTwo(height);

	if (scaled_width != width || scaled_height != height) {
		common->Error("GenerateDepthStencilImage_VK: not a power of 2 image");
	}

#ifdef _SPLASHDAMAGE
	sourceWidth = scaled_width;
	sourceHeight = scaled_height;
#endif
	// Optionally modify our width/height based on options/hardware
	//GetDownsize(scaled_width, scaled_height);

	scaled_width = width;
	scaled_height = height;
	uploadWidth = scaled_width;
	uploadHeight = scaled_height;

	int dataType;
	switch (component) {
		case 32:
			internalFormat = GL_DEPTH32F_STENCIL8;
			dataType = VK_FORMAT_D32_SFLOAT_S8_UINT;
			break;
		case 24:
		default:
			internalFormat = GL_DEPTH24_STENCIL8;
			dataType = VK_FORMAT_D24_UNORM_S8_UINT;
			break;
	}

	texnum = VK_AllocImage(&vk_image);

	Bind();

	// no other clamp mode makes sense

	// set the minimize / maximize filtering

	// upload the base level

	//GL_CheckErrors("GenerateDepthStencilImage::start");
	VK_CreateImage(vk_image, scaled_width, scaled_height, dataType, false, 1, 1, IU_SAMPLER | IU_ATTACHMENT, 0, false);
	SetDebugInfo_VK(false);
	//GL_CheckErrors("GenerateDepthStencilImage::end");

	VkSampler sampler = R_VK_GetSampler(TF_NEAREST, repeat, compare, vk_image->mipLevels - 1);
	vk_image->sampler = sampler;

	// see if we messed anything up
	if(compare)
	{
		qglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE );
		qglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL );
	}
	else
	{
        VK_ChooseImageView(vk_image, IA_STENCIL);
	}
}

void idImage::GenerateShadowArray_VK( int width, int height, int numSides, textureFilter_t filterParm, textureRepeat_t repeatParm, int component, bool compare )
{
	int			scaled_width, scaled_height;

	PurgeImage();

	filter = filterParm;
	repeat = repeatParm;
	depth = TD_SHADOW_ARRAY;
	cubeFiles = CF_2D_ARRAY;

	type = TT_2D_ARRAY;

	// if we don't have a rendering context, just return after we
	// have filled in the parms.  We must have the values set, or
	// an image match from a shader before the render starts would miss
	// the generated texture
	if (!glConfig.isInitialized) {
		return;
	}

	// make sure it is a power of 2
	scaled_width = MakePowerOfTwo(width);
	scaled_height = MakePowerOfTwo(height);

	if (scaled_width != width || scaled_height != height) {
		common->Error("GenerateShadowArray: not a power of 2 image");
	}

#ifdef _SPLASHDAMAGE
	sourceWidth = scaled_width;
	sourceHeight = scaled_height;
#endif
	// Optionally modify our width/height based on options/hardware
	//GetDownsize(scaled_width, scaled_height);

	scaled_width = width;
	scaled_height = height;
	uploadHeight = scaled_height;
	uploadWidth = scaled_width;

	int dataType;
	switch (component) {
		case 16:
			internalFormat = GL_DEPTH_COMPONENT16;
			dataType = VK_FORMAT_D16_UNORM;
			break;
		case 32:
			internalFormat = GL_DEPTH_COMPONENT32F;
			dataType = VK_FORMAT_D32_SFLOAT;
			break;
		case 24:
		default:
			internalFormat = GL_DEPTH_COMPONENT24;
			dataType = VK_FORMAT_D24_UNORM_S8_UINT;
			break;
	}

	texnum = VK_AllocImage(&vk_image);

	Bind();

	VK_CreateImage(vk_image, scaled_width, scaled_height, dataType, false, numSides, 1, IU_SAMPLER | IU_ATTACHMENT, 0, false);
	SetDebugInfo_VK(false);

	// no other clamp mode makes sense
	// set the minimize / maximize filtering
	VkSampler sampler = R_VK_GetSampler(filter, TR_CLAMP_TO_ZERO, compare, vk_image->mipLevels - 1);
	vk_image->sampler = sampler;

	// see if we messed anything up
}

/*
===============
PurgeImage_VK
===============
*/
#ifdef _MULTITHREAD
void idImage::PurgeImage_VK(bool pending)
#else
void idImage::PurgeImage_VK()
#endif
{
#ifdef _MULTITHREAD
	if(multithreadActive && pending)
	{
		renderThread->AddPurgeList(this);
		return;
	}
#endif
	if (vk_image) {
		R_VK_RemoveUploadImageList(this);
		R_VK_DestroyImage(texnum);	// this should be the ONLY place it is ever called!
		SetDebugInfo_VK(true);
		vk_image = NULL;
	}
	texnum = TEXTURE_NOT_LOADED;

	// clear all the current binding caches, so the next bind will do a real one
	for (int i = 0 ; i < MAX_MULTITEXTURE_UNITS ; i++) {
		backEnd.glState.tmu[i].current2DMap = -1;
		backEnd.glState.tmu[i].current3DMap = -1;
		backEnd.glState.tmu[i].currentCubeMap = -1;
	}
}

/*
=============
RB_UploadScratchImage_VK

if rows = cols * 6, assume it is a cube map animation
=============
*/
void idImage::UploadScratch_VK(const byte *data, int cols, int rows)
{
	const bool rendering = vk_context.inRenderPass;

	// if rows = cols * 6, assume it is a cube map animation
	if (rows == cols * 6) {
		if (type != TT_CUBIC) {
			type = TT_CUBIC;
			uploadWidth = -1;	// for a non-sub upload
		}

		Bind();

		rows /= 6;

		// if the scratchImage isn't in the format we want, specify it as a new texture
		if (cols != uploadWidth || rows != uploadHeight) {
#ifdef _SPLASHDAMAGExxx
			sourceWidth = cols;
			sourceHeight = rows;
#endif
			uploadWidth = cols;
			uploadHeight = rows;

			// upload the base level
			RecreateImage_VK();
			VK_CreateImage(vk_image, uploadWidth, uploadHeight, vk_image->format, true, vk_image->layers, 1, IU_SAMPLER, 0, false);
			SetDebugInfo_VK(false);
			if(rendering)
				R_VK_EndMainRenderPass();
			R_VK_AllocImageBuffer(vk_image, cols * rows * 4 * 6, data, NULL, NULL);
			if(rendering)
				R_VK_BeginMainRenderPass();
		}

		// no other clamp mode makes sense
		VkSampler sampler = R_VK_GetSampler(TF_LINEAR, TR_CLAMP_TO_ZERO, false, 0);
		vk_image->sampler = sampler;
	} else {
		// otherwise, it is a 2D image
		if (type != TT_2D) {
			type = TT_2D;
			uploadWidth = -1;	// for a non-sub upload
		}

		Bind();

		// if the scratchImage isn't in the format we want, specify it as a new texture
		if (cols != uploadWidth || rows != uploadHeight) {
#ifdef _SPLASHDAMAGExxx
			sourceWidth = cols;
			sourceHeight = rows;
#endif
			uploadWidth = cols;
			uploadHeight = rows;

			RecreateImage_VK();
			VK_CreateImage(vk_image, uploadWidth, uploadHeight, vk_image->format, false, vk_image->layers, 1, IU_SAMPLER, 0, false);
			SetDebugInfo_VK(false);
			if(rendering)
				R_VK_EndMainRenderPass();
			R_VK_AllocImageBuffer(vk_image, cols * rows * 4, data, NULL, NULL);
			if(rendering)
				R_VK_BeginMainRenderPass();
		} else {
			// otherwise, just subimage upload it so that drivers can tell we are going to be changing
			// it and don't try and do a texture compression
			if(!vk_image->image)
			{
				VK_CreateImage(vk_image, uploadWidth, uploadHeight, vk_image->format, false, vk_image->layers, 1, IU_SAMPLER, 0, false);
			}

			int sizes[] = { cols, rows };
			int offsets[] = { 0 };
			if(rendering)
				R_VK_EndMainRenderPass();
			R_VK_UploadImageSubData(vk_image, cols * rows * 4, data, 0, offsets, sizes);
			if(rendering)
				R_VK_BeginMainRenderPass();
		}

		// these probably should be clamp, but we have a lot of issues with editor
		// geometry coming out with texcoords slightly off one side, resulting in
		// a smear across the entire polygon
		VkSampler sampler = R_VK_GetSampler(TF_LINEAR, TR_REPEAT, false, 0);
		vk_image->sampler = sampler;
	}
}

/*
====================
CopyFramebuffer_VK
====================
*/
void idImage::CopyFramebuffer_VK(int x, int y, int imageWidth, int imageHeight, bool useOversizedBuffer, bool flipY)
{
	const bool inRenderPass = vk_context.inRenderPass;

	if(inRenderPass)
		R_VK_EndRenderPass();

	Bind();

	if (cvarSystem->GetCVarBool("g_lowresFullscreenFX")) {
		imageWidth = 512;
		imageHeight = 512;
	}

	// if the size isn't a power of 2, the image must be increased in size
	int	potWidth, potHeight;

	potWidth = MakePowerOfTwo(imageWidth);
	potHeight = MakePowerOfTwo(imageHeight);

	// flip Y
	y = vk_backend.dynamicState.renderHeight - y - imageHeight;

#ifdef _SPLASHDAMAGE
	int scaled_width = potWidth;
	int scaled_height = potHeight;
#endif
	//k: fix berserk/double/grabber/helltime vision
#if !defined(GL_ES_VERSION_2_0)
	GetDownsize(imageWidth, imageHeight);
	GetDownsize(potWidth, potHeight);
#endif

	// only resize if the current dimensions can't hold it at all,
	// otherwise subview renderings could thrash this
	if ((useOversizedBuffer && (uploadWidth < potWidth || uploadHeight < potHeight))
	    || (!useOversizedBuffer && (uploadWidth != potWidth || uploadHeight != potHeight))) {
#ifdef _SPLASHDAMAGE
		sourceWidth = scaled_width;
		sourceHeight = scaled_height;
#endif
		uploadWidth = potWidth;
		uploadHeight = potHeight;

		if (potWidth == imageWidth && potHeight == imageHeight) {
			RecreateImage_VK();
			VK_CreateImage(vk_image, imageWidth, imageHeight, VK_FORMAT_R8G8B8A8_UNORM, false, 1, 1, IU_SAMPLER | IU_COPY_COLOR, 0, false); // only RGB and alpha is 1
			SetDebugInfo_VK(false);

			R_VK_CopyColorAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, imageWidth, imageHeight, flipY);
		} else {
			//byte	*junk;
			// we need to create a dummy image with power of two dimensions,
			// then do a glCopyTexSubImage2D of the data we want
			// this might be a 16+ meg allocation, which could fail on _alloca
			//junk = (byte *)Mem_Alloc(potWidth * potHeight * 4);
			//memset(junk, 0, potWidth * potHeight * 4);		//!@#
			RecreateImage_VK();
			VK_CreateImage(vk_image, potWidth, potHeight, VK_FORMAT_R8G8B8A8_UNORM, false, 1, 1, IU_SAMPLER | IU_COPY_COLOR, 0, false); // only RGB and alpha is 1
			SetDebugInfo_VK(false);

			//Mem_Free(junk);

			R_VK_CopyColorAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, potWidth, potHeight, flipY);
		}
		R_VK_Bind(vk_image);

		VkSampler sampler = R_VK_GetSampler(TF_LINEAR, TR_CLAMP_TO_ZERO, false, 0);
		vk_image->sampler = sampler;
	} else {
		// otherwise, just subimage upload it so that drivers can tell we are going to be changing
		// it and don't try and do a texture compression or some other silliness
		if(!vk_image->image)
		{
			VK_CreateImage(vk_image, uploadWidth, uploadHeight, VK_FORMAT_R8G8B8A8_UNORM, false, 1, 1, IU_SAMPLER | IU_COPY_COLOR, 0, false);
		}

		R_VK_CopyColorAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, imageWidth, imageHeight, flipY);
	}

	// if the image isn't a full power of two, duplicate an extra row and/or column to fix bilerps
	if (imageWidth != potWidth) {
		R_VK_CopyColorAttachmentImage(vk_image, x+imageWidth-1, y, 1, imageHeight, imageWidth, 0, 1, imageHeight, flipY);
	}

	if (imageHeight != potHeight) {
		R_VK_CopyColorAttachmentImage(vk_image, x, y+imageHeight-1, imageWidth, 1, 0, imageHeight, imageWidth, 1, flipY);
	}

#if 0
	//if(!flipY)
	{
		extern bool fff;
		extern idStr nnn;
		fff = flipY;
		nnn = imgName;
		void *ptr = malloc(imageWidth*imageHeight*4);
		qglReadPixels(x,y,imageWidth, imageHeight,0,0,ptr);
		free(ptr);
	}
#endif
	backEnd.c_copyFrameBuffer++;

	if(inRenderPass)
	{
		R_VK_BeginRenderPass();
		R_VK_SetRenderPass(VK_GetCurrentRenderPass(), 0, 0);
	}

#if 0
	if (imgName.Icmp("_scratch"))
		return;
	printf("CCC %d %d %d\n", vk_backend.frameCount, vk_context.frameIndex, vk_context.swapchain.imageIndex);
	const bool inRenderPass = vk_context.inRenderPass;
	if (inRenderPass)
				R_VK_EndMainRenderPass();
	int width = imageWidth;
	int height = imageHeight; //vk_context.swapchain.height;
	int size = width * height * 4;
	VKBufferMap_t map;
	R_VK_AllocStagingReadBuffer(size, &map);
	VK_CopyColorAttachmentImageToBuffer(map.buffer, x, y, width, height, map.offset, width, height, vk_buffer.stagingReadBuffer.currentStagingCommandBuffer);
	R_VK_EndStagingReadBuffer();
	if (inRenderPass)
	R_VK_BeginMainRenderPass();

	byte *pixels = (byte *)malloc(size);
	memcpy(pixels, map.ptr, size);
	R_WritePNG(va("berserk/%d.png", vk_backend.frameCount), pixels, width, height, 4, false);
#endif
}

/*
====================
CopyDepthbuffer_VK

This should just be part of copyFramebuffer once we have a proper image type field
====================
*/
void idImage::CopyDepthbuffer_VK(int x, int y, int imageWidth, int imageHeight)
{
	const bool inRenderPass = vk_context.inRenderPass;

	if(inRenderPass)
		R_VK_EndRenderPass();

	Bind();

	// if the size isn't a power of 2, the image must be increased in size
	int	potWidth, potHeight;

	GLenum depthComponent = vk_context.swapchain.depthStencilFormat;

	potWidth = MakePowerOfTwo(imageWidth);
	potHeight = MakePowerOfTwo(imageHeight);

	// flip Y
	y = vk_backend.dynamicState.renderHeight - y - imageHeight;

	if (uploadWidth != potWidth || uploadHeight != potHeight) {
#ifdef _SPLASHDAMAGE
		sourceWidth = potWidth;
		sourceHeight = potHeight;
#endif
		uploadWidth = potWidth;
		uploadHeight = potHeight;

		if (potWidth == imageWidth && potHeight == imageHeight) {
			RecreateImage_VK();
			VK_CreateImage(vk_image, imageWidth, imageHeight, depthComponent, false, 1, 1, IU_SAMPLER, 0, false);
			SetDebugInfo_VK(false);

			R_VK_CopyDepthStencilAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, imageWidth, imageHeight, IA_DEPTH_STENCIL);
			VK_ChooseImageView(vk_image, IA_DEPTH);
		} else {
			// we need to create a dummy image with power of two dimensions,
			// then do a glCopyTexSubImage2D of the data we want
			RecreateImage_VK();
			VK_CreateImage(vk_image, imageWidth, imageHeight, depthComponent, false, 1, 1, IU_SAMPLER, 0, false);
			SetDebugInfo_VK(false);

			R_VK_CopyDepthStencilAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, imageHeight, imageHeight, IA_DEPTH_STENCIL);
			VK_ChooseImageView(vk_image, IA_DEPTH);
		}

		VkSampler sampler = R_VK_GetSampler(TF_NEAREST, TR_CLAMP_TO_ZERO, false, 0);
		vk_image->sampler = sampler;
	} else {
		// otherwise, just subimage upload it so that drivers can tell we are going to be changing
		// it and don't try and do a texture compression or some other silliness
		if(!vk_image->image)
		{
			VK_CreateImage(vk_image, uploadWidth, uploadHeight, depthComponent, false, 1, 1, IU_SAMPLER, 0, false);
		}

		R_VK_CopyDepthStencilAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, imageWidth, imageHeight, IA_DEPTH_STENCIL);
	}

	if(inRenderPass)
	{
		R_VK_BeginRenderPass();
		R_VK_SetRenderPass(VK_GetCurrentRenderPass(), 0, 0);
	}
}

/*
====================
CopyStencilbuffer_VK

This should just be part of copyFramebuffer once we have a proper image type field
====================
*/
void idImage::CopyStencilbuffer_VK(int x, int y, int imageWidth, int imageHeight)
{
	const bool inRenderPass = vk_context.inRenderPass;

	if(inRenderPass)
		R_VK_EndRenderPass();

	Bind();

	// if the size isn't a power of 2, the image must be increased in size
	int	potWidth, potHeight;

	int stencilComponent = vk_context.swapchain.depthStencilFormat;

	potWidth = MakePowerOfTwo(imageWidth);
	potHeight = MakePowerOfTwo(imageHeight);

	// flip Y
	y = vk_backend.dynamicState.renderHeight - y - imageHeight;

	if (uploadWidth != potWidth || uploadHeight != potHeight) {
#ifdef _SPLASHDAMAGE
		sourceWidth = potWidth;
		sourceHeight = potHeight;
#endif
		uploadWidth = potWidth;
		uploadHeight = potHeight;

		if (potWidth == imageWidth && potHeight == imageHeight) {
			RecreateImage_VK();
			VK_CreateImage(vk_image, imageWidth, imageHeight, stencilComponent, false, 1, 1, IU_SAMPLER, 0, false);
			SetDebugInfo_VK(false);

			R_VK_CopyDepthStencilAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, imageWidth, imageHeight, IA_DEPTH_STENCIL);
			VK_ChooseImageView(vk_image, IA_STENCIL);
		} else {
			// we need to create a dummy image with power of two dimensions,
			// then do a glCopyTexSubImage2D of the data we want
			RecreateImage_VK();
			VK_CreateImage(vk_image, imageWidth, imageHeight, stencilComponent, false, 1, 1, IU_SAMPLER, 0, false);
			SetDebugInfo_VK(false);

			R_VK_CopyDepthStencilAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, imageHeight, imageHeight, IA_DEPTH_STENCIL);
			VK_ChooseImageView(vk_image, IA_STENCIL);
		}

		VkSampler sampler = R_VK_GetSampler(TF_NEAREST, TR_CLAMP_TO_ZERO, false, 0);
		vk_image->sampler = sampler;
	} else {
		// otherwise, just subimage upload it so that drivers can tell we are going to be changing
		// it and don't try and do a texture compression or some other silliness
		if(!vk_image->image)
		{
			VK_CreateImage(vk_image, uploadWidth, uploadHeight, stencilComponent, false, 1, 1, IU_SAMPLER, 0, false);
		}

		R_VK_CopyDepthStencilAttachmentImage(vk_image, x, y, imageWidth, imageHeight, 0, 0, imageWidth, imageHeight, IA_DEPTH_STENCIL);
	}

	if(inRenderPass)
	{
		R_VK_BeginRenderPass();
		R_VK_SetRenderPass(VK_GetCurrentRenderPass(), 0, 0);
	}
}

void idImage::RecreateImage_VK()
{
	const int oldLayers = vk_image && vk_image->layers > 0 ? vk_image->layers : 1;
	const VkFormat oldFormat = vk_image && vk_image->format > 0 ? vk_image->format : VK_FORMAT_R8G8B8A8_UNORM;
#if 0
	if(TEXTURE_NOT_LOADED != texnum)
#endif
	{
#if 1
		R_VK_ReCreateImage(texnum); // now vk_image is not change and zero-filled, and don't need re-binding
#else
		R_VK_CreateNewImage(texnum, &vk_image);

		// re-bind the texture if is current
		tmu_t			*tmu = &backEnd.glState.tmu[backEnd.glState.currenttmu];
		if (type == TT_2D) {
			if (tmu->current2DMap == texnum)
				R_VK_BindType(TUT_2D, vk_image);
		} else if (type == TT_CUBIC) {
			if (tmu->currentCubeMap != texnum)
				R_VK_BindType(TUT_CUBEMAP, vk_image);
		}
#if !defined(GL_ES_VERSION_2_0)
		else if (type == TT_3D) {
			if (tmu->current3DMap != texnum)
				R_VK_BindTexture(GL_TEXTURE_3D, vk_image);
		}
#endif
#ifdef GL_ES_VERSION_3_0
		else if (type == TT_2D_ARRAY) {
			if (tmu->current2DArrayMap != texnum)
				R_VK_BindType(TUT_2D_ARRAY, vk_image);
		}
#endif
#endif
	}
#if 0
	else
	{
		texnum = VK_AllocImage(&vk_image);
		//common->Error("RecreateImage_VK: texnum %d is invalid.\n", texnum);
	}
#endif

	vk_image->layers = oldLayers;
	vk_image->format = oldFormat;
}

void idImage::SetDebugInfo_VK(bool purge)
{
	if (!vk_image)
		return;

	const char *typeName = type == TT_CUBIC ? "Cube" : (type == TT_2D_ARRAY ? "2DArray" : "2D");

	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_IMAGE, (uint64_t)vk_image->image, "%s%s_%s_%s_%d::%d::%s", purge ? "free_image" : "image", precompressedFile ? "_compressed" : "", typeName, VK_EnumToName_VkFormat(vk_image->format), vk_context.frameIndex, texnum, imgName.c_str());
	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_IMAGE_VIEW, (uint64_t)vk_image->imageView, "%s%s_%s_%s_%d::%d::%s", purge ? "free_imageView" : "imageView", precompressedFile ? "_compressed" : "", typeName, VK_EnumToName_VkFormat(vk_image->format), vk_context.frameIndex, texnum, imgName.c_str());
	VKDEBUG_SET_NAME(VK_OBJECT_TYPE_IMAGE_VIEW, (uint64_t)vk_image->imageView2, "%s%s_%s_%s_%d::%d::%s", purge ? "free_imageView2" : "imageView2", precompressedFile ? "_compressed" : "", typeName, VK_EnumToName_VkFormat(vk_image->format), vk_context.frameIndex, texnum, imgName.c_str());
}

void idImage::SetImageFilterAndRepeat_VK() const
{
	if (!vk_image)
		return;

	VKSamplerKey_t key;
	VkSampler sampler;
	if (VK_NULL_HANDLE != vk_image->sampler && R_VK_FindSamplerKey(vk_image->sampler, &key))
		sampler = R_VK_GetSampler(filter, repeat, key.depthCmp, key.lod);
	else
		sampler = R_VK_GetSampler(filter, repeat, type == TT_2D_ARRAY, vk_image->mipLevels - 1);

	//if (sampler == vk_image->sampler) common->DPrintf("Image %s sampler not change\n", imgName.c_str());

	vk_image->sampler = sampler;
}

void idImage::UpdateImageFilter_VK()
{
	if (!vk_image)
		return;

	VKSamplerKey_t key;
	if (VK_NULL_HANDLE != vk_image->sampler)
	{
		VKSamplerKey_t oldKey;
		if (R_VK_FindSamplerKey(vk_image->sampler, &oldKey))
		{
			key = oldKey;
			R_VK_GenImageSamplerKey(&oldKey, filter, repeat, oldKey.depthCmp, oldKey.lod);
			key.minLinear = oldKey.minLinear;
			key.magLinear = oldKey.magLinear;
			key.mipmapLinear = oldKey.mipmapLinear;
		}
	}
	else
		R_VK_GenImageSamplerKey(&key, filter, repeat, type == TT_2D_ARRAY, vk_image->mipLevels - 1);

	VkSampler sampler = R_VK_AllocSampler(key.minLinear, key.magLinear, key.mipmapLinear, key.repeatS, key.repeatT, key.repeatU, key.depthCmp, key.lod);

	//if (sampler == vk_image->sampler) common->DPrintf("Image %s sampler not change\n", imgName.c_str());

	vk_image->sampler = sampler;
}

/*
===================
UploadPrecompressedImage_VK

This can be called by the front end during nromal loading,
or by the backend after a background read of the file
has completed
===================
*/
void idImage::UploadPrecompressedImage_VK(byte *data, int len)
{
	ddsFileHeader_t	*header = (ddsFileHeader_t *)(data + 4);

	// ( not byte swapping dwReserved1 dwReserved2 )
	header->dwSize = LittleLong(header->dwSize);
	header->dwFlags = LittleLong(header->dwFlags);
	header->dwHeight = LittleLong(header->dwHeight);
	header->dwWidth = LittleLong(header->dwWidth);
	header->dwPitchOrLinearSize = LittleLong(header->dwPitchOrLinearSize);
	header->dwDepth = LittleLong(header->dwDepth);
	header->dwMipMapCount = LittleLong(header->dwMipMapCount);
	header->dwCaps1 = LittleLong(header->dwCaps1);
	header->dwCaps2 = LittleLong(header->dwCaps2);

	header->ddspf.dwSize = LittleLong(header->ddspf.dwSize);
	header->ddspf.dwFlags = LittleLong(header->ddspf.dwFlags);
	header->ddspf.dwFourCC = LittleLong(header->ddspf.dwFourCC);
	header->ddspf.dwRGBBitCount = LittleLong(header->ddspf.dwRGBBitCount);
	header->ddspf.dwRBitMask = LittleLong(header->ddspf.dwRBitMask);
	header->ddspf.dwGBitMask = LittleLong(header->ddspf.dwGBitMask);
	header->ddspf.dwBBitMask = LittleLong(header->ddspf.dwBBitMask);
	header->ddspf.dwABitMask = LittleLong(header->ddspf.dwABitMask);

	VkFormat format = VK_FORMAT_UNDEFINED;

	precompressedFile = true;

#ifdef _SPLASHDAMAGE
	sourceWidth = header->dwWidth;
	sourceHeight = header->dwHeight;
#endif
	uploadWidth = header->dwWidth;
	uploadHeight = header->dwHeight;
	if (header->ddspf.dwFlags & DDSF_FOURCC) {
		switch (header->ddspf.dwFourCC) {
			case DDS_MAKEFOURCC('D', 'X', 'T', '1'):

				if (header->ddspf.dwFlags & DDSF_ALPHAPIXELS) {
					internalFormat = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
					format = VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
				} else {
					internalFormat = GL_COMPRESSED_RGB_S3TC_DXT1_EXT;
					format = VK_FORMAT_BC1_RGB_UNORM_BLOCK;
				}

				break;
			case DDS_MAKEFOURCC('D', 'X', 'T', '3'):
				internalFormat = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
				format = VK_FORMAT_BC2_UNORM_BLOCK;
				break;
			case DDS_MAKEFOURCC('D', 'X', 'T', '5'):
				internalFormat = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
				format = VK_FORMAT_BC3_UNORM_BLOCK;
				break;
			case DDS_MAKEFOURCC('R', 'X', 'G', 'B'):
				internalFormat = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
				format = VK_FORMAT_BC3_UNORM_BLOCK;
				break;
			default:
				common->Warning("Invalid compressed internal format\n");
				return;
		}
	}
#if 1
	else if ((header->ddspf.dwFlags & DDSF_RGBA) && header->ddspf.dwRGBBitCount == 32) {
		//externalFormat = GL_BGRA_EXT;
		internalFormat = GL_RGBA8;
		format = VK_FORMAT_B8G8R8A8_UNORM;
	} else if ((header->ddspf.dwFlags & DDSF_RGB) && header->ddspf.dwRGBBitCount == 32) {
		//externalFormat = GL_BGRA_EXT;
		internalFormat = GL_RGBA8;
		format = VK_FORMAT_B8G8R8A8_UNORM;
	} else if ((header->ddspf.dwFlags & DDSF_RGB) && header->ddspf.dwRGBBitCount == 24) {
		if (header->ddspf.dwFlags & DDSF_ID_INDEXCOLOR) {
			common->Warning("Not support color index format\n");
			//externalFormat = GL_COLOR_INDEX;
			//internalFormat = GL_COLOR_INDEX8_EXT;
			return;
		} else {
			//externalFormat = GL_BGR_EXT;
			internalFormat = GL_RGB8;
			format = VK_FORMAT_R8G8B8_UNORM;
			//return;
		}
	} else if (header->ddspf.dwRGBBitCount == 8) {
		//externalFormat = GL_ALPHA;
		internalFormat = GL_ALPHA8;
		format = VK_FORMAT_A8_UNORM_KHR;
	}
#endif
	else {
		common->Warning("Invalid uncompressed internal format\n");
		return;
	}

	type = TT_2D;			// FIXME: we may want to support pre-compressed cube maps in the future

	int numMipmaps = 1;

	if (header->dwFlags & DDSF_MIPMAPCOUNT) {
		numMipmaps = header->dwMipMapCount;
	}

	int uw = uploadWidth;
	int uh = uploadHeight;

	// We may skip some mip maps if we are downsizing
	int skipMip = 0;
	GetDownsize(uploadWidth, uploadHeight);

	byte *imagedata = data + sizeof(ddsFileHeader_t) + 4;
	int baseWidth = -1;
	int baseHeight = -1;

	imageMipmap_t imgData;

	for (int i = 0 ; i < numMipmaps; i++) {
		int size = 0;

		if (format != VK_FORMAT_UNDEFINED) {
			size = ((uw + 3) / 4) * ((uh + 3) / 4) *
			       (internalFormat <= GL_COMPRESSED_RGBA_S3TC_DXT1_EXT ? 8 : 16);
		} else {
			size = uw * uh * (header->ddspf.dwRGBBitCount / 8);
		}

		if (uw > uploadWidth || uh > uploadHeight) {
			skipMip++;
		} else {
			if (format != VK_FORMAT_UNDEFINED) {
				if(baseWidth < 0)
					baseWidth = uw;
				if(baseHeight < 0)
					baseHeight = uh;
				//qglCompressedTexImage2D(GL_TEXTURE_2D, i - skipMip, internalFormat, uw, uh, 0, size, imagedata);
				imgData.AppendCompressedLevel(uw, uh, imagedata, size);
			}
#if 1
			else {
				//qglTexImage2D(GL_TEXTURE_2D, i - skipMip, internalFormat, uw, uh, 0, externalFormat, GL_UNSIGNED_BYTE, imagedata);
				//imgData.AppendLevel(uw, uh, imagedata);
				imgData.AppendCompressedLevel(uw, uh, imagedata, size);
			}
#endif
		}

		imagedata += size;
		uw /= 2;
		uh /= 2;

		if (uw < 1) {
			uw = 1;
		}

		if (uh < 1) {
			uh = 1;
		}
	}

	if(baseWidth <= 0 || baseHeight <= 0)
	{
		common->Warning("Invalid compressed texture size\n");
		return;
	}

	// generate the texture number
	texnum = VK_AllocImage(&vk_image);

	Bind();

	VK_CreateImage(vk_image, baseWidth, baseHeight, format, false, 1, imgData.NumLevels(), IU_SAMPLER, 0, false);
	SetDebugInfo_VK(false);
	R_VK_AllocImageBuffer(vk_image, imgData.DataSize(), imgData.DataPtr(), imgData.LodPtr(), imgData.NumLevels());

	SetImageFilterAndRepeat_VK();
}

static bool R_VK_ETC_myglTexImage2D(const imageMipmap_t &imgData, int icType, int scaled_width, int scaled_height, VKImage_t *vk_image)
{
	int skipMip = imgData.SkipMipmaps(scaled_width, scaled_height);

	if (skipMip >= imgData.NumLevels())
		return false;

	const byte *imagedataBasePtr = imgData.GetData(skipMip);

	VkFormat internalFormat = VK_FORMAT_UNDEFINED;

	switch (icType) {
		case IC_RGBA4444:
			internalFormat = VK_FORMAT_R4G4B4A4_UNORM_PACK16;
			break;
		case IC_ETC1:
			internalFormat = VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;
			break;
#ifdef _COMPRESSION_IMAGE_ETC2
		case IC_ETC2_RGBA8:
			internalFormat = VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK;
			break;
#endif
		default:
			Sys_Error("Invalid ETC precompressed format\n");
			return false;
	}

	int numMipmaps = imgData.NumLevels() - skipMip;
	int imagedataSize = imgData.RemainDataSize(skipMip);

	VK_CreateImage(vk_image, imgData.Width(skipMip), imgData.Height(skipMip), internalFormat, false, 1, numMipmaps, IU_SAMPLER, 0, false);

	R_VK_AllocImageBuffer(vk_image, imagedataSize, imagedataBasePtr, imgData.LodPtr() + skipMip, numMipmaps);

	return true;
}

static bool R_VK_ETC_myglTexImage2DCube(const imageMipmap_t &imgData, int icType, int scaled_width, int scaled_height, VKImage_t *vk_image)
{
	int skipMip = imgData.SkipMipmaps(scaled_width, scaled_height);

	if (skipMip >= imgData.NumLevels())
		return false;

	const byte *imagedataBasePtr = imgData.GetData(skipMip);

	VkFormat internalFormat = VK_FORMAT_UNDEFINED;

	switch (icType) {
		case IC_RGBA4444:
			internalFormat = VK_FORMAT_R4G4B4A4_UNORM_PACK16;
			break;
		case IC_ETC1:
			internalFormat = VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;
			break;
#ifdef _COMPRESSION_IMAGE_ETC2
		case IC_ETC2_RGBA8:
			internalFormat = VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK;
			break;
#endif
		default:
			Sys_Error("Invalid ETC precompressed format\n");
			return false;
	}

	int numMipmaps = imgData.NumLevels() - skipMip;
	int imagedataSize = imgData.RemainDataSize(skipMip);

	VK_CreateImage(vk_image, imgData.Width(skipMip), imgData.Height(skipMip), internalFormat, true, 1, numMipmaps, IU_SAMPLER, 0, false);

	R_VK_AllocImageBuffer(vk_image, imagedataSize, imagedataBasePtr, imgData.LodPtr() + skipMip, numMipmaps);

	return true;
}

static bool R_VK_ETC_uploadetc(const char *filename, int uploadWidth, int uploadHeight, VKImage_t *vk_image)
{
	byte *data = R_ETC_CheckPrecompressedImage(filename);
	if (!data)
		return false;

	ddsFileHeader_t	*header = (ddsFileHeader_t *)(data + 4);

	VkFormat internalFormat = VK_FORMAT_UNDEFINED;

	int fullWidth = header->dwWidth;
	int fullHeight = header->dwHeight;

	int icType;

	switch (header->ddspf.dwFourCC) {
		case DDS_FOURCC_RGBA4444:
			internalFormat = VK_FORMAT_R4G4B4A4_UNORM_PACK16;
			icType = IC_RGBA4444;
			break;
		case DDS_FOURCC_ETC1:
			internalFormat = VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;
			icType = IC_ETC1;
			break;
#ifdef _COMPRESSION_IMAGE_ETC2
		case DDS_FOURCC_ETC2:
			internalFormat = VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK;
			icType = IC_ETC2_RGBA8;
			break;
#endif
		default:
			Sys_Error("Invalid ETC precompressed format\n");
			return false;
	}

	int numMipmaps = 1;

	if (header->dwFlags & DDSF_MIPMAPCOUNT) {
		numMipmaps = header->dwMipMapCount;
	}

	int uw = fullWidth;
	int uh = fullHeight;

	// We may skip some mip maps if we are downsizing
	int skipMip = 0;

	byte *imagedata = data + sizeof(ddsFileHeader_t) + 4;
	int imagedataSize = 0;
	byte *imagedataBasePtr = NULL;
	imageMipmap_t levels;

	for (int i = 0 ; i < numMipmaps; i++) {
		int size = R_ETC_GetPrecompressedImageSize(icType, uw, uh);

		if (uw > uploadWidth || uh > uploadHeight) {
			skipMip++;
		} else {
			imagedataSize += size;
			if (!imagedataBasePtr)
				imagedataBasePtr = imagedata;
			levels.AppendEmptyLevel(uw, uh);
		}

		if (size <= 0)
		{
			R_StaticFree(data);
			return false;
		}

		imagedata += size;
		uw /= 2;
		uh /= 2;

		if (uw < 1) {
			uw = 1;
		}

		if (uh < 1) {
			uh = 1;
		}
	}

	if (!imagedataBasePtr)
	{
		R_StaticFree(data);
		return false;
	}

	VK_CreateImage(vk_image, levels.Width(0), levels.Height(0), internalFormat, false, 1, levels.NumLevels(), IU_SAMPLER, 0, false);

	R_VK_AllocImageBuffer(vk_image, imagedataSize, imagedataBasePtr, levels.LodPtr(), levels.NumLevels());

	R_StaticFree(data);

	return true;
}

static bool R_VK_ETC_uploadetc_cube(const char *filename, int uploadWidth, VKImage_t *vk_image)
{
	byte *data = R_ETC_CheckPrecompressedImage(filename);
	if (!data)
		return false;

	ddsFileHeader_t	*header = (ddsFileHeader_t *)(data + 4);

	if ((header->dwCaps1 & DDSF_COMPLEX) == 0 || (header->dwCaps2 & DDSF_CUBEMAP) == 0 || (header->dwCaps2 & (DDSF_CUBEMAP_POSITIVEX | DDSF_CUBEMAP_NEGATIVEX | DDSF_CUBEMAP_POSITIVEY | DDSF_CUBEMAP_NEGATIVEY | DDSF_CUBEMAP_POSITIVEZ | DDSF_CUBEMAP_NEGATIVEZ)) == 0) {
		common->Warning("R_ETC_CheckPrecompressedCubeImage( %s ): not cube map image", filename);
		R_StaticFree(data);
		return NULL;
	}

	if (header->dwWidth != header->dwHeight) {
		common->Warning("R_ETC_CheckPrecompressedCubeImage( %s ): width(%d) != height(%d)", filename, header->dwWidth, header->dwHeight);
		R_StaticFree(data);
		return NULL;
	}

	VkFormat internalFormat = VK_FORMAT_UNDEFINED;

	int fullWidth = header->dwWidth;

	int icType;

	switch (header->ddspf.dwFourCC) {
		case DDS_FOURCC_RGBA4444:
			internalFormat = VK_FORMAT_R4G4B4A4_UNORM_PACK16;
			icType = IC_RGBA4444;
			break;
		case DDS_FOURCC_ETC1:
			internalFormat = VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;
			icType = IC_ETC1;
			break;
#ifdef _COMPRESSION_IMAGE_ETC2
		case DDS_FOURCC_ETC2:
			internalFormat = VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK;
			icType = IC_ETC2_RGBA8;
			break;
#endif
		default:
			Sys_Error("Invalid ETC precompressed format\n");
			return false;
	}

	int numMipmaps = 1;

	if (header->dwFlags & DDSF_MIPMAPCOUNT) {
		numMipmaps = header->dwMipMapCount;
	}

	int uw = fullWidth;

	// We may skip some mip maps if we are downsizing
	int skipMip = 0;

	byte *imagedata = data + sizeof(ddsFileHeader_t) + 4;
	int imagedataSize = 0;
	byte *imagedataBasePtr = NULL;
	imageMipmap_t levels;

	for (int i = 0 ; i < numMipmaps; i++) {
		int size = 0;

		if (uw > uploadWidth) {
			skipMip++;
			size = R_ETC_GetPrecompressedImageSize(icType, uw, uw) * 6;
		} else {
			imagedataSize += size;
			if (!imagedataBasePtr)
				imagedataBasePtr = imagedata;
			levels.AppendEmptyLevel(uw, uw);
		}

		if (size <= 0)
		{
			R_StaticFree(data);
			return false;
		}

		imagedata += size;
		uw /= 2;

		if (uw < 1) {
			uw = 1;
		}
	}

	VK_CreateImage(vk_image, levels.Width(0), levels.Height(0), internalFormat, true, 1, levels.NumLevels(), IU_SAMPLER, 0, false);

	R_VK_AllocImageBuffer(vk_image, imagedataSize, imagedataBasePtr, levels.LodPtr(), levels.NumLevels());

	R_StaticFree(data);

	return true;
}


bool idImage::GenerateImageETC_VK(const byte *pic, int width, int height,
                      textureFilter_t filterParm, bool allowDownSizeParm,
                      textureRepeat_t repeatParm, textureDepth_t depthParm)
{
    if(!R_ETC_AllowPrecompressedImage(this, depthParm))
        return false;

	int	scaled_width = MakePowerOfTwo(width);
	int scaled_height = MakePowerOfTwo(height);
	if (scaled_width != width || scaled_height != height) {
		common->Error("R_CreateImage: not a power of 2 image");
	}

	PurgeImage();

	filter = filterParm;
	allowDownSize = allowDownSizeParm;
	repeat = repeatParm;
	depth = depthParm;

	if (!glConfig.isInitialized) {
		return false;
	}

	GetDownsize(scaled_width, scaled_height);

	// select proper internal format before we resample
	internalFormat = GL_RGBA;

	int uw = width;
	int uh = height;

	if ((scaled_width == uw) && (scaled_height == uh)) {
	} else {
		uw >>= 1;
		uh >>= 1;

		if (uw < 1) {
			uw = 1;
		}

		if (uh < 1) {
			uh = 1;
		}

		while (uw > scaled_width || uh > scaled_height) {
			uw >>= 1;
			uh >>= 1;

			if (uw < 1) {
				uw = 1;
			}

			if (uh < 1) {
				uh = 1;
			}
		}

		// one might have shrunk down below the target size
		scaled_width = uw;
		scaled_height = uh;
	}

	uploadHeight = scaled_height;
	uploadWidth = scaled_width;
#ifdef _SPLASHDAMAGE
	sourceWidth = scaled_width;
	sourceHeight = scaled_height;
#endif
	type = TT_2D;

	char filename[MAX_IMAGE_NAME];
	ImageProgramStringToCompressedFileName(imgName, filename);
	idStr etcCompressionFileName = R_ETC_GeneratePrecompressionFileName(filename);

	VKImage_t tempImage;
	VKZERO(tempImage);

	if(!R_VK_ETC_uploadetc(etcCompressionFileName, scaled_width, scaled_height, &tempImage))
	{
		imageMipmap_t imgData;
		int icType = R_ETC_GenerateImageMipmapData(imgData, pic, width, height, filterParm, allowDownSizeParm, repeatParm, depthParm);

		// create and upload the mip map levels, which we do in all cases, even if we don't think they are needed
		if (R_VK_ETC_myglTexImage2D(imgData, icType, scaled_width, scaled_height, &tempImage))
			R_ETC_WritePrecompressedImage(etcCompressionFileName, icType, false, imgData);
	}

	if (VK_NULL_HANDLE != tempImage.image)
	{
		// generate the texture number
		texnum = VK_AllocImage(&vk_image);
		*vk_image = tempImage;

		Bind();

		SetImageFilterAndRepeat_VK();

		SetDebugInfo_VK(false);
		VkSampler sampler = R_VK_GetSampler(filter, repeat, false, vk_image->mipLevels - 1);
		vk_image->sampler = sampler;

		return true;
	}
	else
		return false;
}


bool idImage::GenerateCubeImageETC_VK(const byte *pic[6], int size,
                                textureFilter_t filterParm, bool allowDownSizeParm,
                                textureDepth_t depthParm)
{
	int			scaled_width, scaled_height;
	int			width, height;

	if(!R_ETC_AllowPrecompressedImage(this, depthParm))
		return false;

	PurgeImage();

	filter = filterParm;
	allowDownSize = allowDownSizeParm;
	depth = depthParm;

	type = TT_CUBIC;

	// if we don't have a rendering context, just return after we
	// have filled in the parms.  We must have the values set, or
	// an image match from a shader before OpenGL starts would miss
	// the generated texture
	if (!glConfig.isInitialized) {
		return false;
	}

	width = height = size;
#ifdef _SPLASHDAMAGE
	sourceWidth = width;
	sourceHeight = height;
#endif

	// select proper internal format before we resample
	internalFormat = SelectInternalFormat(pic, 6, width, height, depth);

	// don't bother with downsample for now
	scaled_width = width;
	scaled_height = height;

	uploadHeight = scaled_height;
	uploadWidth = scaled_width;

	char filename[MAX_IMAGE_NAME];
	ImageProgramStringToCompressedFileName(imgName, filename);
	idStr etcCompressionFileName = R_ETC_GeneratePrecompressionFileName(filename);

	VKImage_t tempImage;
	VKZERO(tempImage);

	if(!R_VK_ETC_uploadetc_cube(etcCompressionFileName, scaled_width, &tempImage))
	{
		imageMipmap_t imgData;
		int icType = R_ETC_GenerateCubeImageMipmapData(imgData, pic, width, filterParm, allowDownSizeParm, depthParm);

		// create and upload the mip map levels, which we do in all cases, even if we don't think they are needed
		if (R_VK_ETC_myglTexImage2DCube(imgData, icType, scaled_width, scaled_height, &tempImage))
			R_ETC_WritePrecompressedImage(etcCompressionFileName, icType, true, imgData);
	}

	if (VK_NULL_HANDLE != tempImage.image)
	{
		// generate the texture number
		texnum = VK_AllocImage(&vk_image);
		*vk_image = tempImage;

		Bind();

		SetDebugInfo_VK(false);
		// no other clamp mode makes sense
		// set the minimize / maximize filtering
		VkSampler sampler = R_VK_GetSampler(filter, TR_REPEAT, false, vk_image->mipLevels - 1);
		vk_image->sampler = sampler;

		return true;
	}
	else
		return false;
}
