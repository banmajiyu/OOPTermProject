//===================================================================================================================
//【文件名】: cmd_handler.cpp
//【功能模块和目的】: 命令调度器（Controller 层）实现。
//   本文件是 MVC 架构中 Controller 层的核心组件，负责：
//   1. 解析用户输入的命令字符串，并将其路由到对应的处理函数
//   2. 调用 Model 层（Project 及相关实体类）执行业务逻辑
//   3. 将 Model 层的操作结果格式化为用户可读的文本响应
//   4. 管理命令生命周期：在需要时触发 CPM（关键路径法）的重新计算
//   支持的命令包括：help、import、export、list、delete、add、set、allocate、exit
//   所有命令与子参数均支持简写（如 help→h、list→ls、task→-t），详见表内 help 输出。
//   import/export 通过 IoFormatRegistry 格式注册表支持多格式扩展（当前内置 ppm），
//   可按文件扩展名自动识别格式，或用 --format <fmt> 显式指定。
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 20260803 完整实现 help/import/export/list/delete/add/set/allocate/exit
//             20260804 修复文件编码问题，增强注释文档
//             20260804 为所有命令与参数增加简写（alias），符合行业 CLI 惯例
//             20260804 导入导出改用 IoFormatRegistry 格式注册表，支持扩展名识别与 --format 显式指定
//             20260805 CmdHandler 单例化（要求 3.9）；自由函数改为私有静态成员（要求 3.1）；
//                       增加任务/资源名称唯一性与依赖重复检查；list 增加前驱后继显示；
//                       统一 recalcCPM() 重算入口，修复 set duration 转换后 CPM 未重算的问题
//===================================================================================================================
#include "cmd_handler.hpp"
#include "IO/io_format_registry.hpp"
#include "IO/importer.hpp"
#include "IO/exporter.hpp"
#include "Constant/dependency_type.hpp"
#include <sstream>
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <unordered_map>

// ═══════════════════════════════════════════════════════════════════════════════════════════════════════
//  CmdHandler 私有静态辅助函数（import/export 参数解析与格式列表输出）
//  说明：作业要求 3.1 不允许出现非类成员函数，故这些辅助函数一律定义为类的静态成员。
// ═══════════════════════════════════════════════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::extractFileExtension（私有静态成员函数）
//【函数功能】: 提取文件路径的扩展名（最后一个 '.' 之后的部分），用于格式识别。
//   文件无扩展名时返回整个字符串。
//【参数】: file - 输入参数，文件路径
//【返回值】: std::string —— 扩展名（不含点）
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 20260805 由文件静态函数改为私有静态成员函数（要求 3.1）
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::extractFileExtension(const std::string& file) {
    const std::string::size_type dot = file.find_last_of('.');
    if (dot == std::string::npos) return file;
    return file.substr(dot + 1);
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::parseIoArgs（私有静态成员函数）
//【函数功能】: 解析 import/export 命令的参数，支持三种形式：
//     <file>                      —— 文件路径（位置参数，最多一个）
//     --format <fmt> / -f <fmt>   —— 显式指定目标格式（未指定时按扩展名自动识别）
//     --list-formats              —— 请求列出已注册格式
//【参数】: args - 输入参数，原始参数列表
//         outFile - 输出参数，解析出的文件路径（可能为空）
//         outFormat - 输出参数，显式指定的格式名（未指定则为空）
//         bListFormats - 输出参数，是否请求列出格式
//         errMsg - 输出参数，参数非法时写入错误说明
//【返回值】: bool —— true 表示解析成功；false 表示参数非法（errMsg 含原因）
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 20260805 由文件静态函数改为私有静态成员函数（要求 3.1）
//-------------------------------------------------------------------------------------------------------------------
bool CmdHandler::parseIoArgs(const std::vector<std::string>& args,
                        std::string& outFile,
                        std::string& outFormat,
                        bool& bListFormats,
                        std::string& errMsg) {
    outFile.clear();
    outFormat.clear();
    bListFormats = false;
    errMsg.clear();

    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        if (a == "--format" || a == "-f") {
            // --format/-f 需要跟随一个格式名
            if (i + 1 >= args.size()) {
                errMsg = "Missing value for option '" + a + "'.";
                return false;
            }
            outFormat = args[++i];
        } else if (a == "--list-formats") {
            bListFormats = true;
        } else if (!a.empty() && a[0] == '-') {
            // 其他未知选项
            errMsg = "Unknown option: '" + a +
                     "' (use --format <fmt> or --list-formats).";
            return false;
        } else {
            // 位置参数：文件路径，最多一个
            if (!outFile.empty()) {
                errMsg = "Too many arguments (expected one file path).";
                return false;
            }
            outFile = a;
        }
    }
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::formatListOutput（私有静态成员函数）
//【函数功能】: 生成已注册格式的说明文本，供 import/export 的 --list-formats 选项使用。
//   逐行列出：格式名 + 关联扩展名 + 导入/导出支持情况，以及用法提示。
//【参数】: registry - 输入参数，格式注册表（只读）
//【返回值】: std::string —— 格式说明文本
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 20260805 由文件静态函数改为私有静态成员函数（要求 3.1）
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::formatListOutput(const IoFormatRegistry& registry) {
    std::ostringstream oss;
    oss << "Supported formats:\n";
    for (const auto& name : registry.formatNames()) {
        oss << "  " << name;
        const std::vector<std::string> exts = registry.extensionsOf(name);
        if (!exts.empty()) {
            oss << " (";
            for (size_t i = 0; i < exts.size(); ++i) {
                if (i > 0) oss << ", ";
                oss << "." << exts[i];
            }
            oss << ")";
        }
        oss << "  [import: " << (registry.hasImporter(name) ? "yes" : "no")
            << ", export: " << (registry.hasExporter(name) ? "yes" : "no") << "]\n";
    }
    oss << "\nUsage:\n"
        << "  import <file> [--format <fmt>]\n"
        << "  export <file> [--format <fmt>]\n"
        << "  Format is auto-detected from the file extension when --format is omitted.";
    return oss.str();
}

// ═══════════════════════════════════════════════════════════════════════════════════════════════════════
//  CmdHandler 类 —— 构造函数与核心入口
// ═══════════════════════════════════════════════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::CmdHandler（构造函数）
//【函数功能】: 初始化命令处理器，将项目指针置空、退出标志设为 false。
//   在用户导入项目之前，m_Project 保持为 nullptr，所有需要项目的命令都会通过 requireProject() 检查。
//【参数】: 无
//【返回值】: 无（构造函数）
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
CmdHandler::CmdHandler()
    : m_Project(nullptr)
    , m_bShouldExit(false) {
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::GetInstance（静态成员函数）
//【函数功能】: 获取全局唯一实例（单例模式）。函数局部静态对象保证仅创建一次、
//             线程安全（C++11 起），且任何情况都不会产生第 2 个实例（要求 3.9）。
//【参数】: 无
//【返回值】: CmdHandler& —— 全局唯一实例的引用
//【开发者及日期】: 罗江明，20260805
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
CmdHandler& CmdHandler::GetInstance() {
    static CmdHandler instance;
    return instance;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::execute
//【函数功能】: 命令主入口，将命令名分发到对应子处理方法并返回响应文本。
//   这是整个 Controller 层的入口方法，所有用户输入都会经过此函数进行路由。
//   路由策略：采用 if-else 链进行命令名匹配，将具体处理委托给各个 handle* 方法。
//   特殊处理：空命令返回空字符串；exit/quit 命令设置退出标志并返回告别消息。
//【参数】: command - 输入参数，用户输入的命令名（如 "import", "list", "add" 等）
//         args    - 输入参数，命令的参数列表，各子命令自行解析所需的参数个数与格式
//【返回值】: std::string —— 要显示给用户的响应文本，由 UI 层负责输出
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::execute(const std::string& command,
                                const std::vector<std::string>& args) {
    if (command.empty()) return "";

    // 归一化命令别名（h/ls/del/alloc 等）到规范命令名
    std::string cmd = normalizeCommand(command);

    if (cmd == "exit") {
        m_bShouldExit = true;
        return "Goodbye!";
    }

    if (cmd == "help")   return handleHelp(args);
    if (cmd == "import") return handleImport(args);
    if (cmd == "export") return handleExport(args);
    if (cmd == "list")   return handleList(args);
    if (cmd == "delete") return handleDelete(args);
    if (cmd == "add")    return handleAdd(args);
    if (cmd == "set")    return handleSet(args);
    if (cmd == "allocate") return handleAllocate(args);

    return "Unknown command: '" + command +
           "'. Type 'help' for available commands.";
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::requireProject
//【函数功能】: 前置条件检查 —— 验证当前是否已导入项目。
//   在所有需要操作项目数据的命令处理函数开头调用，确保 m_Project 不为空。
//   如果项目未加载，将错误提示写入 errMsg 并返回 false，调用者应直接返回该错误消息。
//【参数】: errMsg - 输出参数，当项目未加载时写入错误提示字符串
//【返回值】: bool —— true 表示已导入项目可继续操作，false 表示未导入项目
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
bool CmdHandler::requireProject(std::string& errMsg) const {
    if (!m_Project) {
        errMsg = "No project loaded. Use 'import <file>' first.";
        return false;
    }
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::depTypeToString
//【函数功能】: 将依赖类型枚举值转换为用户可读的双字母缩写字符串。
//   依赖类型定义了前后任务之间的时间约束关系：
//     FS (Finish-to-Start): 前置任务完成后后继任务才能开始 —— 最常见的依赖类型
//     SS (Start-to-Start):  前置任务开始后后继任务才能开始
//     FF (Finish-to-Finish): 前置任务完成后后继任务才能完成
//     SF (Start-to-Finish):  前置任务开始后后继任务才能完成
//【参数】: t - 输入参数，DependencyType 枚举值
//【返回值】: std::string —— 类型缩写字符串（"FS"/"SS"/"FF"/"SF"），未知类型返回 "??"
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::depTypeToString(DependencyType t) const {
    switch (t) {
    case DependencyType::FS: return "FS";
    case DependencyType::SS: return "SS";
    case DependencyType::FF: return "FF";
    case DependencyType::SF: return "SF";
    default: return "??";
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::recalcCPM
//【函数功能】: CPM 重算统一入口。先验证项目合法性，再执行前向/后向传播与关键路径生成。
//   所有改变项目结构或任务工期的操作（增删依赖、删除任务、修改工期等）都必须调用本方法，
//   以保证 CPM 时间参数始终与当前模型一致。
//【参数】: proj - 输入参数，目标项目
//【返回值】: void
//【开发者及日期】: 罗江明，20260805
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
void CmdHandler::recalcCPM(Project& proj) {
    proj.validate();
    proj.forwardPropagation();
    proj.backwardPropagation();
    proj.genCriticalPath();
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::neighborIndices
//【函数功能】: 计算指定任务的前驱或后继任务的容器索引列表（要求 2.3.4）。
//   通过遍历依赖容器，找出所有与指定任务存在前后置关系的其他任务。
//【参数】: taskIdx - 输入参数，任务索引；predecessors - 输入参数，true 取前驱，false 取后继
//【返回值】: std::vector<size_t> —— 相关任务的容器索引列表（按依赖容器顺序）
//【开发者及日期】: 罗江明，20260805
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::vector<size_t> CmdHandler::neighborIndices(size_t taskIdx, bool predecessors) const {
    std::vector<size_t> result;
    Task* self = m_Project->getTask(taskIdx);
    if (self == nullptr) return result;

    // 建立 Task 指针 → 容器索引 的映射
    std::unordered_map<const Task*, size_t> idxOf;
    for (size_t i = 0; i < m_Project->tasks.size(); ++i) {
        idxOf[m_Project->tasks[i].get()] = i;
    }

    for (const auto& dep : m_Project->dependencies) {
        Task* other = nullptr;
        if (predecessors && dep.getSuc() == self) {
            other = dep.getPre();
        } else if (!predecessors && dep.getPre() == self) {
            other = dep.getSuc();
        }
        if (other != nullptr) {
            const auto it = idxOf.find(other);
            if (it != idxOf.end()) result.push_back(it->second);
        }
    }
    return result;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::taskDetail
//【函数功能】: 生成指定任务的详情文本，列出该任务的所有前驱与后继（含容器索引和名称，要求 2.3.4）。
//【参数】: idx - 输入参数，任务索引（调用方需保证其有效）
//【返回值】: std::string —— 详情文本
//【开发者及日期】: 罗江明，20260805
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::taskDetail(size_t idx) const {
    std::ostringstream oss;
    const auto& t = m_Project->tasks[idx];
    oss << "Task [" << idx << "] '" << t->name
        << "' duration=" << t->getDuration() << "\n";

    const std::vector<size_t> preds = neighborIndices(idx, true);
    oss << "  Predecessors: ";
    if (preds.empty()) {
        oss << "(none)";
    } else {
        for (size_t k = 0; k < preds.size(); ++k) {
            if (k > 0) oss << ", ";
            oss << preds[k] << ":" << m_Project->tasks[preds[k]]->name;
        }
    }
    oss << "\n";

    const std::vector<size_t> sucs = neighborIndices(idx, false);
    oss << "  Successors: ";
    if (sucs.empty()) {
        oss << "(none)";
    } else {
        for (size_t k = 0; k < sucs.size(); ++k) {
            if (k > 0) oss << ", ";
            oss << sucs[k] << ":" << m_Project->tasks[sucs[k]]->name;
        }
    }
    return oss.str();
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::normalizeCommand
//【函数功能】: 将命令别名归一化为规范命令名，支持常见的行业 CLI 简写约定。
//   例如：h/?/-h/--help→help，ls/l→list，del/rm/remove/d→delete，q/quit→exit 等。
//   若输入不是已知别名，原样返回（由调用者报告未知命令）。
//【参数】: cmd - 输入参数，原始命令名（CmdReader 已统一为小写）
//【返回值】: std::string —— 规范命令名或原样输入
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::normalizeCommand(const std::string& cmd) const {
    if (cmd == "h" || cmd == "?" || cmd == "-h" || cmd == "--help") return "help";
    if (cmd == "i" || cmd == "imp")                      return "import";
    if (cmd == "x" || cmd == "exp" || cmd == "e")        return "export";
    if (cmd == "ls" || cmd == "l")                       return "list";
    if (cmd == "del" || cmd == "rm" || cmd == "remove" || cmd == "d")
                                                          return "delete";
    if (cmd == "a")                                      return "add";
    if (cmd == "s")                                      return "set";
    if (cmd == "alloc" || cmd == "al")                   return "allocate";
    if (cmd == "q" || cmd == "quit")                     return "exit";
    return cmd; // 未知命令原样返回，交由 execute 报错
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::normalizeEntityType
//【函数功能】: 将实体类型参数归一化为规范单数名（task/resource/dependency/milestone/info）。
//   兼容多种书写形式（大小写不敏感）：
//     task(s):    task, tasks, t, -t, --task, --tasks, ts
//     resource:   resource, resources, r, -r, --resource, --resources, res
//     dependency: dependency, dependencies, d, -d, --dependency, --dependencies, deps
//     milestone:  milestone, m, -m, --milestone, ms
//     info:       info, i, -i, --info, in
//   供 list/add/delete 命令统一复用；未知输入原样返回。
//【参数】: s - 输入参数，原始类型字符串
//【返回值】: std::string —— 规范单数名或原样输入
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::normalizeEntityType(const std::string& s) const {
    // 统一转小写，实现大小写不敏感匹配
    std::string key = s;
    std::transform(key.begin(), key.end(), key.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (key == "task" || key == "tasks" || key == "t" || key == "-t" ||
        key == "--task" || key == "--tasks" || key == "ts")
        return "task";
    if (key == "resource" || key == "resources" || key == "r" || key == "-r" ||
        key == "--resource" || key == "--resources" || key == "res")
        return "resource";
    if (key == "dependency" || key == "dependencies" || key == "d" || key == "-d" ||
        key == "--dependency" || key == "--dependencies" || key == "deps")
        return "dependency";
    if (key == "milestone" || key == "m" || key == "-m" ||
        key == "--milestone" || key == "ms")
        return "milestone";
    if (key == "info" || key == "i" || key == "-i" || key == "--info" || key == "in")
        return "info";
    return s; // 未知类型原样返回，交由调用者处理
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::normalizeSetProperty
//【函数功能】: 将 set 命令的属性名归一化为规范名（name/duration）。
//   兼容多种书写形式（大小写不敏感）：
//     name:     name, n, -n, --name
//     duration: duration, dur, d, -d, --duration
//   未知输入原样返回。
//【参数】: s - 输入参数，原始属性字符串
//【返回值】: std::string —— 规范属性名或原样输入
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::normalizeSetProperty(const std::string& s) const {
    std::string key = s;
    std::transform(key.begin(), key.end(), key.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (key == "name" || key == "n" || key == "-n" || key == "--name")
        return "name";
    if (key == "duration" || key == "dur" || key == "d" || key == "-d" ||
        key == "--duration")
        return "duration";
    return s;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::parseDependencyType
//【函数功能】: 解析依赖类型字符串为 DependencyType 枚举，支持大小写不敏感及长名/缩写。
//   FS: fs / f-s / finish-start / finishstart
//   SS: ss / s-s / start-start / startstart
//   FF: ff / f-f / finish-finish / finishfinish
//   SF: sf / s-f / start-finish / startfinish
//【参数】: s - 输入参数，依赖类型字符串；out - 输出参数，解析得到的枚举值
//【返回值】: bool —— true 表示解析成功，false 表示无法识别
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
bool CmdHandler::parseDependencyType(const std::string& s, DependencyType& out) const {
    std::string key = s;
    std::transform(key.begin(), key.end(), key.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (key == "fs" || key == "f-s" || key == "finish-start" || key == "finishstart") {
        out = DependencyType::FS; return true;
    }
    if (key == "ss" || key == "s-s" || key == "start-start" || key == "startstart") {
        out = DependencyType::SS; return true;
    }
    if (key == "ff" || key == "f-f" || key == "finish-finish" || key == "finishfinish") {
        out = DependencyType::FF; return true;
    }
    if (key == "sf" || key == "s-f" || key == "start-finish" || key == "startfinish") {
        out = DependencyType::SF; return true;
    }
    return false;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::handleHelp
//【函数功能】: 处理 help 命令，显示系统帮助信息。
//   当不带参数时：列出所有可用命令及其简写的简要说明
//   当带子命令名时：显示该命令的详细用法、示例与简写（支持命令别名，如 help ls）
//   支持查询的子命令：import, export, list, add, delete, set, allocate（均支持别名）
//【参数】: args - 输入参数，可选的子命令名（如 "list"/"ls", "add"/"a" 等），为空则显示总览
//【返回值】: std::string —— 格式化的帮助文本
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::handleHelp(const std::vector<std::string>& args) {
    if (args.empty()) {
        return
            "Available commands (alias in brackets):\n"
            "  help [h]                     Show this message\n"
            "  help <cmd>                   Show help for a command\n"
            "  import [i] <file> [opts]     Import a project file (format auto-detect)\n"
            "  export [x] <file> [opts]     Export current project (format auto-detect)\n"
            "  list [ls] <target>           List project data\n"
            "  add [a] <type> ...           Add task/milestone/resource/dependency\n"
            "  delete [del|rm] <type> <idx> Delete task/resource/dependency\n"
            "  set [s] <prop> <idx> <val>   Set task name/duration\n"
            "  allocate [alloc] <t> <r> <n> Allocate resource to task\n"
            "  exit [q]                     Quit the program\n"
            "\nIO options (import/export): --format <fmt>|-f <fmt> set format,\n"
            "  --list-formats list supported formats (e.g. 'import --list-formats').\n"
            "\nTargets (list/add/delete): task [t|-t] | resource [r|-r] |\n"
            "  dependency [d|-d] | milestone [m|-m] | info [i|-i]\n"
            "Set properties: name [n|-n] | duration [dur|-d]\n"
            "Dependency types: FS | SS | FF | SF  (case-insensitive; long forms:\n"
            "  finish-start / start-start / finish-finish / start-finish)\n"
            "Use list (ls) to see current indices.";
    }

    // 支持命令简写：help ls 与 help list 等价
    const std::string sub = normalizeCommand(args[0]);
    if (sub == "import") {
        return "import [i] <filepath> [--format <fmt>|-f <fmt>] [--list-formats]\n"
               "  Import a project file. Format is auto-detected from the extension,\n"
               "  or explicitly selected with --format <fmt> (e.g. --format ppm).\n"
               "  Example: import test/test.ppm  (or: i test/test.ppm)\n"
               "  Example: import data.ppm --format ppm\n"
               "  Example: import --list-formats";
    }
    if (sub == "export") {
        return "export [x] <filepath> [--format <fmt>|-f <fmt>] [--list-formats]\n"
               "  Export current project. Format is auto-detected from the extension,\n"
               "  or explicitly selected with --format <fmt> (e.g. --format ppm).\n"
               "  Example: export output.ppm  (or: x output.ppm)\n"
               "  Example: export output.ppm --format ppm\n"
               "  Example: export --list-formats";
    }
    if (sub == "list") {
        return "list [ls] <target>\n"
               "  list tasks [ls -t]         Show all tasks with indices\n"
               "  list resources [ls -r]     Show all resources with indices\n"
               "  list dependencies [ls -d]  Show all dependencies\n"
               "  list info [ls -i]          Show project summary & CPM results\n"
               "  Target aliases: task(t,-t) resource(r,-r) dependency(d,-d) info(i,-i)";
    }
    if (sub == "add") {
        return "add [a] <type> ...\n"
               "  add task <name> <duration>              (a -t ...)\n"
               "  add milestone <name>                    (a -m ...)\n"
               "  add resource <name> <unitcost>          (a -r ...)\n"
               "  add dependency <pre> <suc> <type> <lag> (a -d ...)";
    }
    if (sub == "delete") {
        return "delete [del|rm] <type> <index>\n"
               "  delete task <index>       (del -t 0)\n"
               "  delete resource <index>   (del -r 0)\n"
               "  delete dependency <index> (del -d 0)";
    }
    if (sub == "set") {
        return "set [s] <property> <index> <value>\n"
               "  set name <index> <newName>     (s -n 0 \"New Name\")\n"
               "  set duration <index> <newDur>  (s -d 0 5)\n"
               "  (Setting duration to 0 converts task to milestone)";
    }
    if (sub == "allocate") {
        return "allocate [alloc] <taskIndex> <resourceIndex> <amount>\n"
               "  Allocate a resource to a task.\n"
               "  Cannot allocate to milestone tasks.\n"
               "  Example: allocate 0 0 2  (or: alloc 0 0 2)";
    }
    return "No detailed help for '" + args[0] + "'. Type 'help' to see all commands.";
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::handleImport
//【函数功能】: 处理 import 命令，从数据文件导入项目数据并自动完成验证与 CPM 计算。
//   格式识别：通过文件扩展名自动识别格式，也可用 --format <fmt>（或 -f）显式指定；
//   通过 IoFormatRegistry 注册表创建对应的导入器（策略 + 工厂模式），
//   新增格式只需在注册表中注册，无需改动本函数。
//   执行流程：
//     1. 解析参数（<file> / --format / --list-formats）
//     2. 通过注册表确定格式并创建导入器
//     3. 导入器解析文件并填充新的 Project
//     4. 调用 validate() 检查项目合法性（环路检测、孤儿任务等）
//     5. 执行前向传播（forward propagation）计算 ES/EF
//     6. 执行后向传播（backward propagation）计算 LS/LF
//     7. 生成关键路径（critical path）
//     8. 替换当前项目（如果之前已导入过项目，旧项目将被释放）
//   如果导入失败或文件为空，不会替换当前项目。
//【参数】: args - 输入参数，args[0] 为文件路径；可选 --format <fmt>、--list-formats
//【返回值】: std::string —— 导入结果摘要，包括项目名称、任务数、资源数、总工期、关键路径等
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::handleImport(const std::vector<std::string>& args) {
    // ---- 解析参数：<file> [--format <fmt>|-f <fmt>] [--list-formats] ----
    std::string file, fmt, errMsg;
    bool bList = false;
    if (!parseIoArgs(args, file, fmt, bList, errMsg)) {
        return "Usage: import <filepath> [--format <fmt>]\n"
               "       import --list-formats\n"
               + errMsg;
    }

    // ---- 获取标准格式注册表（当前内置 ppm） ----
    IoFormatRegistry registry = IoFormatRegistry::createStandard();

    // ---- --list-formats：列出支持的格式 ----
    if (bList) {
        return formatListOutput(registry);
    }

    if (file.empty()) {
        return "Usage: import <filepath> [--format <fmt>]\n"
               "  Format is auto-detected from the file extension.\n"
               "  Supported: ppm (see 'import --list-formats').";
    }

    // ---- 确定格式：显式 --format 优先，否则按扩展名自动识别 ----
    const std::string format = fmt.empty() ? registry.resolveFormat(file) : fmt;
    if (!registry.hasImporter(format)) {
        const std::string shown = fmt.empty() ? extractFileExtension(file) : fmt;
        return "Unsupported import format: '" + shown + "'.\n"
               "  Supported: ppm (see 'import --list-formats').";
    }

    // ---- 步骤 1：通过注册表创建导入器并解析文件 ----
    auto importer = registry.createImporter(format);
    auto newProj = std::make_unique<Project>("ImportedProject");
    importer->import(*newProj, file);

    // ---- 步骤 2：检查是否成功导入（至少需要一个任务） ----
    if (newProj->tasks.empty()) {
        return "Import failed or file is empty: " + file;
    }

    // ---- 步骤 3：验证项目结构（环路检测、连通性检查等） ----
    if (!newProj->validate()) {
        return "Warning: imported project is invalid (may have cycles or orphan tasks).\n"
               "Some features may not work correctly until the project is fixed.";
    }

    // ---- 步骤 4：执行 CPM（关键路径法）全套计算 ----
    // 前向传播：从起始任务开始，计算每个任务的最早开始(ES)和最早完成(EF)时间
    // 后向传播：从终止任务倒推，计算每个任务的最晚开始(LS)和最晚完成(LF)时间
    // 关键路径：找出所有 ES==LS 的任务（浮动时间为零），它们构成项目的关键路径
    recalcCPM(*newProj);

    // ---- 步骤 5：替换当前项目（旧项目由 unique_ptr 自动释放） ----
    m_Project = std::move(newProj);

    std::ostringstream oss;
    oss << "Project imported successfully (format: " << format << ").\n"
        << "  Name: " << m_Project->projectName << "\n"
        << "  Tasks: " << m_Project->tasks.size() << "\n"
        << "  Resources: " << m_Project->resources.size() << "\n"
        << "  Dependencies: " << m_Project->dependencies.size() << "\n"
        << "  Total Duration: " << m_Project->totalDuration << "\n"
        << "  Valid: " << (m_Project->isValid ? "Yes" : "No") << "\n"
        << "  Critical Path: ";
    for (size_t i = 0; i < m_Project->criticalPath.size(); ++i) {
        if (i > 0) oss << " -> ";
        oss << "\"" << m_Project->criticalPath[i]->name << "\"";
    }
    oss << "\n\nUse 'list tasks' to see task details.";
    return oss.str();
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::handleExport
//【函数功能】: 处理 export 命令，将当前项目数据导出为指定格式文件。
//   格式识别：通过文件扩展名自动识别格式，也可用 --format <fmt>（或 -f）显式指定；
//   通过 IoFormatRegistry 注册表创建对应的导出器（策略 + 工厂模式），
//   将内存中的项目对象（任务、资源、依赖关系、分配信息等）序列化到目标文件。
//【参数】: args - 输入参数，args[0] 为目标文件路径；可选 --format <fmt>、--list-formats
//【返回值】: std::string —— 导出结果消息，包含输出文件路径与格式
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::handleExport(const std::vector<std::string>& args) {
    std::string errMsg;
    if (!requireProject(errMsg)) return errMsg;

    // ---- 解析参数：<file> [--format <fmt>|-f <fmt>] [--list-formats] ----
    std::string file, fmt, pErr;
    bool bList = false;
    if (!parseIoArgs(args, file, fmt, bList, pErr)) {
        return "Usage: export <filepath> [--format <fmt>]\n"
               "       export --list-formats\n"
               + pErr;
    }

    // ---- 获取标准格式注册表（当前内置 ppm） ----
    IoFormatRegistry registry = IoFormatRegistry::createStandard();

    // ---- --list-formats：列出支持的格式 ----
    if (bList) {
        return formatListOutput(registry);
    }

    if (file.empty()) {
        return "Usage: export <filepath> [--format <fmt>]\n"
               "  Format is auto-detected from the file extension.\n"
               "  Supported: ppm (see 'export --list-formats').";
    }

    // ---- 确定格式：显式 --format 优先，否则按扩展名自动识别 ----
    const std::string format = fmt.empty() ? registry.resolveFormat(file) : fmt;
    if (!registry.hasExporter(format)) {
        const std::string shown = fmt.empty() ? extractFileExtension(file) : fmt;
        return "Unsupported export format: '" + shown + "'.\n"
               "  Supported: ppm (see 'export --list-formats').";
    }

    // ---- 通过注册表创建导出器并写出 ----
    auto exporter = registry.createExporter(format);
    m_Project->exportTo(*exporter, file);
    return "Project exported to: " + file + " (format: " + format + ").";
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::handleList
//【函数功能】: 处理 list 命令，按指定类型格式化输出项目数据。
//   类型支持简写：tasks→-t、resources→-r、dependencies→-d、info→-i。
//   支持四种列表模式：
//     tasks        —— 列出所有任务，含 CPM 时间参数（ES/EF/LS/LF）、类型（T=任务/M=里程碑）、资源分配
//     resources    —— 列出所有资源及其单位成本
//     dependencies —— 列出所有依赖关系（前置/后继/类型/滞后量）
//     info（默认） —— 显示项目摘要：基本信息 + 关键路径 + 各任务浮动时间（Float/Slack）
//   列表项的索引号可直接用于 delete、set、allocate 等命令。
//【参数】: args - 输入参数，args[0] 为列表类型（tasks/resources/dependencies/info），默认 info
//【返回值】: std::string —— 格式化表格文本或摘要信息
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::handleList(const std::vector<std::string>& args) {
    std::string errMsg;
    if (!requireProject(errMsg)) return errMsg;

    // 归一化列表类型（支持简写：-t/-r/-d/-i 等），未知类型默认展示 info
    std::string what = args.empty() ? "info" : normalizeEntityType(args[0]);

    if (what == "task") {
        if (m_Project->tasks.empty()) return "No tasks.";

        // ---- 指定任务详情：列出该任务的前驱/后继（要求 2.3.4） ----
        if (args.size() >= 2) {
            size_t idx;
            try {
                idx = static_cast<size_t>(std::stoull(args[1]));
            } catch (...) {
                return "Invalid task index: " + args[1];
            }
            if (idx >= m_Project->tasks.size())
                return "Task index out of range: " + std::to_string(idx);
            return taskDetail(idx);
        }

        std::ostringstream oss;
        // ---- 输出表头：Idx(索引), Name(任务名), Dur(工期), ES(最早开始),
        //                  EF(最早完成), LS(最晚开始), LF(最晚完成), Type(类型),
        //                  Pre(前驱索引), Suc(后继索引), Allocations(资源分配)
        //                  （要求 2.3.1 显示前后置任务列表） ----
        oss << std::left << std::setw(4)  << "Idx"
            << std::setw(16) << "Name"
            << std::setw(5)  << "Dur"
            << std::setw(5)  << "ES"
            << std::setw(5)  << "EF"
            << std::setw(5)  << "LS"
            << std::setw(5)  << "LF"
            << std::setw(5)  << "Type"
            << std::setw(10) << "Pre"
            << std::setw(10) << "Suc"
            << "Allocations\n";
        oss << std::string(70, '-') << "\n";

        for (size_t i = 0; i < m_Project->tasks.size(); ++i) {
            const auto& t = m_Project->tasks[i];
            // 使用 dynamic_cast 判断是普通任务还是里程碑
            const char* type =
                dynamic_cast<const MilestoneTask*>(t.get()) ? "M" : "T";

            // 前驱/后继索引列表（逗号分隔）
            std::string pre;
            std::string suc;
            {
                const std::vector<size_t> preds = neighborIndices(i, true);
                for (size_t k = 0; k < preds.size(); ++k) {
                    if (k > 0) pre += ",";
                    pre += std::to_string(preds[k]);
                }
            }
            {
                const std::vector<size_t> sucs = neighborIndices(i, false);
                for (size_t k = 0; k < sucs.size(); ++k) {
                    if (k > 0) suc += ",";
                    suc += std::to_string(sucs[k]);
                }
            }

            oss << std::left << std::setw(4)  << i
                << std::setw(16) << t->name
                << std::setw(5)  << t->getDuration()
                << std::setw(5)  << t->es
                << std::setw(5)  << t->ef
                << std::setw(5)  << t->ls
                << std::setw(5)  << t->lf
                << std::setw(5)  << type
                << std::setw(10) << pre
                << std::setw(10) << suc;

            // 如果是普通任务且有资源分配，则展示分配详情
            auto* bt = dynamic_cast<const BasicTask*>(t.get());
            if (bt && !bt->allocations.empty()) {
                oss << "  [";
                for (size_t j = 0; j < bt->allocations.size(); ++j) {
                    if (j > 0) oss << ", ";
                    const auto& a = bt->allocations[j];
                    oss << a.getResource()->getName() << "x" << a.getAmount();
                }
                oss << "]";
            }
            oss << "\n";
        }
        return oss.str();
    }

    if (what == "resource") {
        if (m_Project->resources.empty()) return "No resources.";

        std::ostringstream oss;
        oss << std::left << std::setw(4)  << "Idx"
            << std::setw(20) << "Name"
            << "Unit Cost\n";
        oss << std::string(40, '-') << "\n";

        for (size_t i = 0; i < m_Project->resources.size(); ++i) {
            const auto& r = m_Project->resources[i];
            oss << std::left << std::setw(4)  << i
                << std::setw(20) << r.getName()
                << std::fixed << std::setprecision(2) << r.getUnicost()
                << "\n";
        }
        return oss.str();
    }

    if (what == "dependency") {
        if (m_Project->dependencies.empty()) return "No dependencies.";

        std::ostringstream oss;
        oss << std::left << std::setw(4)  << "Idx"
            << std::setw(14) << "Pre"
            << std::setw(14) << "Suc"
            << std::setw(5)  << "Type"
            << "Lag\n";
        oss << std::string(50, '-') << "\n";

        for (size_t i = 0; i < m_Project->dependencies.size(); ++i) {
            const auto& d = m_Project->dependencies[i];
            std::string preName = d.getPre() ? d.getPre()->name : "?";
            std::string sucName = d.getSuc() ? d.getSuc()->name : "?";
            oss << std::left << std::setw(4)  << i
                << std::setw(14) << preName
                << std::setw(14) << sucName
                << std::setw(5)  << depTypeToString(d.getType())
                << d.getLag() << "\n";
        }
        return oss.str();
    }

    // ---- list info / default：展示项目摘要 ----
    {
        std::ostringstream oss;
        oss << "Project: " << m_Project->projectName << "\n"
            << "Tasks: " << m_Project->tasks.size() << "\n"
            << "Resources: " << m_Project->resources.size() << "\n"
            << "Dependencies: " << m_Project->dependencies.size() << "\n"
            << "Total Duration: " << m_Project->totalDuration << "\n"
            << "Valid: " << (m_Project->isValid ? "Yes" : "No") << "\n";

        // 输出关键路径（由所有浮动时间为 0 的任务组成的路径）
        if (!m_Project->criticalPath.empty()) {
            oss << "Critical Path: ";
            for (size_t i = 0; i < m_Project->criticalPath.size(); ++i) {
                if (i > 0) oss << " -> ";
                oss << "\"" << m_Project->criticalPath[i]->name << "\"";
            }
            oss << "\n";
        }

        // 列出各任务的浮动时间（Float = LS - ES）
        // 浮动时间为 0 表示该任务位于关键路径上，任何延误都会影响项目总工期
        oss << "\nTask Float (slack):\n";
        for (size_t i = 0; i < m_Project->tasks.size(); ++i) {
            const auto& t = m_Project->tasks[i];
            int flt = t->ls - t->es;
            oss << "  [" << i << "] " << t->name << ": "
                << flt << (flt == 0 ? " (CRITICAL)" : "") << "\n";
        }
        return oss.str();
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::handleDelete
//【函数功能】: 处理 delete/remove 命令，按索引删除任务、资源或依赖关系。
//   类型支持简写：task→-t、resource→-r、dependency→-d；命令支持 del/rm。
//   删除策略因类型而异：
//     - 删除任务：会级联删除与之相关的所有依赖关系和资源分配，然后重算 CPM
//     - 删除资源：会级联删除该资源的所有分配记录
//     - 删除依赖：仅删除依赖关系本身，然后重算 CPM
//   删除操作不可撤销，请在执行前使用 list 命令确认索引正确。
//【参数】: args - 输入参数，args[0] 为删除类型（task/resource/dependency），args[1] 为索引号
//【返回值】: std::string —— 删除结果文本，失败时包含错误原因
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::handleDelete(const std::vector<std::string>& args) {
    std::string errMsg;
    if (!requireProject(errMsg)) return errMsg;

    if (args.size() < 2) {
        return "Usage: delete <task|resource|dependency> <index>\n"
               "Example: delete task 0";
    }

    // ---- 归一化删除类型（支持简写：-t/-r/-d 等） ----
    const std::string what = normalizeEntityType(args[0]);
    // ---- 解析索引：使用 stoull 支持大索引，然后截断为 size_t ----
    size_t idx;
    try {
        idx = static_cast<size_t>(std::stoull(args[1]));
    } catch (...) {
        return "Invalid index: " + args[1];
    }

    // ---- 按类型执行删除 ----
    if (what == "task") {
        if (!m_Project->removeTask(idx))
            return "Failed to delete task at index " + std::to_string(idx) + ".";
        // 任务删除会级联删除相关依赖和分配，必须重算 CPM
        recalcCPM(*m_Project);
        return "Task [" + std::to_string(idx) + "] deleted. CPM recalculated.";
    }

    if (what == "resource") {
        if (!m_Project->removeResource(idx))
            return "Failed to delete resource at index " + std::to_string(idx) + ".";
        // 资源删除会级联清除该资源的所有分配记录
        return "Resource [" + std::to_string(idx) + "] and its allocations deleted.";
    }

    if (what == "dependency") {
        if (!m_Project->removeDependency(idx))
            return "Failed to delete dependency at index " + std::to_string(idx) + ".";
        // 依赖关系的变化会影响任务的时间安排，必须重算 CPM
        recalcCPM(*m_Project);
        return "Dependency [" + std::to_string(idx) + "] deleted. CPM recalculated.";
    }

    return "Unknown delete target: '" + what +
           "'. Use: task, resource, or dependency.";
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::handleAdd
//【函数功能】: 处理 add 命令，向当前项目中添加新实体。
//   类型支持简写：task→-t、milestone→-m、resource→-r、dependency→-d。
//   支持四种添加模式：
//     task <name> <duration>         —— 添加一个 BasicTask（工期 > 0）
//     milestone <name>               —— 添加一个 MilestoneTask（工期恒为 0）
//     resource <name> <unitcost>     —— 添加一个资源
//     dependency <pre> <suc> <type> <lag> —— 添加一个依赖关系，添加后自动重算 CPM
//   约束规则：
//     - 任务工期必须 > 0，否则应使用 milestone 子命令
//     - 添加依赖时会进行环路检测，防止形成循环依赖
//     - 索引号基于添加前当前列表的大小确定
//【参数】: args - 输入参数，args[0] 为添加类型，后续参数根据类型而定
//【返回值】: std::string —— 添加结果文本，包含新实体的索引号
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::handleAdd(const std::vector<std::string>& args) {
    std::string errMsg;
    if (!requireProject(errMsg)) return errMsg;

    if (args.empty()) {
        return "Usage: add <task|milestone|resource|dependency> ...\n"
               "  add task <name> <duration>\n"
               "  add milestone <name>\n"
               "  add resource <name> <unitcost>\n"
               "  add dependency <preIdx> <sucIdx> <FS|SS|FF|SF> <lag>";
    }

    // ---- 归一化添加类型（支持简写：-t/-m/-r/-d 等） ----
    const std::string what = normalizeEntityType(args[0]);

    if (what == "task") {
        if (args.size() < 3)
            return "Usage: add task <name> <duration>";

        std::string name = args[1];
        unsigned int dur;
        try {
            dur = static_cast<unsigned int>(std::stoull(args[2]));
        } catch (...) {
            return "Invalid duration: " + args[2];
        }
        if (dur == 0)
            return "Duration must be > 0 for a task. Use 'add milestone' for zero-duration tasks.";

        // 名称不可与已有任务重复（要求 2.3.3）
        if (!m_Project->addTask(std::make_unique<BasicTask>(name, dur))) {
            return "Failed to add task: name '" + name + "' already exists.";
        }
        return "Task '" + name + "' (duration=" + std::to_string(dur) +
               ") added at index " +
               std::to_string(m_Project->tasks.size() - 1) + ".";
    }

    if (what == "milestone") {
        if (args.size() < 2)
            return "Usage: add milestone <name>";

        // 名称不可与已有任务重复（要求 2.3.3）
        if (!m_Project->addTask(std::make_unique<MilestoneTask>(args[1]))) {
            return "Failed to add milestone: name '" + args[1] + "' already exists.";
        }
        return "Milestone '" + args[1] + "' added at index " +
               std::to_string(m_Project->tasks.size() - 1) + ".";
    }

    if (what == "resource") {
        if (args.size() < 3)
            return "Usage: add resource <name> <unitcost>";

        double cost;
        try {
            cost = std::stod(args[2]);
        } catch (...) {
            return "Invalid cost: " + args[2];
        }

        // 名称不可与已有资源重复（要求 2.3.10）
        if (!m_Project->addResource(args[1], cost)) {
            return "Failed to add resource: name '" + args[1] + "' already exists.";
        }
        return "Resource '" + args[1] + "' added at index " +
               std::to_string(m_Project->resources.size() - 1) + ".";
    }

    if (what == "dependency") {
        if (args.size() < 5)
            return "Usage: add dependency <preIdx> <sucIdx> <FS|SS|FF|SF> <lag>";

        // ---- 解析索引和滞后量 ----
        size_t preIdx, sucIdx;
        int lag;
        try {
            preIdx = static_cast<size_t>(std::stoull(args[1]));
            sucIdx = static_cast<size_t>(std::stoull(args[2]));
            lag    = std::stoi(args[4]);
        } catch (...) {
            return "Invalid index or lag value.";
        }

        // ---- 解析依赖类型字符串到枚举（大小写不敏感，支持长名/缩写） ----
        DependencyType dt;
        if (!parseDependencyType(args[3], dt)) {
            return "Unknown dependency type: '" + args[3] +
                   "'. Use FS, SS, FF, or SF (case-insensitive).";
        }

        // addDependency 内部包含环路检测，如果添加会形成环路则返回 false
        if (!m_Project->addDependency(preIdx, sucIdx, dt, lag)) {
            return "Failed to add dependency: "
                   "invalid indices or adding would create a cycle.";
        }

        // 依赖结构发生变化，重算 CPM 以更新所有任务的时间参数
        recalcCPM(*m_Project);

        return "Dependency added. CPM recalculated.";
    }

    return "Unknown add target: '" + what + "'.";
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::handleSet
//【函数功能】: 处理 set 命令，修改任务的属性值。
//   属性支持简写：name→-n、duration→-d。
//   支持两种属性修改：
//     name <index> <newName>     —— 重命名任务，保留原 CPM 时间参数和资源分配
//     duration <index> <newDur>  —— 修改任务工期，含自动类型转换：
//       • BasicTask 工期设为 0  → 自动转换为 MilestoneTask（分配信息被清除）
//       • MilestoneTask 工期设 >0 → 自动转换为 BasicTask
//       • BasicTask 工期改为正值  → 保留分配信息，更新工期并重算 CPM
//       • MilestoneTask 工期设为 0 → 无变化（里程碑工期恒为 0）
//   由于 Task 是不可变对象（immutable），修改通过"新建-替换"模式实现：
//   创建新的 Task 子类对象并复制原有数据，然后调用 replaceTask 替换。
//【参数】: args - 输入参数，args[0]=属性名(name/duration)，args[1]=任务索引，args[2]=新值
//【返回值】: std::string —— 修改结果文本，包含类型转换提示
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::handleSet(const std::vector<std::string>& args) {
    std::string errMsg;
    if (!requireProject(errMsg)) return errMsg;

    if (args.size() < 3) {
        return "Usage: set <name|duration> <taskIndex> <value>\n"
               "  set name 0 \"New Name\"\n"
               "  set duration 0 5";
    }

    // ---- 归一化属性名（支持简写：-n/-d 等） ----
    const std::string prop = normalizeSetProperty(args[0]);
    size_t idx;
    try {
        idx = static_cast<size_t>(std::stoull(args[1]));
    } catch (...) {
        return "Invalid task index: " + args[1];
    }

    Task* t = m_Project->getTask(idx);
    if (!t) return "Task index out of range: " + std::to_string(idx);

    // ---- 修改任务名称 ----
    if (prop == "name") {
        auto* bt = dynamic_cast<BasicTask*>(t);
        auto* mt = dynamic_cast<MilestoneTask*>(t);

        if (bt) {
            // 创建新的 BasicTask 并拷贝原任务的所有属性
            auto newTask = std::make_unique<BasicTask>(args[2], bt->getDuration());
            for (const auto& a : bt->allocations) {
                newTask->addAllocation(
                    const_cast<Resource*>(a.getResource()), a.getAmount());
            }
            newTask->setES(t->es); newTask->setEF(t->ef);
            newTask->setLS(t->ls); newTask->setLF(t->lf);
            m_Project->replaceTask(idx, std::move(newTask));
        } else if (mt) {
            auto newTask = std::make_unique<MilestoneTask>(args[2]);
            newTask->setES(t->es); newTask->setEF(t->ef);
            newTask->setLS(t->ls); newTask->setLF(t->lf);
            m_Project->replaceTask(idx, std::move(newTask));
        }
        return "Task [" + std::to_string(idx) + "] renamed to '" + args[2] + "'.";
    }

    // ---- 修改任务工期（含类型自动转换） ----
    if (prop == "duration") {
        unsigned int newDur;
        try {
            newDur = static_cast<unsigned int>(std::stoull(args[2]));
        } catch (...) {
            return "Invalid duration: " + args[2];
        }

        auto* bt = dynamic_cast<BasicTask*>(t);
        auto* mt = dynamic_cast<MilestoneTask*>(t);

        // 情况 1：BasicTask 工期改为 0 → 转换为 MilestoneTask
        // （分配信息被清除，因为里程碑不需要资源）
        if (bt && newDur == 0) {
            auto newTask = std::make_unique<MilestoneTask>(t->name);
            newTask->setES(t->es); newTask->setEF(t->ef);
            newTask->setLS(t->ls); newTask->setLF(t->lf);
            m_Project->replaceTask(idx, std::move(newTask));
            // 工期变为 0 会影响时间安排，必须重算 CPM
            recalcCPM(*m_Project);
            return "Task converted to milestone (duration=0, allocations removed). "
                   "CPM recalculated.";
        }

        // 情况 2：MilestoneTask 工期改为正值 → 转换为 BasicTask
        if (mt && newDur > 0) {
            auto newTask = std::make_unique<BasicTask>(t->name, newDur);
            newTask->setES(t->es); newTask->setEF(t->ef);
            newTask->setLS(t->ls); newTask->setLF(t->lf);
            m_Project->replaceTask(idx, std::move(newTask));
            // 工期由 0 变为正数会影响时间安排，必须重算 CPM
            recalcCPM(*m_Project);
            return "Milestone converted to task (duration=" +
                   std::to_string(newDur) + "). CPM recalculated.";
        }

        // 情况 3：BasicTask 工期改为另一个正值 → 保留分配，更新工期并重算 CPM
        if (bt && newDur > 0) {
            auto newTask = std::make_unique<BasicTask>(t->name, newDur);
            for (const auto& a : bt->allocations) {
                newTask->addAllocation(
                    const_cast<Resource*>(a.getResource()), a.getAmount());
            }
            newTask->setES(t->es); newTask->setEF(t->ef);
            newTask->setLS(t->ls); newTask->setLF(t->lf);
            m_Project->replaceTask(idx, std::move(newTask));

            // 工期变化影响整个项目的时间安排，必须重算 CPM
            recalcCPM(*m_Project);

            return "Task duration changed to " + std::to_string(newDur) +
                   ". CPM recalculated.";
        }

        // 情况 4：MilestoneTask 工期设为 0 → 无变化
        return "Milestone duration is always 0 and cannot be changed.";
    }

    return "Unknown property: '" + prop + "'. Use 'name' or 'duration'.";
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdHandler::handleAllocate
//【函数功能】: 处理 allocate 命令，为指定任务分配资源。
//   命令支持简写：allocate→alloc。
//   将一定数量的资源分配给某个任务，记录在任务的 allocations 列表中。
//   约束规则：
//     - 任务必须是 BasicTask（里程碑任务不能分配资源，因为工期为 0 无需资源）
//     - 资源索引和任务索引必须有效
//     - 分配数量必须 > 0
//   分配记录用于成本核算和资源管理，在 list tasks 输出中可以看到每个任务的资源分配情况。
//【参数】: args - 输入参数，args[0]=任务索引，args[1]=资源索引，args[2]=分配数量
//【返回值】: std::string —— 分配结果文本，失败时列出可能的原因
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdHandler::handleAllocate(const std::vector<std::string>& args) {
    std::string errMsg;
    if (!requireProject(errMsg)) return errMsg;

    if (args.size() < 3) {
        return "Usage: allocate <taskIndex> <resourceIndex> <amount>\n"
               "Example: allocate 0 0 2";
    }

    size_t taskIdx, resIdx;
    unsigned int amount;
    try {
        taskIdx = static_cast<size_t>(std::stoull(args[0]));
        resIdx  = static_cast<size_t>(std::stoull(args[1]));
        amount  = static_cast<unsigned int>(std::stoull(args[2]));
    } catch (...) {
        return "Invalid index or amount.";
    }

    if (!m_Project->addAllocation(taskIdx, resIdx, amount)) {
        return "Failed to allocate. Check:\n"
               "  - Task index is valid\n"
               "  - Resource index is valid\n"
               "  - Task is not a milestone (milestones cannot have resources)\n"
               "  - Amount > 0";
    }

    const auto& t = m_Project->tasks[taskIdx];
    return "Allocated " + std::to_string(amount) + " unit(s) of '" +
           m_Project->resources[resIdx].getName() + "' to task '" +
           t->name + "'.";
}