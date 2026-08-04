//-------------------------------------------------------------------------------------------------------------------
//【文件名】: parse_result.hpp
//【功能模块和目的】: 解析结果 DTO 定义。承载 PPM 文件解析后的结构化中间数据。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
#ifndef PARSE_RESULT_HPP
#define PARSE_RESULT_HPP

#include <vector>
#include "DTO/parsed_task.hpp"
#include "DTO/parsed_dependency.hpp"
#include "DTO/parsed_resource.hpp"
#include "DTO/parsed_allocation.hpp"

//-------------------------------------------------------------------------------------------------------------------
//【类名】: ParseResult
//【功能】: 解析结果容器，分别保存任务、依赖、资源、分配四类解析数据。
//【接口说明】: tasks / dependencies / resources / allocations 四个公有数据成员。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
class ParseResult {
public:
    std::vector<ParsedTask>       tasks;         // 解析出的任务列表
    std::vector<ParsedDependency> dependencies;  // 解析出的依赖列表
    std::vector<ParsedResource>   resources;     // 解析出的资源列表
    std::vector<ParsedAllocation> allocations;   // 解析出的分配列表
};

#endif // PARSE_RESULT_HPP
