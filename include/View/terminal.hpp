//-------------------------------------------------------------------------------------------------------------------
//【文件名】: terminal.hpp
//【功能模块和目的】: 终端渲染工具类声明。向标准输出输出带 ANSI 颜色/样式的文本（界面层支持类）。
//   设计要点（平台兼容性）：
//     - 仅使用 ANSI 转义序列（\x1b[...m）。Windows 10 1909+ / Windows 11 / Windows Terminal、
//       Linux、macOS 终端均原生支持，无需调用操作系统 API（作业要求 3.11）；
//     - 通过 isatty 检测标准输出是否为交互式终端，管道/重定向时自动退化为纯文本，
//       避免颜色转义码污染输出文件；
//     - 遵循 NO_COLOR 约定（https://no-color.org/）与 FORCE_COLOR 约定，并尊重 TERM=dumb；
//       优先级：NO_COLOR（禁用）> FORCE_COLOR（强制启用）> TERM=dumb（禁用）> 交互式终端；
//     - 颜色输出集中在界面层（View），Model/Controller 不感知颜色。
//【开发者及日期】: 罗江明，20260805
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
#ifndef TERMINAL_HPP
#define TERMINAL_HPP

#include <string>

// 终端前景色枚举（ANSI 标准色值）
enum class TermColor {
    BLACK          = 30,
    RED            = 31,
    GREEN          = 32,
    YELLOW         = 33,
    BLUE           = 34,
    MAGENTA        = 35,
    CYAN           = 36,
    WHITE          = 37,
    BRIGHT_BLACK   = 90,
    BRIGHT_RED     = 91,
    BRIGHT_GREEN   = 92,
    BRIGHT_YELLOW  = 93,
    BRIGHT_BLUE    = 94,
    BRIGHT_MAGENTA = 95,
    BRIGHT_CYAN    = 96,
    BRIGHT_WHITE   = 97
};

//-------------------------------------------------------------------------------------------------------------------
//【类名】: Terminal
//【功能】: 终端渲染工具类（纯静态），负责颜色控制、提示符与彩色文本输出。
//【接口说明】:
//   ColorEnabled()  : 当前环境是否支持颜色输出
//   SetColor()      : 设置前景色
//   Reset()         : 恢复默认样式
//   PrintLine()     : 以指定颜色输出一行文本（自动上色并恢复）
//   PrintPrompt()   : 输出输入提示符 '>>> '（绿色加粗，自动刷新）
//【开发者及日期】: 罗江明，20260805
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
class Terminal {
private:
    Terminal() = delete;                 //纯静态工具类，禁止实例化
    Terminal(const Terminal&) = delete;  //同上，禁止拷贝
    Terminal& operator=(const Terminal&) = delete;

    // 检测标准输出是否为交互式终端（平台相关，经条件编译）
    static bool IsStdoutTty();
    // 检测当前环境是否应启用颜色（交互终端 + 无 NO_COLOR + TERM 非 dumb）
    static bool DetectColorEnabled();
    // 输出一条 ANSI 控制序列（仅当启用颜色时输出）
    static void EmitAnsi(const std::string& code);

public:
    // 当前环境是否支持颜色输出（首次调用时惰性检测并缓存）
    static bool ColorEnabled();
    // 设置前景色（后续文本按此颜色显示）
    static void SetColor(TermColor color);
    // 恢复默认样式
    static void Reset();
    // 以指定颜色输出一行文本，并在行末恢复默认样式
    static void PrintLine(const std::string& text, TermColor color);
    // 输出输入提示符 '>>> '（绿色加粗），并刷新缓冲
    static void PrintPrompt();
};

#endif // TERMINAL_HPP
