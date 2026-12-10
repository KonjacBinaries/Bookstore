cmake_minimum_required(VERSION 3.16)
project(Bookstore LANGUAGES CXX)

# 单配置生成器默认构建 Release，命令行和 IDE 仍可选择 Debug。
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# 评测要求可执行文件名为 code。
add_executable(code
    src/Bookstore.cpp
    src/Book.cpp
    src/File.cpp
    src/Kernel.cpp
    src/Shell.cpp
    src/Structure.cpp
    src/User.cpp
    src/Log.cpp
)
target_include_directories(code PRIVATE include)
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

# 编译器和链接器支持时，仅为优化构建启用跨源文件优化。
include(CheckIPOSupported)
check_ipo_supported(RESULT bookstore_ipo_supported LANGUAGES CXX)
if(bookstore_ipo_supported)
    set_target_properties(code PROPERTIES
        INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
        INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO TRUE
    )
endif()
