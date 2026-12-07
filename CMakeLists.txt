cmake_minimum_required(VERSION 3.16)
project(Bookstore LANGUAGES CXX)

# 未指定构建类型时启用 Release。显式选择 Debug 时使用工具链的调试配置。
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_executable(code
    src/Bookstore.cpp src/Data.cpp src/File.cpp src/Type.cpp
)
target_include_directories(code
    PRIVATE include
)
set_target_properties(code PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
if(MSVC)
    target_compile_options(code PRIVATE /W4)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    target_compile_options(code PRIVATE -Wall -Wextra)
endif()

# 工具链可以链接 LTO 程序时，为优化构建启用跨源文件的优化。
include(CheckIPOSupported)
check_ipo_supported(RESULT bookstore_ipo_supported LANGUAGES CXX)
if(bookstore_ipo_supported)
    set_target_properties(code PROPERTIES
        INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
        INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO TRUE
    )
endif()
