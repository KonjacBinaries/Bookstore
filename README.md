# Bookstore-2026 · 书店管理系统

用 C++20 实现的单机书店管理系统。程序从标准输入逐行读取命令，管理账户、书目、库存和收支。数据保存在本地文件中，重启后可以继续经营同一家书店。

[需求分析](docs/需求分析.md) · [总体设计](docs/总体设计.md) · [程序入口](src/Bookstore.cpp) · [构建配置](CMakeLists.txt)

## 快速开始

以下命令适用于 Linux 和 WSL Ubuntu。需要 CMake 3.16 及以上、Make 或 Ninja，以及支持 C++20 和 `unsigned __int128` 的编译器。建议使用近期版本的 GCC 或 Clang。

在仓库根目录执行以下命令。构建目标为 `code`，默认的单配置构建模式为 Release。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
mkdir -p playground/store
cd playground/store
../../build/code
```

启动后直接输入命令，每条占一行。首次启动会创建店长账户 `root`，初始密码为 `sjtu`。成功登录没有回显。输入 `exit` 或 `quit` 正常退出，读到文件末尾也会结束程序。

**运行目录决定使用哪家书店。** 以上命令把数据放在 `playground/store/`。再次从该目录运行 `../../build/code` 会打开原来的书店。要试验一套新数据，请换一个空目录运行同一个可执行文件。

## 从建书到结账

在空库中启动程序后，粘贴下面的命令。示例将一本书定价为 39.90 元，以 220.00 元的**整批成本**进货 10 本，再卖出 2 本。

```text
su root sjtu
useradd clerk pw 3 Alice
su clerk
select BOOK001
modify -name="The_Hobbit" -author="Tolkien" -keyword="fantasy|classic" -price=39.90
import 10 220.00
buy BOOK001 2
show -keyword="fantasy"
logout
show finance
report finance
report employee
log
exit
```

预期输出如下。书目行的六个字段以制表符分隔。

```text
79.80
BOOK001	The_Hobbit	Tolkien	fantasy|classic	39.90	8
+ 79.80 - 220.00
Finance report has been written to <"reports/finance.log">.
Staff report has been written to <"reports/staff.log">.
System log has been written to <"system/system.log">.
```

- 店长创建员工 `clerk` 后，用 `su clerk` 免密切换到员工身份。`logout` 后回到店长身份，才能执行后面的财务查询与导出命令。
- `select BOOK001` 在书号不存在时新建图书，并将它设为当前操作对象。`modify` 和 `import` 都作用于选中的书。
- `buy BOOK001 2` 直接指定书号，输出成交总额。库存由 10 本减至 8 本。
- `show finance` 分别列出累计收入和支出。输入 `show finance 1` 则只统计最近一笔交易。

打开 `reports/finance.log`，应看到 1 笔进货和 1 笔销售。收支净额为 `79.80 − 220.00 = −140.20` 元。进货时已支付整批书款，所以这个数字不能当作售出 2 本书的利润。

打开 `reports/staff.log`，应看到 Alice 在任（`Employed = Yes`）、已退出登录（`Working = No`），共完成 4 次操作（`select`、`modify`、`import`、`buy`）。查询书目不计入工作次数。

可以在刚才的目录中执行以下命令，检查数据是否跨进程保留。

```bash
printf 'show\nsu root sjtu\nshow -ISBN=BOOK001\nshow finance 1\nexit\n' | ../../build/code
```

```text
Invalid
BOOK001	The_Hobbit	Tolkien	fantasy|classic	39.90	8
+ 79.80 - 0.00
```

第一行的 `Invalid` 是预期结果。每次启动时登录栈为空，游客没有查询权限。重新登录后可查到原有库存和最后一笔销售。

## 命令速查

下表按最低权限分组，高权限账户可以使用低权限命令。尖括号表示要替换的参数，方括号表示可选部分，输入时省略这些括号。

| 最低权限 | 命令 | 用途 |
| --- | --- | --- |
| 游客 0 | `su <用户ID> [密码]`、`register <用户ID> <密码> <用户名>` | 切换身份、注册顾客 |
| 游客 0 | `exit`、`quit` | 保存并退出 |
| 顾客 1 | `logout`、`passwd <用户ID> [原密码] <新密码>` | 返回上一层身份、修改密码 |
| 顾客 1 | `show [条件]`、`buy <ISBN> <数量>` | 浏览或检索书目、购书 |
| 员工 3 | `useradd <用户ID> <密码> <权限> <用户名>` | 创建权限低于自己的账户 |
| 员工 3 | `select <ISBN>`、`modify <字段> …`、`import <数量> <总成本>` | 选书、编辑、进货 |
| 店长 7 | `delete <用户ID>` | 删除未登录的账户 |
| 店长 7 | `show finance [笔数]` | 汇总全部或最近若干笔收支 |
| 店长 7 | `report finance`、`report employee`、`log` | 导出财务报告、员工报告和系统日志 |

### 输入规则

- 命令和参数使用可打印 ASCII 字符，以普通空格分隔。书名等字段不能含空格，示例用下划线连接单词。命令格式错误、权限不足或操作不成立时输出 `Invalid`。
- `show` 省略条件时列出全部图书。精确查询每次只接受一个条件，例如 `-ISBN=BOOK001`、`-name="The_Hobbit"`、`-author="Tolkien"` 或 `-keyword="classic"`。结果按 ISBN 排序，未匹配时输出空行。
- `modify` 可同时指定多个不同字段。除了上述四类字段，还可以用 `-price=39.90` 设置售价。多个关键词以 `|` 分隔，每个词单独建立索引。金额按分计算，输出固定保留两位小数。
- 每次 `su` 成功都会压入一层会话，`logout` 恢复上一层身份及选书状态。当前权限严格高于目标账户时，可以免密切换。只有店长可在修改密码时省略原密码。

## 数据与报告

所有路径均相对于**程序的工作目录**。备份前先正常退出，再复制整个目录。请避免多个进程同时写入同一套文件，也不要单独删除 `config.ini`，程序用它判断是否需要初始化数据库。

| 文件 | 内容 |
| --- | --- |
| `config.ini` | 各文件的分配位置与可回收块数 |
| `*_block.bin`、`*_index.bin` | 账户、图书、属性索引与交易流水的数据块及块目录 |
| `*.idx` | 可复用的物理块编号 |
| `finance.log`、`staff.log`、`system.log` | 按行追加的交易、员工和系统事件，字段以制表符分隔 |
| `reports/finance.log` | `report finance` 汇总二进制交易流水，按交易顺序从 `finance.log` 补入时间和经办人 |
| `reports/staff.log` | `report employee` 按每次任职汇总工作次数、在任状态、当前工作状态和操作明细 |
| `system/system.log` | `log` 把系统事件转换成带有 `[Info]`、`[Warn]` 或 `[Error]` 的可读记录 |

每次导出都会覆盖相应的报告文件，保留原始事件记录。导出后发生的操作要到下一次生成报告时才能看到。

## 代码导读

以 `show -keyword="fantasy"` 为例，可以沿下列顺序阅读实现。

1. [Bookstore.cpp](src/Bookstore.cpp) 连接命令解释器和业务内核，启动读入循环。
2. [Shell.cpp](src/Shell.cpp) 拆分命令并校验查询条件。[Kernel.cpp](src/Kernel.cpp) 根据登录栈顶的身份检查权限，调用图书模块。
3. [Book.hpp](include/Book.hpp) 和 [Book.cpp](src/Book.cpp) 将书名、作者和关键词放进同一张有序索引。查询时先按 `(属性类型, 属性值, ISBN)` 定位匹配区间，再按 ISBN 回到主表读取完整书目。
4. [Structure.hpp](include/Structure.hpp) 实现分块存储。内存目录按块的最大键定位候选块，缓存按需读入整块。区间遍历把结果逐条交给回调处理。[File.hpp](include/File.hpp) 和 [File.cpp](src/File.cpp) 负责文件定位、读写与空间回收。

账户操作见 [User.cpp](src/User.cpp)，交易汇总与报告导出见 [Log.cpp](src/Log.cpp)。[总体设计](docs/总体设计.md) 还给出了登录栈、修改 ISBN 时的选书状态和块内查找的具体例子。

## 可选的本地图形界面

课程命令行程序可独立构建。当前仓库的 `.gitignore` 忽略了 `frontend/`，仅克隆仓库时可能没有此目录。如果本地带有前端源码，可使用 Python 3.10 及以上和前述 C++ 编译器，在仓库根目录运行以下命令。

```bash
cd frontend
./start.sh
```

打开 [本地书店](http://127.0.0.1:8765) 即可使用。首次启动会把 GUI 通信入口和业务源码编译为 `frontend/.runtime/gui-code`。前端使用独立的 `frontend/data/`，与上面示例的 `playground/store/` 分开。连接同一服务的页面共享登录栈，适合在本机单人使用。按 `Ctrl+C` 停止服务。

在 `frontend/` 目录运行 `python3 tests/test_frontend.py` 可检查网关、业务接口与保存流程。浏览器交互测试为可选项，需安装 `playwright-core`，并指定 Chromium 可执行文件，例如 `CHROME_BIN=/usr/bin/chromium node tests/gui.mjs`。两组测试均使用临时数据库。
