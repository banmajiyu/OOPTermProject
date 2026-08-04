//-------------------------------------------------------------------------------------------------------------------
//【文件名】: console_ui.cpp
//【功能模块和目的】: 控制台界面实现。协调 CmdReader/CmdHandler/Reactor，管理主交互循环。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 接入 CmdHandler，dispatchCommand 委托给 CmdHandler
//-------------------------------------------------------------------------------------------------------------------
#include "console_ui.hpp"
#include "terminal.hpp"
#include <iostream>

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: ConsoleUI（构造函数）
//【函数功能】: 初始化界面状态（CmdReader/CmdHandler/Reactor 及运行标志）
//【参数】: 无
//【返回值】: 无
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 加入 CmdHandler 成员；20260805 CmdHandler 改为单例引用（要求 3.9）
//-------------------------------------------------------------------------------------------------------------------
ConsoleUI::ConsoleUI()
    : m_CmdReader()
    , m_CmdHandler(CmdHandler::GetInstance())
    , m_Reactor()
    , m_bRunning(false) {
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: ConsoleUI::printWelcome
//【函数功能】: 在控制台打印彩色欢迎横幅和使用提示
//【参数】: 无
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260805 欢迎信息改为彩色横幅（配合 Terminal）
//-------------------------------------------------------------------------------------------------------------------
void ConsoleUI::printWelcome() const {
    const std::string sBanner = "======================================================";
    Terminal::PrintLine(sBanner, TermColor::BRIGHT_CYAN);
    Terminal::PrintLine("  Welcome to the Construct Project Scheduler!", TermColor::BRIGHT_CYAN);
    Terminal::PrintLine("  Type 'help' to get more help", TermColor::BRIGHT_CYAN);
    Terminal::PrintLine("  Import a project to begin!", TermColor::BRIGHT_CYAN);
    Terminal::PrintLine("  or type 'exit' to quit the program.", TermColor::BRIGHT_CYAN);
    Terminal::PrintLine(sBanner, TermColor::BRIGHT_CYAN);
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: ConsoleUI::dispatchCommand
//【函数功能】: 将命令委托给 CmdHandler 处理，并输出响应；若要求退出则停止循环
//【参数】: command - 输入参数，命令名；arguments - 输入参数，参数列表
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由 handleCommand 改为委托 CmdHandler
//-------------------------------------------------------------------------------------------------------------------
void ConsoleUI::dispatchCommand(const std::string& command,
                                const std::vector<std::string>& arguments) {
    std::string response = m_CmdHandler.execute(command, arguments);

    if (!response.empty()) {
        m_Reactor.react(response);
    }

    if (m_CmdHandler.shouldExit()) {
        stop();
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: ConsoleUI::run
//【函数功能】: 启动主交互循环：显示输入提示符（>>>）→ 读取命令 → 处理 → 输出，直到调用 stop()
//             提示符用于区分"用户输入"与"系统输出"。
//【参数】: 无
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260805 增加输入提示符 '>>>'
//-------------------------------------------------------------------------------------------------------------------
void ConsoleUI::run() {
    m_bRunning = true;
    printWelcome();

    while (m_bRunning) {
        // 输入提示符，用于区分用户输入与系统输出（绿色加粗，自动刷新）
        Terminal::PrintPrompt();

        m_CmdReader.readCommand();

        std::string command = m_CmdReader.getCommand();
        std::vector<std::string> arguments = m_CmdReader.getArguments();

        dispatchCommand(command, arguments);
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: ConsoleUI::stop
//【函数功能】: 设置退出标志，终止主交互循环
//【参数】: 无
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
void ConsoleUI::stop() {
    m_bRunning = false;
}
