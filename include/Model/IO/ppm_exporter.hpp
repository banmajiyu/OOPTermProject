//-------------------------------------------------------------------------------------------------------------------
//【文件名】: ppm_exporter.hpp
//【功能模块和目的】: PPM 文件导出器声明。将 Project 数据写入 PPM 格式文件。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 适配新的 Project 索引式 API，分配从 BasicTask 内部读取
//-------------------------------------------------------------------------------------------------------------------
#ifndef PPM_EXPORTER_HPP
#define PPM_EXPORTER_HPP

#include "IO/exporter.hpp"
#include "Constant/dependency_type.hpp"

//-------------------------------------------------------------------------------------------------------------------
//【类名】: PpmExporter
//【功能】: PPM 格式导出器，实现 Exporter 策略接口。
//【接口说明】: exportProject() 将 Project 数据按 PPM 格式写入文件。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 适配新 Project API；20260805 typeToString 改为私有静态成员（要求 3.1）
//-------------------------------------------------------------------------------------------------------------------
class PpmExporter : public Exporter {
private:
    // 将依赖类型枚举转换为 PPM 格式字符串（FS/SS/FF/SF）
    static const char* typeToString(DependencyType t);

public:
    void exportProject(const Project& project, const std::string& destination) override;
};

#endif // PPM_EXPORTER_HPP
