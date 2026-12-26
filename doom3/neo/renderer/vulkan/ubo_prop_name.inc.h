#if !defined(UBO_MAT4) || !defined(UBO_VEC4) || !defined(UBO_FLOAT) || !defined(UBO_VEC2) || !defined(UBO_VEC4_N) || !defined(UBO_MAT4_N)
#error "you must define UBO_MAT4/UBO_VEC4/UBO_FLOAT/UBO_VEC2/UBO_VEC4_N/UBO_MAT4_N before including this file"
#endif

UBO_VEC4(lightOrigin, u_lightOrigin)
UBO_VEC4(viewOrigin, u_viewOrigin)
UBO_VEC4(lightProjectionS, u_lightProjectionS)
UBO_VEC4(lightProjectionT, u_lightProjectionT)
UBO_VEC4(lightProjectionQ, u_lightProjectionQ)
UBO_VEC4(lightFalloff, u_lightFalloff)
UBO_VEC4(bumpMatrixS, u_bumpMatrixS)
UBO_VEC4(bumpMatrixT, u_bumpMatrixT)
UBO_VEC4(diffuseMatrixS, u_diffuseMatrixS)
UBO_VEC4(diffuseMatrixT, u_diffuseMatrixT)
UBO_VEC4(specularMatrixS, u_specularMatrixS)
UBO_VEC4(specularMatrixT, u_specularMatrixT)
UBO_FLOAT(colorModulate, u_colorModulate)
UBO_FLOAT(colorAdd, u_colorAdd)
UBO_VEC4(diffuseColor, u_diffuseColor)
UBO_VEC4(specularColor, u_specularColor)
UBO_VEC4(glColor, u_glColor)
UBO_FLOAT(alphaTest, u_alphaTest)
UBO_VEC4(specularExponent, u_specularExponent)

//UBO_VEC4(eyeOrigin, u_eyeOrigin) // TODO
//UBO_VEC4(localEyeOrigin, u_localEyeOrigin) // TODO
UBO_VEC4(nonPowerOfTwo, u_nonPowerOfTwo)
UBO_VEC4(windowCoords, u_windowCoords)

UBO_MAT4(modelViewProjectionMatrix, u_modelViewProjectionMatrix)

UBO_MAT4(modelMatrix, u_modelMatrix)
UBO_MAT4(textureMatrix, u_textureMatrix)
	//k: add modelView matrix uniform
UBO_MAT4(modelViewMatrix, u_modelViewMatrix)
UBO_MAT4(projectionMatrix, u_projectionMatrix)
	//k: add clip plane uniform
UBO_VEC4(clipPlane, u_clipPlane)
	//k: add fog matrix uniform
UBO_MAT4(fogMatrix, u_fogMatrix)
	//k: add fog color uniform
UBO_VEC4(fogColor, u_fogColor)
	//k: add texgen S T Q uniform
UBO_VEC4(texgenS, u_texgenS)
UBO_VEC4(texgenT, u_texgenT)
UBO_VEC4(texgenQ, u_texgenQ)


for (int i = 0; i < MAX_VERTEX_PARMS; i++) {
	UBO_VEC4_N(vertexParm, u_vertexParm, i)
}

#if defined(_GLSL_PROGRAM) || defined(_RAVEN) || defined(_HUMANHEAD) //karin: fragment shader parms //karin: fragment shader parms
for (int i = 0; i < MAX_FRAGMENT_PARMS; i++) {
	UBO_VEC4_N(fragmentParm, u_fragmentParm, i)
}
#endif

for (int i = 0; i < MAX_UNIFORM_PARMS; i++) {
	UBO_VEC4_N(uniformParm, u_uniformParm, i)
}

for (int i = 0; i < MAX_MEGATEXTURE_PARMS; i++) {
	UBO_VEC4_N(megaTextureLevel, u_megaTextureLevel, i)
}



#ifdef _SHADOW_MAPPING
UBO_MAT4_N(shadowMVPMatrix, shadowMVPMatrix, 6)
UBO_VEC4(globalLightOrigin, globalLightOrigin)
#endif



#ifdef _RAVEN
	UBO_VEC2(textureScale, textureScale);
	UBO_VEC2(textureHalfScale, textureHalfScale);
	UBO_VEC4(backgroundColor, backgroundColor);
	UBO_VEC4(EyeVector, EyeVector);
	UBO_FLOAT(scrollX, scrollX);
	UBO_FLOAT(scrollY, scrollX);
	UBO_FLOAT(sizeX, sizeX);
	UBO_FLOAT(sizeY, sizeY);
	UBO_FLOAT(texCoordSize, texCoordSize);
#endif


#undef UBO_MAT4
#undef UBO_VEC4
#undef UBO_FLOAT
#undef UBO_VEC2
#undef UBO_VEC4_N
#undef UBO_MAT4_N

