//===================================================================================================================
//【文件名】: io_format_registry.hpp
//【功能模块和目的】: IO 格式注册表声明（工厂模式）。将格式名/扩展名映射到对应的导入器与导出器，
//                   使 import/export 命令可按扩展名自动识别格式，或通过 --format <fmt> 显式指定，
//                   并支持以"注册"方式低成本扩展新格式（如 JSON/CSV），无需改动 Controller 层。
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 20260805 内置格式工厂改为私有静态成员函数（要求 3.1）
//===================================================================================================================
#ifndef IO_FORMAT_REGISTRY_HPP
#define IO_FORMAT_REGISTRY_HPP

#include <string>
#include <vector>
#include <map>
#include <memory>

class Importer;
class Exporter;

//-------------------------------------------------------------------------------------------------------------------
//【类名】: IoFormatRegistry
//【功能】: 文件格式注册表。以格式名为主键、扩展名为别名，保存"如何创建该格式的导入器/导出器"的工厂函数。
//【接口说明】:
//   registerFormat()      : 注册一种格式（格式名 + 扩展名列表 + 导入/导出工厂，某方向传 nullptr 表示不支持）
//   resolveFormat()       : 将"格式名或文件路径/扩展名"解析为规范格式名（小写、去前导点、取末段扩展名）
//   createImporter()      : 按格式名创建导入器（未注册或该方向不支持返回 nullptr）
//   createExporter()      : 按格式名创建导出器（未注册或该方向不支持返回 nullptr）
//   hasImporter/Exporter(): 查询某格式是否支持导入/导出（格式名大小写不敏感）
//   formatNames()         : 列出全部已注册格式名
//   extensionsOf()        : 列出某格式注册的扩展名
//   createStandard()      : 构建内置标准注册表（当前内置 ppm，未来可在此扩展 json/csv 等）
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
class IoFormatRegistry {
public:
    // 工厂函数类型：无参，返回该格式的导入器/导出器实例（所有权移交调用方）
    using ImporterFactory = std::unique_ptr<Importer>(*)();
    using ExporterFactory = std::unique_ptr<Exporter>(*)();

    // 注册一种格式：格式名 + 扩展名列表（不含点）+ 导入/导出工厂（可为空 = 该方向不支持）
    void registerFormat(const std::string& formatName,
                        const std::vector<std::string>& extensions,
                        ImporterFactory importerFactory,
                        ExporterFactory exporterFactory);

    // 将"格式名或文件路径/扩展名"解析为规范格式名；无法识别返回空串
    std::string resolveFormat(const std::string& nameOrPath) const;

    // 查询某格式是否支持导入/导出（格式名大小写不敏感）
    bool hasImporter(const std::string& formatName) const;
    bool hasExporter(const std::string& formatName) const;

    // 按格式名创建导入器/导出器；未注册或该方向不支持返回 nullptr
    std::unique_ptr<Importer> createImporter(const std::string& formatName) const;
    std::unique_ptr<Exporter> createExporter(const std::string& formatName) const;

    // 列出全部已注册格式名
    std::vector<std::string> formatNames() const;

    // 列出某格式注册的扩展名列表（可能为空）
    std::vector<std::string> extensionsOf(const std::string& formatName) const;

    // 构建内置标准注册表（当前内置 ppm 格式）
    static IoFormatRegistry createStandard();

private:
    // 单个格式的描述信息
    struct FormatInfo {
        ImporterFactory          importerFactory = nullptr; //导入器工厂（空 = 不支持导入）
        ExporterFactory          exporterFactory = nullptr; //导出器工厂（空 = 不支持导出）
        std::vector<std::string> extensions;                //关联的扩展名（不含点）
    };

    // 小写化辅助（用于大小写不敏感匹配）
    static std::string toLower(const std::string& s);

    // 内置格式工厂（静态辅助，要求 3.1 无自由函数）。
    // 说明：内置标准注册表与 ppm 格式存在约定关系，故工厂定义为本类的私有静态成员。
    static std::unique_ptr<Importer> makePpmImporter();
    static std::unique_ptr<Exporter> makePpmExporter();

    std::map<std::string, FormatInfo> m_Formats;      //格式名 → 格式信息
    std::map<std::string, std::string> m_Extensions;  //扩展名(小写) → 格式名
};

#endif // IO_FORMAT_REGISTRY_HPP
