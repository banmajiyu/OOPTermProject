//-------------------------------------------------------------------------------------------------------------------
//【文件名】: reactor.cpp
//【功能模块和目的】: 响应器实现。接收命令处理结果并输出到标准输出；错误消息标红。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260805 增加错误消息着色（配合 Terminal）
//-------------------------------------------------------------------------------------------------------------------
#include "reactor.hpp"
#include "terminal.hpp"
#include <iostream>
#include <sstream>
#include <string>

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Reactor::IsError
//【函数功能】: 依据消息前缀粗判是否为错误/提示信息，用于着色区分
//【参数】: msg - 输入参数，命令处理结果文本
//【返回值】: bool —— true 表示错误/提示类消息
//【开发者及日期】: 罗江明，20260805
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
bool Reactor::IsError(const std::string& msg) {
    return msg.compare(0, 6, "Failed") == 0
        || msg.compare(0, 7, "Invalid") == 0
        || msg.compare(0, 7, "Unknown") == 0
        || msg.compare(0, 5, "Usage") == 0
        || msg.compare(0, 11, "Unsupported") == 0
        || msg.compare(0, 10, "No project") == 0;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Reactor::LooksLikeTable
//【函数功能】: 依据是否存在全部由 '-' 组成的表格分隔线，粗判消息是否为表格输出
//【参数】: msg - 输入参数，命令处理结果文本
//【返回值】: bool —— true 表示含表格分隔线（视为表格）
//【开发者及日期】: 罗江明，20260805
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
bool Reactor::LooksLikeTable(const std::string& msg) {
    std::istringstream stream(msg);
    std::string line;
    while (std::getline(stream, line)) {
        if (line.size() >= 4 && line.find_first_not_of('-') == std::string::npos) {
            return true;
        }
    }
    return false;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Reactor::react
//【函数功能】: 将命令处理结果输出到标准输出。
//             错误/提示类消息以红色显示；表格类消息的首行表头以亮青色显示（终端支持时）
//【参数】: msg - 输入参数，要输出的信息字符串
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260805 增加错误消息着色；增加表格表头着色
//-------------------------------------------------------------------------------------------------------------------
void Reactor::react(const std::string& msg) const {
    if (IsError(msg)) {
        Terminal::PrintLine(msg, TermColor::RED);
    } else if (LooksLikeTable(msg)) {
        // 表头为首行，以亮青色显示；其余行保持默认颜色
        const std::string::size_type pos = msg.find('\n');
        const std::string header = (pos == std::string::npos) ? msg : msg.substr(0, pos);
        const std::string rest   = (pos == std::string::npos) ? "" : msg.substr(pos + 1);
        Terminal::PrintLine(header, TermColor::BRIGHT_CYAN);
        if (!rest.empty()) {
            std::cout << rest << std::endl;
        }
    } else {
        std::cout << msg << std::endl;
    }
}