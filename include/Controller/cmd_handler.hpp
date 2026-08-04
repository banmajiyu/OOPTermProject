//-------------------------------------------------------------------------------------------------------------------
//【文件名】: cmd_handler.hpp
//【功能模块和目的】: 命令调度器（Controller 层）声明。接收 View 的命令并翻译为 Model 操作。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现全部交互命令
//-------------------------------------------------------------------------------------------------------------------
#ifndef CMD_HANDLER_HPP
#define CMD_HANDLER_HPP

#include <string>
#include <vector>
#include <memory>
#include "Entity/project.hpp"

class IoFormatRegistry;

//-------------------------------------------------------------------------------------------------------------------
//【类名】: CmdHandler
//【功能】: 命令调度器（Controller 层）。接收来自 View 的命令，翻译为 Model 操作，返回响应字符串。
//         不负责业务规则判断——业务规则由 Project 的方法保证。
//         采用单例模式（作业要求 3.9：控制器类任何情况只能产生 1 个对象实例），
//         唯一实例经静态方法 GetInstance() 获得。
//【接口说明】：
//   GetInstance()      : 获取全局唯一实例（单例）
//   execute(cmd, args) : 执行一条命令，返回响应字符串
//   所有命令与参数均支持简写（alias），如 help→h、list→ls、task→-t，详见 handleHelp() 输出。
//   import/export 通过 IoFormatRegistry 格式注册表按扩展名识别或 --format 指定格式（当前内置 ppm）。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现全部交互命令；
//             20260804 私有成员加 m_ 前缀、新增命令/参数简写、导入导出支持格式注册表；
//             20260805 单例化（要求 3.9）、消除自由函数（要求 3.1）、补齐唯一性检查与 list 前驱后继、
//                       统一 CPM 重算入口
//-------------------------------------------------------------------------------------------------------------------
class CmdHandler {
private:
    std::unique_ptr<Project> m_Project;    //当前项目（所有权归 CmdHandler）
    bool                     m_bShouldExit;  //退出标志

    // 单例模式：构造函数私有，禁止拷贝（要求 3.9）
    CmdHandler();
    CmdHandler(const CmdHandler&) = delete;
    CmdHandler& operator=(const CmdHandler&) = delete;

    // ── 子命令分发 ──
    std::string handleHelp(const std::vector<std::string>& args);
    std::string handleImport(const std::vector<std::string>& args);
    std::string handleExport(const std::vector<std::string>& args);
    std::string handleList(const std::vector<std::string>& args);
    std::string handleDelete(const std::vector<std::string>& args);
    std::string handleAdd(const std::vector<std::string>& args);
    std::string handleSet(const std::vector<std::string>& args);
    std::string handleAllocate(const std::vector<std::string>& args);

    // ── 辅助 ──
    bool requireProject(std::string& errMsg) const;
    std::string depTypeToString(DependencyType t) const;

    // ── CPM 重算统一入口 ──
    void recalcCPM(Project& proj);

    // ── 任务前驱/后继（要求 2.3.4） ──
    // 返回指定任务的前驱（predecessors==true）或后继（false）的容器索引列表
    std::vector<size_t> neighborIndices(size_t taskIdx, bool predecessors) const;
    // 生成指定任务的详情文本（含前驱/后继的索引与名称）
    std::string taskDetail(size_t idx) const;

    // ── 导入/导出参数解析与格式输出（静态辅助，要求 3.1 无自由函数） ──
    // 提取文件路径的扩展名（最后一个 '.' 之后的部分）
    static std::string extractFileExtension(const std::string& file);
    // 解析 import/export 参数：<file> / --format <fmt> / --list-formats
    static bool parseIoArgs(const std::vector<std::string>& args,
                            std::string& outFile, std::string& outFormat,
                            bool& bListFormats, std::string& errMsg);
    // 生成已注册格式的说明文本
    static std::string formatListOutput(const IoFormatRegistry& registry);

    // ── 命令/参数简写（alias）解析 ──
    // 将命令别名归一化为规范命令名（未知别名原样返回）
    std::string normalizeCommand(const std::string& cmd) const;
    // 将实体类型别名（task/resource/dependency/milestone/info 及其简写）归一化为规范单数名
    std::string normalizeEntityType(const std::string& s) const;
    // 将 set 属性别名（name/duration 及其简写）归一化为规范名
    std::string normalizeSetProperty(const std::string& s) const;
    // 解析依赖类型字符串（大小写不敏感，支持长名/缩写），成功返回 true 并写入 out
    bool parseDependencyType(const std::string& s, DependencyType& out) const;

public:
    ~CmdHandler() = default;

    /// 获取全局唯一实例（单例模式，要求 3.9）
    static CmdHandler& GetInstance();

    /// 执行命令，返回要显示给用户的字符串。
    /// 返回空字符串表示仅退出（无额外输出）。
    std::string execute(const std::string& command,
                        const std::vector<std::string>& args);

    bool shouldExit() const { return m_bShouldExit; }
};

#endif // CMD_HANDLER_HPP
