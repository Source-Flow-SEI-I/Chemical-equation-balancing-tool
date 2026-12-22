cmake_minimum_required(VERSION 3.22.1)
project(chembalancer_jni CXX)

# This file lives at <root>/android/app/src/main/jni. The shared C++ core
# lives at <root>/src, five levels up.
get_filename_component(CORE_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src" ABSOLUTE)

add_library(chembalancer_jni SHARED
    jni.cpp
    "${CORE_SRC_DIR}/balancer.cpp"
    "${CORE_SRC_DIR}/c_api.cpp"
)

target_include_directories(chembalancer_jni PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CORE_SRC_DIR}"
)

set_target_properties(chembalancer_jni PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Harmless on Android; keeps parity with the Windows/MSVC export setup.
target_compile_definitions(chembalancer_jni PRIVATE CHEM_BALANCER_EXPORTS)

find_library(log-lib log)
target_link_libraries(chembalancer_jni PRIVATE ${log-lib})

# 16 KB memory page size (Android 15+): align shared-library sections to 16 KB
# so libchembalancer_jni.so loads on 16 KB-page devices. Pair with
# android:extractNativeLibs="false" in the manifest.
target_link_options(chembalancer_jni PRIVATE "LINKER:-z,max-page-size=16384")
