#ifndef _IMAGE_LOAD_COMPRESSION_H
#define _IMAGE_LOAD_COMPRESSION_H


#define IMG_NAME_ALLOW_CACHE(cachefname) ((cachefname) && (cachefname)[0] && (cachefname)[0] != '_')
#define IMG_NAME_NOT_ALLOW_CACHE(cachefname) (!(cachefname) || !(cachefname)[0] || (cachefname)[0] == '_')

enum {
    IC_ETC1 = 1,
    IC_RGBA4444 = 2,
#ifdef _COMPRESSION_IMAGE_ETC2
    IC_ETC2_RGBA8 = 3,
#endif
};

#define DDS_FOURCC_ETC1 DDS_MAKEFOURCC('E', 'T', 'C', '1')
#define DDS_FOURCC_RGBA4444 DDS_MAKEFOURCC('R', '4', 'A', '4')
#ifdef _COMPRESSION_IMAGE_ETC2
#define DDS_FOURCC_ETC2 DDS_MAKEFOURCC('E', 'T', 'C', '2')
#endif

#define R_ETC_AllowPrecompressedFile etcavail
#define R_ETC_ImageWithoutAlpha isopaque
#define R_ETC_UploadPrecompressedCubeImage uploadetc_cube
#define R_ETC_UploadPrecompressedImage uploadetc
#define R_ETC_CompressedTexImage2D myglTexImage2D
#define R_ETC_CompressedTexImage2DCube myglTexImage2DCube

idStr R_ETC_GeneratePrecompressionFileName(const char *name);
bool R_ETC_AllowPrecompressedImage(const idImage *image, textureDepth_t depthParm);
byte * R_ETC_CheckPrecompressedImage(const char *filename);
int R_ETC_GetPrecompressedImageSize(int format, int width, int height);
int R_ETC_GenerateImageMipmapData(imageMipmap_t &imgData, const byte *pic, int width, int height, textureFilter_t filter, bool allowDownSize, textureRepeat_t repeat, textureDepth_t depth);
bool R_ETC_WritePrecompressedImage(const char *filename, int altInternalFormat, bool cubemap, const imageMipmap_t &imgData);
int R_ETC_GenerateCubeImageMipmapData(imageMipmap_t &imgData, const byte *pic[6], int size, textureFilter_t filter, bool allowDownSize, textureDepth_t depth);

#endif // _IMAGE_LOAD_COMPRESSION_H