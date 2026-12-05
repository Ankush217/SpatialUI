cmake_minimum_required(VERSION 3.24)
project(FirstSpatialApp LANGUAGES CXX)

set(SPATIALUI_BUILD_ENGINE OFF CACHE BOOL "Build the legacy engine")
set(SPATIALUI_BUILD_CALCULATOR OFF CACHE BOOL "Build the calculator")
set(SPATIALUI_BUILD_GLASS_EXAMPLES OFF CACHE BOOL "Build Glass examples")
set(SPATIALUI_REGISTER_GPU_TESTS OFF CACHE BOOL "Register GPU tests")
add_subdirectory(../.. spatialui EXCLUDE_FROM_ALL)

add_executable(FirstSpatialApp main.cpp)
spatialui_use_tensor(FirstSpatialApp)
