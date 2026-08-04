//-------------------------------------------------------------------------------------------------------------------
//【文件名】: ppm_importer.cpp
//【功能模块和目的】: PPM 文件导入器实现。读取 PPM 文件并填充到 Project。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 适配新的 Project 索引式 API，文件 ID 映射到容器索引
//-------------------------------------------------------------------------------------------------------------------
#include "IO/ppm_importer.hpp"
#include "Entity/project.hpp"
#include "Entity/task.hpp"
#include "Entity/resource.hpp"
#include "Entity/dependency.hpp"
#include "Constant/dependency_type.hpp"

#include <fstream>
#include <sstream>
#include <unordered_map>
#include <memory>
#include <iostream>

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: PpmImporter::import
//【函数功能】: 读取并解析 PPM 文件，创建多态 Task/Resource/Dependency/Allocation 填充到 Project
//【参数】: project - 输出参数，被填充的 Project；source - 输入参数，文件路径
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 适配新 Project API
//-------------------------------------------------------------------------------------------------------------------
void PpmImporter::import(Project& project, const std::string& source) {
    // 1. 读取文件内容
    std::ifstream file(source);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file: " << source << "\n";
        return;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    // 2. 解析
    auto result = PpmParser::parse(buffer.str());

    // ── 3. 填充 Project ──

    // 3a. 创建 Task 对象（PPM 文件 ID → vector 索引映射）
    std::unordered_map<int, size_t> idToIdx;
    for (const auto& pt : result.tasks) {
        size_t idx = project.tasks.size();
        idToIdx[pt.id] = idx;

        const bool bAdded = pt.isMilestone
            ? project.addTask(std::make_unique<MilestoneTask>(pt.name))
            : project.addTask(std::make_unique<BasicTask>(pt.name, pt.timelimit));
        if (!bAdded) {
            std::cerr << "Warning: Duplicate task name '" << pt.name
                      << "' skipped.\n";
            idToIdx.erase(pt.id);   //该文件 ID 未成功映射，依赖/分配引用它时会被跳过
        }
    }

    // 3b. 创建 Resource 对象
    std::unordered_map<int, size_t> resIdToIdx;
    for (const auto& pr : result.resources) {
        size_t idx = project.resources.size();
        resIdToIdx[pr.id] = idx;
        if (!project.addResource(pr.name, pr.unicost)) {
            std::cerr << "Warning: Duplicate resource name '" << pr.name
                      << "' skipped.\n";
            resIdToIdx.erase(pr.id);   //该文件 ID 未成功映射，分配引用它时会被跳过
        }
    }

    // 3c. 创建 Dependency（使用容器索引而非文件 ID）
    for (const auto& pd : result.dependencies) {
        auto preIt = idToIdx.find(pd.preID);
        auto sucIt = idToIdx.find(pd.sucID);
        if (preIt == idToIdx.end() || sucIt == idToIdx.end()) {
            std::cerr << "Warning: Dependency references unknown task ID.\n";
            continue;
        }
        DependencyType dt;
        switch (pd.type) {
        case 0: dt = DependencyType::FS; break;
        case 1: dt = DependencyType::SS; break;
        case 2: dt = DependencyType::FF; break;
        case 3: dt = DependencyType::SF; break;
        default: dt = DependencyType::FS; break;
        }
        if (!project.addDependency(preIt->second, sucIt->second, dt, pd.lag)) {
            std::cerr << "Warning: Adding dependency would create a cycle, skipped.\n";
        }
    }

    // 3d. 创建 Allocation
    for (const auto& pa : result.allocations) {
        auto taskIt = idToIdx.find(pa.taskID);
        auto resIt  = resIdToIdx.find(pa.resourceID);
        if (taskIt == idToIdx.end() || resIt == resIdToIdx.end()) {
            std::cerr << "Warning: Allocation references unknown task/resource ID.\n";
            continue;
        }
        if (!project.addAllocation(taskIt->second, resIt->second, pa.amount)) {
            std::cerr << "Warning: Cannot allocate resource to milestone task.\n";
        }
    }

    // 4. 验证
    project.validate();
}
