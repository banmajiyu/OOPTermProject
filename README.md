# Construct Project Scheduler（项目调度器）

清华大学 2026 年《面向对象程序设计与训练》大作业 —— 基于**关键路径法（CPM）**的命令行项目调度器 Demo。

作者：罗江明（LuoJiangming）

## 1. 项目简介

本项目构建一个示意性的项目调度器，用于在内存中建模、编辑并调度一个"项目"（Project）。一个项目模型包含三类核心元素：

- **任务（Task）**：普通任务（BasicTask，有工期、可占用资源）与里程碑任务（MilestoneTask，工期恒为 0、不可占用资源）；
- **依赖（Dependency）**：任务间的时序约束，支持 FS / SS / FF / SF 四种类型及可正可负的 Lag 提前/滞后量；
- **资源（Resource）**：独立于任务存在，可被多个任务共享。

程序支持 PPM 项目文件的**导入 / 导出**、**人工增删改**（任务、依赖、资源、资源分配）、**项目合法性验证**（DAG 无环、无孤立/悬挂节点、引用有效）以及**关键路径法调度计算**（ES/EF/LS/LF、总工期、关键路径、浮动时间）。

## 2. 功能清单

| 模块 | 功能 | 对应作业要求 |
| --- | --- | --- |
| 导入 | `import <file> [--format <fmt>]`，按扩展名自动识别格式或显式指定；`--list-formats` 列出已注册格式 | 2.1 |
| 导出 | `export <file> [--format <fmt>]` | 2.2 |
| 列出 | `list tasks` 含前驱/后继列；`list task <idx>` 显示指定任务前驱/后继详情；`list resources` / `list dependencies` / `list info` | 2.3.1 / 2.3.4 / 2.3.6 / 2.3.9 / 2.4 |
| 删除 | `delete task/resource/dependency <idx>`，删除任务时级联清理相关依赖与资源分配 | 2.3.2 / 2.3.7 |
| 添加 | `add task <name> <dur>`（工期 0 自动转里程碑）、`add milestone <name>`、`add resource <name> <cost>`、`add dependency <pre> <suc> <type> <lag>`；名称唯一、依赖去重、防环 | 2.3.3 / 2.3.8 / 2.3.10 |
| 修改 | `set name <idx> <name>`、`set duration <idx> <dur>`（自动在 BasicTask↔Milestone 间转换并重算 CPM） | 2.3.5 |
| 分配 | `allocate <taskIdx> <resIdx> <amount>`（里程碑拒绝分配） | 2.3.11 |
| 统计 | `list info`：任务/资源/依赖数、总工期、合法性、关键路径、各任务浮动时间 | 2.4 |
| 验证与调度 | 导入时自动执行 `validate()`（DAG/连通性/引用检查）与 CPM 计算 | 2.5 |

所有命令与参数均支持简写（如 `h`、`ls`、`del`、`alloc`、`-t`、`-r`、`-d`），依赖类型大小写不敏感且支持长名（`finish-start` 等）。输入 `help` 或 `help <cmd>` 查看帮助。

## 3. 构建与运行

### 3.1 环境要求

- 编译器：GCC（G++）16.0.0（MinGW-W64 x86_64-ucrt-posix-seh）
- C++ 标准：C++17（或更高）
- 系统：Windows / Linux / macOS 均可（仅依赖 C++ 标准库，无第三方库、无操作系统 API）

### 3.2 编译（Windows PowerShell）

```powershell
# 方式一（推荐）：运行构建脚本（在本项目根目录）
.\build.ps1

# 方式二：单行命令（PowerShell / Bash 均适用，请勿换行）
g++ -std=c++17 -I include -I include/Model -I include/Model/Entity -I include/Model/IO -I include/Model/Constant -I include/Model/DTO -I include/Controller -I include/View -o main.exe src/main.cpp src/Controller/cmd_handler.cpp src/Model/Entity/allocation.cpp src/Model/Entity/dependency.cpp src/Model/Entity/project.cpp src/Model/Entity/resource.cpp src/Model/Entity/task.cpp src/Model/IO/io_format_registry.cpp src/Model/IO/ppm_exporter.cpp src/Model/IO/ppm_importer.cpp src/Model/IO/ppm_parser.cpp src/View/cmd_reader.cpp src/View/console_ui.cpp src/View/reactor.cpp src/View/terminal.cpp
```

> `src/Model/Entity/` 与 `src/Model/IO/` 下的多数 `.cpp` 为"空实现"占位文件（对应类为 header-only），保留它们是为了满足"一个源文件只实现一个类"的规范。

### 3.3 运行示例

> 提示：`>>>` 为程序显示的用户输入提示符，用于区分用户输入与系统输出。
>
> **彩色效果（跨平台）**：交互式终端下，提示符为绿色加粗、欢迎信息为青色横幅、表格表头为亮青色、错误/提示类消息为红色。
> 颜色基于 ANSI 转义序列（Windows 10 1909+ / Windows 11 / Windows Terminal、Linux、macOS 均原生支持），
> 不调用任何操作系统 API；当输出被**管道/重定向**时自动退化为纯文本；
> 可通过环境变量控制：设置 `NO_COLOR` 禁用颜色，设置 `FORCE_COLOR=1` 强制启用（如管道输出彩色日志）。

```text
$ ./main.exe
======================================================
  Welcome to the Construct Project Scheduler!
  Type 'help' to get more help
  Import a project to begin!
  or type 'exit' to quit the program.
======================================================
>>> import test/test.ppm          # 导入示例项目
>>> list tasks                    # 查看任务（含前驱/后继）
>>> list task 2                   # 查看指定任务的前驱/后继
>>> list info                     # 查看统计信息与关键路径
>>> add task NewTask 3            # 添加任务
>>> add dependency 5 6 FS 0       # 添加依赖（自动防环、去重）
>>> set duration 0 0              # 工期改 0 → 自动转为里程碑
>>> export output.ppm             # 导出
>>> exit
```

## 4. 架构设计（MVC 三层）

```text
┌─────────────────────────────────────────────────────────────────┐
│ View（界面层）                                                   │
│   CmdReader   —— 读取用户输入并解析为命令名 + 参数                 │
│   ConsoleUI   —— 主交互循环（持有 CmdHandler 单例的引用）          │
│   Reactor     —— 将处理结果输出到标准输出                          │
├─────────────────────────────────────────────────────────────────┤
│ Controller（流程/控制器层，单例）                                  │
│   CmdHandler  —— 翻译用户命令、调用 Model、格式化响应（薄控制器）    │
├─────────────────────────────────────────────────────────────────┤
│ Model（可重用层）                                                 │
│   Entity:  Task/BasicTask/MilestoneTask（多态）                  │
│            Resource / Dependency / Allocation                    │
│            Project（聚合根，一致性守护者）                          │
│   IO:      Importer / Exporter（抽象策略）                        │
│            PpmImporter / PpmExporter / PpmParser                  │
│            IoFormatRegistry（格式注册表，工厂模式）                 │
│   DTO:     ParsedTask / ParsedResource / ...（解析中间数据）       │
└─────────────────────────────────────────────────────────────────┘
```

关键设计决策：

- **Task 多态**：`BasicTask`（有工期、可分配资源）与 `MilestoneTask`（工期恒 0、不可分配）派生于抽象基类 `Task`，避免类型标志位与 `if` 分支；
- **Dependency 独立成类**（Project 级结构），**Allocation 内嵌于 BasicTask**（Task 级负载），与老师的指导原则一致；
- **Project 聚合根**：所有增删改必须经过 Project，保证 DAG 约束、删除级联、名称唯一等业务规则的一致性；实体通过容器索引寻址（无 UID）；
- **Importer/Exporter 策略 + IoFormatRegistry 工厂注册表**：新增格式只需实现一个子类并在注册表注册一行，Controller 零改动，为多格式扩展而设计；
- **CmdHandler 单例**：控制器类唯一实例经 `GetInstance()` 获得（作业要求 3.9）；
- **严格无自由函数**：除 `main` 与必要的 lambda 外，所有辅助函数均为类成员（作业要求 3.1）。

## 5. 目录结构

```text
├── include/                    头文件
│   ├── Controller/  cmd_handler.hpp
│   ├── Model/
│   │   ├── Constant/ dependency_type.hpp
│   │   ├── DTO/      parse_result.hpp, parsed_{task,resource,dependency,allocation}.hpp
│   │   ├── Entity/   project.hpp, task.hpp, resource.hpp, dependency.hpp, allocation.hpp
│   │   └── IO/       importer.hpp, exporter.hpp, ppm_{importer,exporter,parser}.hpp, io_format_registry.hpp
│   └── View/         cmd_reader.hpp, console_ui.hpp, reactor.hpp
├── src/                        实现文件
│   ├── main.cpp
│   ├── Controller/  cmd_handler.cpp
│   ├── Model/Entity/ project.cpp, task.cpp, resource.cpp, dependency.cpp, allocation.cpp
│   ├── Model/IO/    io_format_registry.cpp, ppm_{importer,exporter,parser}.cpp
│   └── View/        cmd_reader.cpp, console_ui.cpp, reactor.cpp
├── test/                       test.ppm（示例项目）
├── doc/                        作业要求与设计文档
├── build/                      编译产物与测试输出（不入库）
└── README.md / CHANGELOG.md / 开发环境版本说明.txt / build.ps1
```

## 6. 开发环境

见 [开发环境版本说明.txt](开发环境版本说明.txt)。

## 7. 已知约定

- PPM 文件中的 ID 仅用于文件内寻址，内存中一律使用容器索引；
- 导入重复名称的任务/资源将被跳过并给出警告；
- 添加依赖时若形成环或与已有依赖重复，将被拒绝。
