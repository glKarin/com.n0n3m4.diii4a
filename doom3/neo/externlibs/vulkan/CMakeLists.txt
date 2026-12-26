cmake_minimum_required(VERSION 2.8.12...3.22)

# build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release")
endif()

set(BUILD_SHARED_LIBS FALSE)

if(SPIRV_OPTIMIZER)
add_subdirectory(SPIRV-Headers)
add_subdirectory(SPIRV-Tools)
else()
set(GLSLANG_FORCE_DISABLE_OPT TRUE)
endif()

add_subdirectory(vma)
add_subdirectory(glslang)

if(GLSLANG_SPIRV_PARSER STREQUAL "cross")
add_subdirectory(SPIRV-Cross)
else()
add_subdirectory(SPIRV-Reflect)
endif()
