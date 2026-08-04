//-------------------------------------------------------------------------------------------------------------------
//【文件名】: ppm_parser.cpp
//【功能模块和目的】: PPM 文件格式解析器实现。将 PPM 文本解析为结构化 ParseResult。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现解析逻辑，支持 T/M 类型与行内注释
//-------------------------------------------------------------------------------------------------------------------
#include "IO/ppm_parser.hpp"
#include <sstream>
#include <stdexcept>

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: PpmParser::parse
//【函数功能】: 逐行解析 PPM 文本，生成任务/资源/依赖/分配四类 DTO 数据
//【参数】: content - 输入参数，PPM 文件内容字符串
//【返回值】: ParseResult —— 结构化解析结果
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 支持 T/M 类型与行内注释
//-------------------------------------------------------------------------------------------------------------------
ParseResult PpmParser::parse(const std::string& content) {
    ParseResult result;
    std::istringstream stream(content);
    std::string line;

    while (std::getline(stream, line)) {
        // 去除首尾空白
        auto start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue;
        auto end = line.find_last_not_of(" \t\r\n");
        line = line.substr(start, end - start + 1);

        // 跳过空行和注释行
        if (line.empty() || line[0] == '#') continue;

        // 去除行内注释（# 及其之后内容）
        auto commentPos = line.find('#');
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
            // 再次去除尾部空白
            auto newEnd = line.find_last_not_of(" \t\r\n");
            if (newEnd == std::string::npos) continue;
            line = line.substr(0, newEnd + 1);
        }
        if (line.empty()) continue;

        std::istringstream iss(line);
        char type;
        iss >> type;

        switch (type) {
        case 'P': {  // Project name
            std::string name;
            iss >> name;
            // Project name 由 PpmImporter 处理
            break;
        }
        case 'T': {  // BasicTask
            ParsedTask t;
            t.isMilestone = false;
            iss >> t.id >> t.name >> t.timelimit;
            result.tasks.push_back(std::move(t));
            break;
        }
        case 'M': {  // MilestoneTask
            ParsedTask t;
            t.isMilestone = true;
            t.timelimit = 0;
            iss >> t.id >> t.name;
            // 忽略文件中可能写的非零工期
            result.tasks.push_back(std::move(t));
            break;
        }
        case 'R': {  // Resource
            ParsedResource r;
            iss >> r.id >> r.name >> r.unicost;
            result.resources.push_back(std::move(r));
            break;
        }
        case 'D': {  // Dependency
            ParsedDependency d;
            std::string typeStr;
            iss >> d.preID >> d.sucID >> typeStr >> d.lag;

            if (typeStr == "FS")      d.type = 0;
            else if (typeStr == "SS") d.type = 1;
            else if (typeStr == "FF") d.type = 2;
            else if (typeStr == "SF") d.type = 3;
            else {
                // 未知类型，默认 FS
                d.type = 0;
            }
            result.dependencies.push_back(std::move(d));
            break;
        }
        case 'A': {  // Allocation
            ParsedAllocation a;
            iss >> a.taskID >> a.resourceID >> a.amount;
            result.allocations.push_back(std::move(a));
            break;
        }
        default:
            // 忽略无法识别的行
            break;
        }
    }

    return result;
}
