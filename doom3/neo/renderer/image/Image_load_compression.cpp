//Code from raspberrypi q3

#include "Image_load_compression.h"

#include "../etc/etc.h"

#if 1
#if !defined(_MSC_VER)
//#define IC_PRINT(fmt, args...) { printf(fmt, ##args); }
#define IC_PRINT(fmt, args...)
#define IC_ERROR(fmt, args...) { printf(fmt, ##args); }
#else
//#define IC_PRINT(fmt, ...) { printf(fmt, __VA_ARGS__); }
#define IC_PRINT(fmt, ...)
#define IC_ERROR(fmt, ...) { printf(fmt, __VA_ARGS__); }
#endif
#else
#define IC_PRINT(x)
#define IC_ERROR(x)
#endif

#define IMG_NAME_ALLOW_CACHE(cachefname) ((cachefname) && (cachefname)[0] && (cachefname)[0] != '_')
#define IMG_NAME_NOT_ALLOW_CACHE(cachefname) (!(cachefname) || !(cachefname)[0] || (cachefname)[0] == '_')

#define IMAGE_COMPRESSION_MAGIC ((unsigned int)('i' << 24 | 'd' << 16 | 't' << 8 | 't'))
#define IMAGE_COMPRESSION_VERSION ((unsigned int)(0x00010001))

ID_INLINE static unsigned int etc1_data_size(unsigned int width, unsigned int height) {
    return (((width + 3) & ~3) * ((height + 3) & ~3)) >> 1;
}

ID_INLINE static unsigned int rgba4444_data_size(unsigned int width, unsigned int height) {
    return width * height * 2;
}

ID_INLINE static bool isopaque(GLint width, GLint height, const GLvoid *pixels) {
    unsigned char const *cpixels = (unsigned char const *) pixels;
    int i;
    for (i = 0; i < width * height; i++) {
        if (cpixels[i * 4 + 3] != 0xff)
            return false;
    }
    return true;
}

ID_INLINE static int etcavail(const char *cachefname) {
	return (
		   r_useETC1Cache.GetBool()
		   && r_useETC1.GetBool()
		   && IMG_NAME_ALLOW_CACHE(cachefname)
		   // && (fileSystem->ReadFile(cachefname, NULL, NULL) != -1
		);
}

#ifdef _COMPRESSION_IMAGE_ETC2
ID_INLINE static unsigned short CalcExtendedDimension(unsigned short a_ushOriginalDimension)
{
    return (unsigned short)((a_ushOriginalDimension + 3) & ~3);
}

ID_INLINE static unsigned int etc2_data_size(unsigned int width, unsigned int height) {
#ifdef USE_RG_ETC2
    return etc2_data_size_rgba(width, height);
#else
    return (CalcExtendedDimension(width) >> 2) * (CalcExtendedDimension(height) >> 2) * 16/*Block4x4EncodingBits::GetBytesPerBlock(Format::RGBA8)*/;
#endif
}

ID_INLINE static bool R_IsKeepSize(int w)
{
    return w == CalcExtendedDimension(w);
}

ID_INLINE static bool R_IsETC2Supported()
{
    return USING_GLES3
#ifdef _VULKAN
		|| USING_VULKAN
#endif
	;
}

ID_INLINE static bool R_IsETC2Enabled()
{
    return R_IsETC2Supported() && r_useETC2.GetBool();
}
#endif

bool R_ETC_AllowPrecompressedImage(const idImage *image, textureDepth_t depthParm)
{
	if(!r_useETC1.GetBool() || (!image->imgName.IsEmpty() && image->imgName[0] == '_'))
		return false;
	//if (depthParm == TD_BUMP) return false;
	//if (depthParm == TD_SPECULAR) return false;
	return true;
}

idStr R_ETC_GeneratePrecompressionFileName(const char *name)
{
	idStr str(name);
	str.StripFileExtension();
	str.Append("_etc");
	str.SetFileExtension(".dds");
	return str;
}

int R_ETC_GetPrecompressedImageSize(int format, int width, int height)
{
	switch(format)
	{
		case IC_RGBA4444:
			return rgba4444_data_size(width, height);
		case IC_ETC1:
			return etc1_data_size(width, height);
#ifdef _COMPRESSION_IMAGE_ETC2
		case IC_ETC2_RGBA8:
			return etc2_data_size(width, height);
#endif
		default:
			Sys_Error("R_ETC_GetPrecompressedImageSize: unknown format %d\n", format);
			return 0;
	}
}

static int myglTexImage2D(int icType, GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *data) {
	int length = R_ETC_GetPrecompressedImageSize(icType, width, height);

	if (icType == IC_ETC1) {
		qglCompressedTexImage2D(target, level, GL_ETC1_RGB8_OES, width, height, 0, length, data);
		GL_CheckErrors();
	} else if (icType == IC_RGBA4444) {
#ifdef _COMPRESSION_IMAGE_ETC2
		if(R_IsETC2Enabled())
		{
			return 0;
		}
		else
		{
#endif
			qglTexImage2D(target, level, internalformat, width, height, border, format, GL_UNSIGNED_SHORT_4_4_4_4, data);
		GL_CheckErrors();
#ifdef _COMPRESSION_IMAGE_ETC2
		}
#endif
#ifdef _COMPRESSION_IMAGE_ETC2
	} else if (icType == IC_ETC2_RGBA8) {
		if(R_IsETC2Enabled())
		{
			qglCompressedTexImage2D(target, level, GL_COMPRESSED_RGBA8_ETC2_EAC, width, height, 0, length, data);
		}
		else
		{
			return 0;
		}
#endif
	} else {
		return 0;
	}

    return length;
}

static int myglTexImage2DCube(int icType, GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *data) {
	int length = 0;

	for (int i = 0; i < 6; i++)
	{
		int len = myglTexImage2D(icType, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, level, internalformat, width, height, border, format, type, data);
		if (len <= 0)
			return 0;
		length += len;
	}

	return length;
}

static int R_ETC_GetPrecompressedImageType(GLint width, GLint height, const GLvoid *pixels) {
	bool opaque = isopaque(width, height, pixels);
#ifdef _COMPRESSION_IMAGE_ETC2
    bool useETC2 = !opaque && R_IsETC2Enabled()/* && target == GL_TEXTURE_2D && R_IsKeepSize(width) && R_IsKeepSize(height)*/;
	if(useETC2)
		return IC_ETC2_RGBA8;
#endif
	return opaque ? IC_ETC1 : IC_RGBA4444;
}

static int R_ETC_GetPrecompressedCubeImageType(GLint width, const GLvoid *pixels[]) {
	bool opaque = true;

	for(int i = 0; i < 6; i++)
	{
		if(!isopaque(width, width, pixels[i]))
		{
			opaque = false;
			break;
		}
	}
#ifdef _COMPRESSION_IMAGE_ETC2
    bool useETC2 = !opaque && R_IsETC2Enabled()/* && target == GL_TEXTURE_2D && R_IsKeepSize(width) && R_IsKeepSize(height)*/;
	if(useETC2)
		return IC_ETC2_RGBA8;
#endif
	return opaque ? IC_ETC1 : IC_RGBA4444;
}

static byte * rgba4444_convert_tex_image(const byte *cpixels, int width, int height, byte *dstData, int *rsize)
{
	unsigned char r, g, b, a;
	if (!dstData)
	{
		int size = rgba4444_data_size(width, height);
		dstData = (byte *)malloc(size);
		if(rsize)
			*rsize = size;
	}

	unsigned short *rgba4444data = (unsigned short *)dstData;

	for (int i = 0; i < width * height; i++) {
		r = cpixels[4 * i] >> 4;
		g = cpixels[4 * i + 1] >> 4;
		b = cpixels[4 * i + 2] >> 4;
		a = cpixels[4 * i + 3] >> 4;
		rgba4444data[i] = r << 12 | g << 8 | b << 4 | a;
	}

	return dstData;
}

static byte * etc1_compress_tex_image(const byte *cpixels, int width, int height, byte *dstData, int *rsize)
{
	if (!dstData)
	{
		int size = etc1_data_size(width, height);
		dstData = (byte *)malloc(size);
		if(rsize)
			*rsize = size;
	}

#ifdef USE_RG_ETC1
	rg_etc1::etc1_encode_image(cpixels, width, height, 4, width*4, dstData);
#else
	etc1_encode_image(cpixels, width, height, 4, width * 4, dstData);
#endif

	return dstData;
}

#ifdef _COMPRESSION_IMAGE_ETC2
static byte * etc2_compress_tex_image(const byte *cpixels, int width, int height, byte *dstData, int *rsize)
{
	static int numPhysicalCpuCores = 1;
	static int numLogicalCpuCores = 1;
	static int numCpuPackages = 1;
	static bool getCPUInfo = false;

    unsigned char *paucEncodingBits;
    unsigned int uiEncodingBitsBytes;
    unsigned int uiExtendedWidth;
    unsigned int uiExtendedHeight;

	if(!getCPUInfo)
	{
		Sys_CPUCount( numLogicalCpuCores, numPhysicalCpuCores, numCpuPackages );
		getCPUInfo = true;
	}

#ifdef USE_RG_ETC2
	int rsize;
	paucEncodingBits = etc2_encode_image_rgba((const unsigned char*)pixels, width, height, &rsize);
	uiEncodingBitsBytes = rsize;
	uiExtendedWidth = width;
	uiExtendedHeight = height;
#elif defined(USE_ID_ETC2)
	idEtcEncoder encoder;
	uiEncodingBitsBytes = etc2_data_size(width, height);
	paucEncodingBits = (unsigned char*)malloc(uiEncodingBitsBytes);
	encoder.CompressImageETC2_RGBA8((const unsigned char*)pixels, paucEncodingBits, width, height);
	uiExtendedWidth = width;
	uiExtendedHeight = height;
#else
	EncodeC((unsigned char *)cpixels,
				width, height,
				4, // static_cast<int>(Etc::Image::Format::RGBA8),
				0, // Etc::ErrorMetric::RGBA,
				0, // fEffort,
				numPhysicalCpuCores * numCpuPackages,
				numLogicalCpuCores * numCpuPackages,
				&paucEncodingBits, &uiEncodingBitsBytes,
				&uiExtendedWidth, &uiExtendedHeight);
#endif

	if (dstData)
	{
		int size = etc2_data_size(width, height);
		memcpy(dstData, paucEncodingBits, size);
		free(paucEncodingBits);
		return dstData;
	}
	else
	{
		if (rsize)
		{
			int size = etc2_data_size(uiExtendedWidth, uiExtendedHeight);
			*rsize = size;
		}
		return paucEncodingBits;
	}
}
#endif

static void R_ETC_GeneratePrecompressedImageLevel(imageMipmap_t &imgData, int format, int width, int height, const byte *rgba8Pixels)
{
	int size = R_ETC_GetPrecompressedImageSize(format, width, height);
    byte *dstData = NULL;

	switch(format)
	{
		case IC_RGBA4444:
			dstData = rgba4444_convert_tex_image(rgba8Pixels, width, height, dstData, &size);
			break;
		case IC_ETC1:
			dstData = etc1_compress_tex_image(rgba8Pixels, width, height, dstData, &size);
			break;
#ifdef _COMPRESSION_IMAGE_ETC2
		case IC_ETC2_RGBA8:
			dstData = etc2_compress_tex_image(rgba8Pixels, width, height, dstData, &size);
			break;
#endif
		default:
			Sys_Error("R_ETC_GetPrecompressedImageSize: unknown format %d\n", format);
			return;
	}

	imgData.AppendCompressedLevel(width, height, dstData, size);

	free(dstData);
}

static void R_ETC_GeneratePrecompressedCubeImageLevel(imageMipmap_t &imgData, int format, int width, const byte *rgba8Pixels[6])
{
	int size = R_ETC_GetPrecompressedImageSize(format, width, width);

	imgData.AppendEmptyLevel(width, width);

	for(int i = 0; i < 6; i++)
	{
		byte *dstData = NULL;

		switch(format)
		{
			case IC_RGBA4444:
				dstData = rgba4444_convert_tex_image(rgba8Pixels[i], width, width, dstData, &size);
				break;
			case IC_ETC1:
				dstData = etc1_compress_tex_image(rgba8Pixels[i], width, width, dstData, &size);
				break;
#ifdef _COMPRESSION_IMAGE_ETC2
			case IC_ETC2_RGBA8:
				dstData = etc2_compress_tex_image(rgba8Pixels[i], width, width, dstData, &size);
				break;
#endif
			default:
				Sys_Error("R_ETC_GetPrecompressedImageSize: unknown format %d\n", format);
				return;
		}

		imgData.AppendCompressedCubeLevelData(dstData, size);

		free(dstData);
	}
}

bool R_ETC_WritePrecompressedImage(const char *filename, int altInternalFormat, bool cubemap, const imageMipmap_t &imgData)
{
    if(!r_useETC1Cache.GetBool())
		return false;

	int numLevels = imgData.NumLevels();

	if (numLevels > MAX_TEXTURE_LEVELS) {
		common->Warning("R_ETC_WritePrecompressedImage: level > MAX_TEXTURE_LEVELS for image %s", filename);
		return false;
	}

	int uploadWidth = imgData.Width(0);
	int uploadHeight = imgData.Height(0);

	// We have to use BGRA because DDS is a windows based format

	ddsFileHeader_t header;
	memset(&header, 0, sizeof(header));
	header.dwSize = sizeof(header);
	header.dwFlags = DDSF_CAPS | DDSF_PIXELFORMAT | DDSF_WIDTH | DDSF_HEIGHT;
	header.dwHeight = uploadHeight;
	header.dwWidth = uploadWidth;

	header.dwCaps1 = DDSF_TEXTURE;

	if (numLevels > 1) {
		header.dwMipMapCount = numLevels;
		header.dwFlags |= DDSF_MIPMAPCOUNT;
		header.dwCaps1 |= DDSF_MIPMAP | DDSF_COMPLEX;
	}
	if (cubemap)
	{
		header.dwCaps1 |= DDSF_COMPLEX;
		header.dwCaps2 |= DDSF_CUBEMAP | DDSF_CUBEMAP_POSITIVEX | DDSF_CUBEMAP_NEGATIVEX | DDSF_CUBEMAP_POSITIVEY | DDSF_CUBEMAP_NEGATIVEY | DDSF_CUBEMAP_POSITIVEZ | DDSF_CUBEMAP_NEGATIVEZ;
	}

	header.ddspf.dwSize = sizeof(header.ddspf);

	switch(altInternalFormat)
	{
		case IC_RGBA4444:
			header.dwFlags |= DDSF_PITCH;
			header.ddspf.dwFlags = DDSF_RGB | DDSF_ALPHAPIXELS;
			header.dwPitchOrLinearSize = ((uploadWidth * header.ddspf.dwRGBBitCount + 31) & -32) >> 3; // uploadWidth * 2
			header.ddspf.dwRBitMask = 0xF000;
			header.ddspf.dwGBitMask = 0x0F00;
			header.ddspf.dwBBitMask = 0x00F0;
			header.ddspf.dwABitMask = 0x000F;
			header.ddspf.dwFlags = DDSF_FOURCC;
			header.ddspf.dwFourCC = DDS_FOURCC_RGBA4444; // ???
			break;
		case IC_ETC1:
			header.dwPitchOrLinearSize = etc1_data_size(uploadWidth, uploadHeight);
			header.dwFlags |= DDSF_LINEARSIZE;
			header.ddspf.dwFlags = DDSF_FOURCC;
			header.ddspf.dwFourCC = DDS_FOURCC_ETC1;
			break;
#ifdef _COMPRESSION_IMAGE_ETC2
		case IC_ETC2_RGBA8:
			header.dwPitchOrLinearSize = etc2_data_size(uploadWidth, uploadHeight);
			header.dwFlags |= DDSF_LINEARSIZE;
			header.ddspf.dwFlags = DDSF_FOURCC;
			header.ddspf.dwFourCC = DDS_FOURCC_ETC2;
			break;
#endif
		default:
			Sys_Error("Invalid ETC precompressed format\n");
			return false;
	}

	idFile *f = fileSystem->OpenFileWrite(filename);

	if (f == NULL) {
		common->Warning("Could not open %s trying to write ETC precompressed image", filename);
		return false;
	}

	common->Printf("Writing ETC precompressed image: %s\n", filename);

	f->Write("DDS ", 4);
	f->Write(&header, sizeof(header));

	f->Write(imgData.DataPtr(), imgData.DataSize());

	fileSystem->CloseFile(f);

	return true;
}

byte * R_ETC_CheckPrecompressedImage(const char *filename)
{
	if (!R_ETC_AllowPrecompressedFile(filename))
		return NULL;

	// get the file timestamp
	ID_TIME_T precompTimestamp;
	fileSystem->ReadFile(filename, NULL, &precompTimestamp);

	if (precompTimestamp == FILE_NOT_FOUND_TIMESTAMP) {
		return NULL;
	}

	// open it and just read the header
	idFile *f;

	f = fileSystem->OpenFileRead(filename);

	if (!f) {
		return NULL;
	}

	int	len = f->Length();

	if (len < sizeof(ddsFileHeader_t)) {
		fileSystem->CloseFile(f);
		return NULL;
	}

	byte *data = (byte *)R_StaticAlloc(len);

	f->Read(data, len);

	fileSystem->CloseFile(f);

	unsigned int magic = LittleLong(*(unsigned int *)data); //k: 64long???
	ddsFileHeader_t	*_header = (ddsFileHeader_t *)(data + 4);
	int ddspf_dwFlags = LittleLong(_header->ddspf.dwFlags);

	if (magic != DDS_MAKEFOURCC('D', 'D', 'S', ' ')) {
		common->Warning("R_ETC_CheckPrecompressedImage( %s ): magic != 'DDS '", filename);
		R_StaticFree(data);
		return NULL;
	}

	if (!(ddspf_dwFlags & DDSF_FOURCC))
	{
		R_StaticFree(data);
		return NULL;
	}

	// upload all the levels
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

	return data;
}

static bool uploadetc(const char *filename, int uploadWidth, int uploadHeight)
{
	byte *data = R_ETC_CheckPrecompressedImage(filename);
	if (!data)
		return false;

	ddsFileHeader_t	*header = (ddsFileHeader_t *)(data + 4);

	int internalFormat = 0;

	int fullWidth = header->dwWidth;
	int fullHeight = header->dwHeight;

	int icType;

	switch (header->ddspf.dwFourCC) {
		case DDS_FOURCC_RGBA4444:
			internalFormat = GL_RGBA;
			icType = IC_RGBA4444;
			break;
		case DDS_FOURCC_ETC1:
			internalFormat = GL_ETC1_RGB8_OES;
			icType = IC_ETC1;
			break;
#ifdef _COMPRESSION_IMAGE_ETC2
		case DDS_FOURCC_ETC2:
			internalFormat = GL_COMPRESSED_RGBA8_ETC2_EAC;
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

	for (int i = 0 ; i < numMipmaps; i++) {
		int size = 0;

		if (uw > uploadWidth || uh > uploadHeight) {
			skipMip++;
			size = R_ETC_GetPrecompressedImageSize(icType, uw, uh);
		} else {
			size = myglTexImage2D(icType, GL_TEXTURE_2D, i - skipMip, internalFormat, uw, uh, 0, internalFormat, GL_UNSIGNED_BYTE, imagedata);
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

	R_StaticFree(data);

	return true;
}

static bool uploadetc_cube(const char *filename, int uploadWidth)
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

	int internalFormat = 0;

	int fullWidth = header->dwWidth;

	int icType;

	switch (header->ddspf.dwFourCC) {
		case DDS_FOURCC_RGBA4444:
			internalFormat = GL_RGBA;
			icType = IC_RGBA4444;
			break;
		case DDS_FOURCC_ETC1:
			internalFormat = GL_ETC1_RGB8_OES;
			icType = IC_ETC1;
			break;
#ifdef _COMPRESSION_IMAGE_ETC2
		case DDS_FOURCC_ETC2:
			internalFormat = GL_COMPRESSED_RGBA8_ETC2_EAC;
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

	for (int i = 0 ; i < numMipmaps; i++) {
		int size = 0;

		if (uw > uploadWidth) {
			skipMip++;
			size = R_ETC_GetPrecompressedImageSize(icType, uw, uw) * 6;
		} else {
			size = R_ETC_CompressedTexImage2DCube(icType, GL_TEXTURE_CUBE_MAP_POSITIVE_X, i - skipMip, internalFormat, uw, uw, 0, internalFormat, GL_UNSIGNED_BYTE, imagedata);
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

	R_StaticFree(data);

	return true;
}

int R_ETC_GenerateImageMipmapData(imageMipmap_t &imgData, const byte *pic, int width, int height, textureFilter_t filter, bool allowDownSize, textureRepeat_t repeat, textureDepth_t depth)
{
	bool	preserveBorder;
	byte		*scaledBuffer;
	int			scaled_width, scaled_height;
	byte		*shrunk;

	// if we don't have a rendering context, just return after we
	// have filled in the parms.  We must have the values set, or
	// an image match from a shader before OpenGL starts would miss
	// the generated texture

	// don't let mip mapping smear the texture into the clamped border
	if (repeat == TR_CLAMP_TO_ZERO) {
		preserveBorder = true;
	} else {
		preserveBorder = false;
	}

	// make sure it is a power of 2
	scaled_width = MakePowerOfTwo(width);
	scaled_height = MakePowerOfTwo(height);

	if (scaled_width != width || scaled_height != height) {
		common->Error("R_CreateImage: not a power of 2 image");
	}

	// Optionally modify our width/height based on options/hardware

	// copy or resample data as appropriate for first MIP level
	// we must copy even if unchanged, because the border zeroing
	// would otherwise modify const data
	scaledBuffer = (byte *)R_StaticAlloc(sizeof(unsigned) * scaled_width * scaled_height);
	memcpy(scaledBuffer, pic, width*height*4);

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

	// select proper internal format before we resample
	int format = R_ETC_GetPrecompressedImageType(width, height, scaledBuffer);

	R_ETC_GeneratePrecompressedImageLevel(imgData, format, scaled_width, scaled_height, scaledBuffer);

	// create and upload the mip map levels, which we do in all cases, even if we don't think they are needed
	int		miplevel;

	miplevel = 0;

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

#ifdef _SPLASHDAMAGExxx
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

		R_ETC_GeneratePrecompressedImageLevel(imgData, format, scaled_width, scaled_height, scaledBuffer);
	}

	if (scaledBuffer != 0) {
		R_StaticFree(scaledBuffer);
	}

	return format;
}

int R_ETC_GenerateCubeImageMipmapData(imageMipmap_t &imgData, const byte *pic[6], int size, textureFilter_t filter, bool allowDownSize, textureDepth_t depth)
{
	int			scaled_width, scaled_height;
	int			width, height;
	int			i;

	width = height = size;

	// select proper internal format before we resample
	int format = R_ETC_GetPrecompressedCubeImageType(width, (const GLvoid **)pic);

	// don't bother with downsample for now
	scaled_width = width;
	scaled_height = height;

	// upload the base level
	R_ETC_GeneratePrecompressedCubeImageLevel(imgData, format, scaled_width, pic);

	// create and upload the mip map levels
	int		miplevel;
	byte	*shrunk[6];

	for (i = 0 ; i < 6 ; i++) {
		shrunk[i] = R_MipMap(pic[i], scaled_width, scaled_height, false);
	}

	miplevel = 1;

	while (scaled_width > 1) {
		R_ETC_GeneratePrecompressedCubeImageLevel(imgData, format, scaled_width / 2, (const byte **)shrunk);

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

	return format;
}

//end
