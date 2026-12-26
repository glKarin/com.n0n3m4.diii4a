cmake_minimum_required(VERSION 2.8.12...3.22)

project(vk_glsl)

SET(GLSLANG_TARGET_PREFIX "idtech4_")

SET(VULKAN_LIBS_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../externlibs/vulkan)

set(GLSLANG_SPIRV_PARSER "reflect")
add_subdirectory(${VULKAN_LIBS_PATH} externlibs/vulkan)

# Request C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(idtech4_vkglsl STATIC vk_glsl.cpp)

if(GLSLANG_SPIRV_PARSER STREQUAL "cross")
	set(GLSLANG_SPIRV_PARSER_LIB "spirv-cross-core")
	set(GLSLANG_SPIRV_PARSER_DEF "2")
else()
	set(GLSLANG_SPIRV_PARSER_LIB "spirv-reflect-static")
	set(GLSLANG_SPIRV_PARSER_DEF "1")
endif()

set(VKGLSL_DEF "_SPIRV_PARSER=${GLSLANG_SPIRV_PARSER_DEF}")
if(SPIRV_OPTIMIZER)
    message(STATUS "Build SPIRV optimizer support")
    set(VKGLSL_DEF "${VKGLSL_DEF};_SPIRV_OPTIMIZER")
endif()

target_link_libraries(idtech4_vkglsl "${GLSLANG_TARGET_PREFIX}glslang" "${GLSLANG_TARGET_PREFIX}SPIRV" "${GLSLANG_TARGET_PREFIX}${GLSLANG_SPIRV_PARSER_LIB}")
set_target_properties(idtech4_vkglsl PROPERTIES COMPILE_DEFINITIONS "${VKGLSL_DEF}")

target_include_directories(idtech4_vkglsl PRIVATE ${VULKAN_LIBS_PATH})



set(VULKAN_DEP_LIBS "idtech4_vkglsl" "idtech4_vma" PARENT_SCOPE)
