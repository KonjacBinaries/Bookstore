cmake_minimum_required(VERSION 3.16)
project(Bookstore LANGUAGES CXX)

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
target_compile_options(code
    PRIVATE -Wall -Wextra
)