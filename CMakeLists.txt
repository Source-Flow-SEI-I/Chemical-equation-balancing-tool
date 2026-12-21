cmake_minimum_required(VERSION 3.15)
project(chembalancer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Shared library exposing the C ABI to Python.
# CHEM_BALANCER_EXPORTS makes MSVC emit __declspec(dllexport) for the C
# functions so Python (ctypes) can resolve them at runtime.
add_library(chembalancer SHARED
    src/balancer.cpp
    src/c_api.cpp
)
target_include_directories(chembalancer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(chembalancer PRIVATE CHEM_BALANCER_EXPORTS)
set_target_properties(chembalancer PROPERTIES POSITION_INDEPENDENT_CODE ON)

# A small CLI: use the library standalone, and as a quick self-test.
add_executable(chembalancer_cli src/main.cpp)
target_link_libraries(chembalancer_cli PRIVATE chembalancer)
