cmake_minimum_required(VERSION 3.16)

project(live2d_cubism_opengl LANGUAGES CXX)

if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.0)
  set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(PROJECT_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR})
set(VENDOR_ROOT_PATH ${PROJECT_ROOT_PATH}/vendor)
set(CORE_PATH ${VENDOR_ROOT_PATH}/Core)
set(FRAMEWORK_PATH ${VENDOR_ROOT_PATH}/Framework)
set(THIRD_PARTY_PATH ${VENDOR_ROOT_PATH}/third_party)
set(GLEW_PATH ${THIRD_PARTY_PATH}/glew)

if(NOT EXISTS ${CORE_PATH}/include/Live2DCubismCore.h)
  message(FATAL_ERROR "Live2D Cubism Core headers were not found under ${CORE_PATH}/include.")
endif()

if(NOT EXISTS ${GLEW_PATH}/build/cmake/CMakeLists.txt)
  message(FATAL_ERROR
    "GLEW is not prepared under ${GLEW_PATH}. Run scripts/prepare_windows.ps1 first."
  )
endif()

find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)
find_package(pybind11 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

if(WIN32)
  option(LIVE2D_CORE_CRT_MD "Use the MD/MDd Cubism Core library variant on Windows" OFF)

  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(LIVE2D_CORE_ARCH x86_64)
  else()
    set(LIVE2D_CORE_ARCH x86)
  endif()

  if(MSVC_VERSION GREATER_EQUAL 1910 AND MSVC_VERSION LESS 1920)
    set(LIVE2D_CORE_COMPILER 141)
  elseif(MSVC_VERSION GREATER_EQUAL 1920 AND MSVC_VERSION LESS 1930)
    set(LIVE2D_CORE_COMPILER 142)
  elseif(MSVC_VERSION GREATER_EQUAL 1930)
    set(LIVE2D_CORE_COMPILER 143)
  endif()

  if(LIVE2D_CORE_CRT_MD)
    set(LIVE2D_CORE_CRT MD)
  else()
    set(LIVE2D_CORE_CRT MT)
  endif()

  set(LIVE2D_FRAMEWORK_DEFINE CSM_TARGET_WIN_GL)

  add_library(Live2DCubismCore STATIC IMPORTED)
  set(CORE_LIB_SUFFIX ${CORE_PATH}/lib/windows/${LIVE2D_CORE_ARCH}/${LIVE2D_CORE_COMPILER})
  set_target_properties(Live2DCubismCore PROPERTIES
    IMPORTED_LOCATION_DEBUG ${CORE_LIB_SUFFIX}/Live2DCubismCore_${LIVE2D_CORE_CRT}d.lib
    IMPORTED_LOCATION_RELEASE ${CORE_LIB_SUFFIX}/Live2DCubismCore_${LIVE2D_CORE_CRT}.lib
    INTERFACE_INCLUDE_DIRECTORIES ${CORE_PATH}/include
  )
elseif(UNIX AND NOT APPLE)
  set(LIVE2D_FRAMEWORK_DEFINE CSM_TARGET_LINUX_GL)

  add_library(Live2DCubismCore STATIC IMPORTED)
  set_target_properties(Live2DCubismCore PROPERTIES
    IMPORTED_LOCATION ${CORE_PATH}/lib/linux/x86_64/libLive2DCubismCore.a
    INTERFACE_INCLUDE_DIRECTORIES ${CORE_PATH}/include
  )
else()
  message(FATAL_ERROR "This initial scaffold currently supports Windows and Linux only.")
endif()

add_subdirectory(${GLEW_PATH}/build/cmake ${CMAKE_CURRENT_BINARY_DIR}/glew)

set(FRAMEWORK_SOURCE OpenGL)
add_subdirectory(${FRAMEWORK_PATH} ${CMAKE_CURRENT_BINARY_DIR}/Framework)
target_compile_definitions(Framework PUBLIC ${LIVE2D_FRAMEWORK_DEFINE})
target_include_directories(Framework PUBLIC ${GLEW_PATH}/include)
target_link_libraries(Framework PUBLIC Live2DCubismCore glew_s)

pybind11_add_module(_live2d_cubism_native
  src/native/cubism_allocator.hpp
  src/native/model.hpp
  src/native/model.cpp
  src/native/runtime.hpp
  src/native/runtime.cpp
  src/native/module.cpp
)

target_include_directories(_live2d_cubism_native PRIVATE src/native ${THIRD_PARTY_PATH}/stb)
target_link_libraries(_live2d_cubism_native PRIVATE Framework OpenGL::GL)

if(WIN32)
  target_link_libraries(_live2d_cubism_native PRIVATE
    debug -NODEFAULTLIB:libcmtd.lib
    optimized -NODEFAULTLIB:libcmt.lib
  )
endif()

install(TARGETS _live2d_cubism_native
  LIBRARY DESTINATION live2d_cubism
  RUNTIME DESTINATION live2d_cubism
)
