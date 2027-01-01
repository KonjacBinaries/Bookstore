# 使用方法（在仓库根目录执行）
#   cmake -S . -B build           读取本文件，在 build 目录中生成构建系统。
#   cmake --build build -j 4      调用生成的构建系统，最多同时执行 4 个构建任务。
# 第一步中，-S 指向源码目录，点号表示当前目录，-B 指向构建目录。
# 第二步中，构建工具根据依赖关系决定哪些源文件需要重新编译、哪些目标需要重新链接。
#
# 阅读语法时可以把每个 command(...) 看作一次 CMake 命令调用。
# 括号内的参数用空白分开，可以跨行。这里用引号外的 # 开始单行注释。

# 要求运行本项目的 CMake 至少为 3.16。这个版本号与下面的 C++20 分别设置。
# 同时采用截至 CMake 3.16 引入的策略的新行为，让较新的 CMake 知道本项目遵循哪些规则。
cmake_minimum_required(VERSION 3.16)

# 将工程命名为 Bookstore。后续可以用 ${PROJECT_NAME} 取得这个名字。
# LANGUAGES 后面列出要启用的语言。CXX 代表 C++，CMake 在这里查找并检测 C++ 编译器。
project(Bookstore LANGUAGES CXX)

# 一、给单配置生成器设置默认构建模式
#
# 生成器决定 CMake 要产生什么构建文件，例如 Unix Makefiles 生成 Makefile。
# 单配置生成器（如 Unix Makefiles）在配置时用 CMAKE_BUILD_TYPE 选定一种模式。
# 多配置生成器（如 Visual Studio）用 CMAKE_CONFIGURATION_TYPES 列出可用模式，
# 构建时可以用 cmake --build build --config Debug 选择其中一种。
#
# if 可以直接写变量名来判断它的真假。这里未定义或为空的变量会被视为假。
# NOT 取反，AND 要求左右两个条件同时成立。下面这行检查是否既没有多配置列表，
# 也没有选定构建模式。若已用 -DCMAKE_BUILD_TYPE=Debug 指定模式，就会跳过这个分支。
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    # set 的前两个参数是变量名和要写入的值。Release 通常启用较高等级的编译优化。
    # CACHE 将选择保存到构建目录的 CMakeCache.txt，下次配置同一目录时可以沿用。
    # STRING 是缓存项的类型，"Build type" 是缓存编辑器显示的说明文字。
    # FORCE 允许覆盖已经存在的空缓存项。上面的 if 负责保留用户明确选择的常用构建模式。
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif() # 默认模式设置结束。后面的目标定义对各构建模式都生效。

# 二、声明可执行目标及其源文件
#
# 目标（target）是 CMake 管理构建规则的基本单位。这里创建名为 code 的可执行目标，
# 在本项目的 Linux 环境下，生成的程序也叫 code，符合评测要求。
# 后续 target_* 和 set_target_properties 命令都通过 code 这个名字找到同一目标。
add_executable(code
    # 程序入口。main 构造 Shell 和 Kernel，将它们连接起来，再启动命令循环。
    src/Bookstore.cpp
    # 图书模块。实现书目查询、属性索引维护、库存变更和购书金额计算。
    src/Book.cpp
    # 文件模块。定义共享文件流及分配状态，负责首次初始化、打开文件和退出时保存配置。
    src/File.cpp
    # 业务内核。检查权限，维护登录栈和选书状态，协调账户、图书和日志模块。
    src/Kernel.cpp
    # 命令解释模块。将输入拆成命令和参数，检查格式并调用对应的内核接口。
    src/Shell.cpp
    # 存储结构模块。当前这个源文件引入 Structure.hpp，模板定义放在头文件中，
    # 这样其他翻译单元在实例化 Map、Set、Array 等模板时也能看到实现。
    src/Structure.cpp
    # 账户模块。实现登录凭证校验、注册、密码修改以及账户增删。
    src/User.cpp
    # 日志模块。记录交易、汇总收支，生成财务报告、员工报告和系统日志。
    src/Log.cpp
) # add_executable 的参数列表到此结束。以上源文件分别编译，生成的目标文件共同参与链接。

# 三、告诉编译器去哪里找头文件，以及使用哪一版 C++ 语法
#
# include 是相对于当前 CMakeLists.txt 所在源码目录的路径。对 GCC 来说，这通常会生成
# 类似 -I/项目路径/include 的参数，因此 src/Book.cpp 可以直接写 #include "Book.hpp"。
# PRIVATE 表示搜索路径供 code 自身编译使用。PUBLIC 会同时传给依赖它的目标，
# INTERFACE 则只提供给依赖它的目标。这里的作用范围与 C++ 类成员的访问权限彼此独立。
target_include_directories(code PRIVATE include)

# 给 code 批量设置属性。PROPERTIES 后面按“属性名 属性值”成对传参。
set_target_properties(code PROPERTIES
    # 请求 C++20 模式。工程中的三路比较运算符 <=> 和 [[no_unique_address]] 都用到了 C++20。
    CXX_STANDARD 20
    # 要求满足指定标准。若工具链无法提供所需的标准模式，CMake 会报错，防止静默降级。
    CXX_STANDARD_REQUIRED YES
    # 选择标准语言模式。GCC 需要显式选择标准时，通常使用 -std=c++20。
    # 编译器仍可能接受部分扩展。本项目的 Money 使用 unsigned __int128，仍需编译器支持它。
    CXX_EXTENSIONS NO
) # 以上三对属性都属于 code。其他独立目标可以有自己的标准设置。

# 四、按编译器选择警告选项
#
# MSVC 是 CMake 检测编译器后设置的条件。使用微软编译器或兼容其命令行的编译器时进入此分支。
if(MSVC)
    # target_compile_options 给编译 code 的源文件添加选项。/W4 是较高的警告等级，
    # PRIVATE 使这些警告选项只应用于当前目标的编译过程。
    target_compile_options(code PRIVATE /W4)
# 前一条件为假时，elseif 继续判断 C++ 编译器的标识。MATCHES 使用正则表达式匹配。
# ^ 和 $ 分别限定字符串开头和结尾，括号内的 | 表示任选其一，因此只匹配这三个完整名称。
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    # -Wall 打开一组常见警告，-Wextra 再补充一组，例如部分未使用参数的警告。
    # 两个选项分别传给编译器，适用于这个目标的每个源文件。
    target_compile_options(code PRIVATE -Wall -Wextra)
endif() # 编译器判断结束。其他编译器沿用工具链本身的警告设置。

# 五、在支持的工具链上，为指定构建模式开启过程间优化（IPO）
#
# 各个 .cpp 通常独立编译。IPO 让工具链有机会跨翻译单元分析函数调用，
# 例如在处理 Kernel.cpp 对 Book.cpp 中函数的调用时，考虑将被调用函数内联。
# GCC 通常通过链接时优化（LTO）实现这一点，代价是链接阶段可能更耗时、更占内存。

# include 在配置阶段加载 CMake 自带的 CheckIPOSupported 模块，
# 从而可以在下一行调用模块提供的 check_ipo_supported 命令。
include(CheckIPOSupported)
# LANGUAGES CXX 指定检查 C++ 工具链。RESULT 后面给出接收检测结果的变量名。
# 这里传入变量名本身，让命令把检测结果写入该变量。检测通过时为真，失败时为假。
check_ipo_supported(RESULT bookstore_ipo_supported LANGUAGES CXX)
# 只有检测通过，才为目标设置下面两项优化属性。
if(bookstore_ipo_supported)
    # 继续给已有的 code 目标添加属性。属性名末尾的大写配置名决定它在哪种模式下生效。
    set_target_properties(code PROPERTIES
        # Release 构建开启 IPO。TRUE 是 CMake 表示“真”的写法之一。
        INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
        # RelWithDebInfo 通常同时启用优化并生成调试信息。这里也为它开启 IPO。
        INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO TRUE
    ) # 配置专属的属性列表结束。上面两项只针对 Release 和 RelWithDebInfo。
endif() # 工具链未通过 IPO 检测时，仍可按前面定义的常规方式构建 code。
