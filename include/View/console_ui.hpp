//-------------------------------------------------------------------------------------------------------------------
//【文件名】: console_ui.hpp
//【功能模块和目的】: 控制台界面类声明。协调 CmdReader、CmdHandler 和 Reactor，管理主交互循环。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 接入 CmdHandler，dispatchCommand 委托给 CmdHandler
//-------------------------------------------------------------------------------------------------------------------
#ifndef CONSOLE_UI_HPP
#define CONSOLE_UI_HPP

#include "cmd_reader.hpp"
#include "reactor.hpp"
#include "cmd_handler.hpp"

//-------------------------------------------------------------------------------------------------------------------
//【类名】: ConsoleUI
//【功能】: 控制台界面类，协调 CmdReader 和 Reactor，管理主交互循环
//【接口说明】：
//   run()  : 启动交互循环，显示欢迎信息，读取并响应命令
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 接入 CmdHandler；20260804 私有成员按规范加 m_ 前缀；20260805 命令调度器改为单例引用
//-------------------------------------------------------------------------------------------------------------------
class ConsoleUI {
private:
    CmdReader   m_CmdReader;   //命令读取器
    CmdHandler& m_CmdHandler;  //命令调度器（单例引用，要求 3.9）
    Reactor     m_Reactor;     //响应器
    bool        m_bRunning;    //主循环运行标志

    void printWelcome() const;
    void dispatchCommand(const std::string& command,
                         const std::vector<std::string>& arguments);

public:
    ConsoleUI();
    ~ConsoleUI() = default;

    void run();
    void stop();
};

#endif // CONSOLE_UI_HPP
