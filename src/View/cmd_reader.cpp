//-------------------------------------------------------------------------------------------------------------------
//【文件名】: cmd_reader.cpp
//【功能模块和目的】: 命令行读取器实现。读取用户输入并解析为命令名与参数列表。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
#include "cmd_reader.hpp"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdReader::readCommand
//【函数功能】: 从标准输入读取一行用户输入，解析为命令名和参数列表
//【参数】: 无
//【返回值】: void
//【说明】:
//   1. 使用 std::getline 读取整行
//   2. 去除首尾空白字符
//   3. 将第一个非空 token 作为命令名（转换为小写，忽略大小写差异）
//   4. 其余 token 作为参数列表
//   5. 若输入为空或仅含空白，则清空 command 和 arguments
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
void CmdReader::readCommand() {
    std::string line;
    std::getline(std::cin, line);

    // 查找第一个非空白字符
    auto first = line.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        // 空行或仅空白
        m_Command.clear();
        m_Arguments.clear();
        return;
    }

    // 查找最后一个非空白字符
    auto last = line.find_last_not_of(" \t\r\n");
    line = line.substr(first, last - first + 1);

    std::istringstream iss(line);
    std::string token;

    // 第一个 token 为命令名
    if (iss >> token) {
        // 统一转为小写，忽略大小写差异
        std::transform(token.begin(), token.end(), token.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        m_Command = token;
    }

    // 剩余 token 为参数列表
    m_Arguments.clear();
    while (iss >> token) {
        m_Arguments.push_back(token);
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdReader::getCommand
//【函数功能】: 获取解析后的命令名
//【参数】: 无
//【返回值】: std::string —— 命令名（全小写）
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string CmdReader::getCommand() const {
    return m_Command;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: CmdReader::getArguments
//【函数功能】: 获取解析后的参数列表
//【参数】: 无
//【返回值】: std::vector<std::string> —— 参数列表
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::vector<std::string> CmdReader::getArguments() const {
    return m_Arguments;
}
