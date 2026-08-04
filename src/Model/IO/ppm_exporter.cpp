//-------------------------------------------------------------------------------------------------------------------
//【文件名】: ppm_exporter.cpp
//【功能模块和目的】: PPM 文件导出器实现。将 Project 数据按 PPM 格式写入文件。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 适配新 Project API，分配从 BasicTask 内部读取
//-------------------------------------------------------------------------------------------------------------------
#include "IO/ppm_exporter.hpp"
#include "Entity/project.hpp"
#include "Entity/task.hpp"
#include "Entity/resource.hpp"
#include "Entity/dependency.hpp"
#include "Constant/dependency_type.hpp"

#include <fstream>
#include <algorithm>

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: PpmExporter::typeToString（私有静态成员函数）
//【函数功能】: 将依赖类型枚举转换为 PPM 格式的字符串表示
//【参数】: t - 输入参数，依赖类型
//【返回值】: const char* —— 类型字符串（FS/SS/FF/SF）
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260805 由文件静态函数改为私有静态成员函数（要求 3.1）
//-------------------------------------------------------------------------------------------------------------------
const char* PpmExporter::typeToString(DependencyType t) {
    switch (t) {
    case DependencyType::FS: return "FS";
    case DependencyType::SS: return "SS";
    case DependencyType::FF: return "FF";
    case DependencyType::SF: return "SF";
    default: return "FS";
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: PpmExporter::exportProject
//【函数功能】: 将 Project 数据按 PPM 格式写入文件（任务/资源/依赖/分配四个段）
//【参数】: project - 输入参数，待导出的项目；destination - 输入参数，目标文件路径
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 适配新 Project API，分配从 BasicTask 内部读取
//-------------------------------------------------------------------------------------------------------------------
void PpmExporter::exportProject(const Project& project, const std::string& destination) {
    std::ofstream file(destination);
    if (!file.is_open()) return;

    // Project name
    file << "P " << project.projectName << "\n\n";

    // Tasks（使用容器索引 + 1 作为 PPM ID）
    file << "# Tasks\n";
    for (size_t i = 0; i < project.tasks.size(); ++i) {
        const auto& t = project.tasks[i];
        if (dynamic_cast<const MilestoneTask*>(t.get())) {
            file << "M " << (i + 1) << " " << t->name << " 0\n";
        } else {
            file << "T " << (i + 1) << " " << t->name
                 << " " << t->getDuration() << "\n";
        }
    }

    // Resources
    file << "\n# Resources\n";
    for (size_t i = 0; i < project.resources.size(); ++i) {
        const auto& r = project.resources[i];
        file << "R " << (i + 1) << " " << r.getName() << " " << r.getUnicost() << "\n";
    }

    // Dependencies
    file << "\n# Dependencies\n";
    for (const auto& dep : project.dependencies) {
        // 找到 pre 和 suc 在 tasks 中的索引
        auto preIt = std::find_if(project.tasks.begin(), project.tasks.end(),
            [&](const auto& tp) { return tp.get() == dep.getPre(); });
        auto sucIt = std::find_if(project.tasks.begin(), project.tasks.end(),
            [&](const auto& tp) { return tp.get() == dep.getSuc(); });
        if (preIt == project.tasks.end() || sucIt == project.tasks.end()) continue;

        size_t preIdx = std::distance(project.tasks.begin(), preIt) + 1;
        size_t sucIdx = std::distance(project.tasks.begin(), sucIt) + 1;
        file << "D " << preIdx << " " << sucIdx << " "
             << typeToString(dep.getType()) << " " << dep.getLag() << "\n";
    }

    // Allocations（从 BasicTask 内部遍历）
    file << "\n# Allocations\n";
    for (size_t ti = 0; ti < project.tasks.size(); ++ti) {
        const auto* bt = dynamic_cast<const BasicTask*>(project.tasks[ti].get());
        if (!bt) continue;

        for (const auto& alloc : bt->allocations) {
            auto resIt = std::find_if(project.resources.begin(), project.resources.end(),
                [&](const Resource& r) { return &r == alloc.getResource(); });
            if (resIt == project.resources.end()) continue;

            size_t resIdx = std::distance(project.resources.begin(), resIt) + 1;
            file << "A " << (ti + 1) << " " << resIdx << " " << alloc.getAmount() << "\n";
        }
    }

    file.close();
}
