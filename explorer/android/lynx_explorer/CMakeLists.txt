# the minimum version of CMake.
cmake_minimum_required(VERSION 3.4.1)

project("lynx_explorer")

add_library(
        lynx_napi_addon_loader
        SHARED
        ../../cpp/LynxNodeAPI.cc
        ../../cpp/LynxNodeAPIJNI.cc
)

set(LYNX_ROOT_PATH ${PROJECT_SOURCE_DIR}/../../../)
target_include_directories(lynx_napi_addon_loader PUBLIC
${LYNX_ROOT_PATH})

add_library(napi_adapter SHARED IMPORTED)
set_target_properties(napi_adapter PROPERTIES IMPORTED_LOCATION
    ${LYNX_ROOT_PATH}/platform/android/lynx_android/build/jniLibs/primjs/jni/${ANDROID_ABI}/libnapi_adapter.so
)

target_link_libraries(lynx_napi_addon_loader log napi_adapter)

set_target_properties(lynx_napi_addon_loader PROPERTIES CXX_STANDARD 17)
