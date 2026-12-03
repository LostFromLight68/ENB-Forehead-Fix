cmake_minimum_required(VERSION 3.25)
project(ENBBrowRuntime VERSION 0.3.1 LANGUAGES CXX)
if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Build with the x64 Windows MSVC toolchain.")
endif()
set(ENABLE_SKYRIM_SE OFF CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(COMMONLIB_ENABLE_IPO OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_PATCH_SAFETY OFF CACHE BOOL "" FORCE)
add_subdirectory(deps/CommonLibSSE-NG)
include(deps/CommonLibSSE-NG/cmake/CommonLibSSE.cmake)
add_commonlibsse_plugin(ENBBrowRuntime
    NAME "ENBBrowRuntime"
    AUTHOR "ENB Brow Fix contributors"
    VERSION 0.3.1
    MINIMUM_SKSE_VERSION 2.3.1
    STRUCT_DEPENDENT
    COMPATIBLE_RUNTIMES 1.7.104.0
    SOURCES src/Plugin.cpp src/Policy.h)
target_compile_features(ENBBrowRuntime PRIVATE cxx_std_23)
target_compile_options(ENBBrowRuntime PRIVATE /Zc:preprocessor /EHsc)
set_target_properties(ENBBrowRuntime PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/package/SKSE/Plugins")
add_executable(BrowPolicyTests tests/policy.cpp)
target_compile_features(BrowPolicyTests PRIVATE cxx_std_20)
# Keep assertions enabled in Release.
target_compile_options(BrowPolicyTests PRIVATE /UNDEBUG)
enable_testing()
add_test(NAME BrowPolicyTests COMMAND BrowPolicyTests)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/PluginPCH.h" "#pragma once\n#include <SKSE/Impl/PCH.h>\nusing namespace std::literals;\n")
target_precompile_headers(ENBBrowRuntime PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/PluginPCH.h")
