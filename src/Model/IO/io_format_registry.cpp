//===================================================================================================================
//【文件名】: io_format_registry.cpp
//【功能模块和目的】: IO 格式注册表实现。内置格式的注册集中在此处（当前内置 ppm）。
//   新增格式的扩展步骤：
//     1. 实现新的 Importer/Exporter 子类（继承 IO/importer.hpp、IO/exporter.hpp 抽象接口）
//     2. 在本文件实现对应的工厂函数（返回 unique_ptr<Importer>/unique_ptr<Exporter>）
//     3. 在 createStandard() 中调用 registerFormat() 注册格式名与扩展名
//   注册完成后，import/export 命令即可按扩展名自动识别或 --format 显式指定该格式。
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//===================================================================================================================
#include "IO/io_format_registry.hpp"
#include "IO/ppm_importer.hpp"
#include "IO/ppm_exporter.hpp"
#include <algorithm>
#include <cctype>

// ═══════════════════════════════════════════════════════════════════════════════════════════════════════
//  内置格式工厂函数（IoFormatRegistry 私有静态成员，要求 3.1 无自由函数）
// ═══════════════════════════════════════════════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::makePpmImporter（私有静态成员函数）
//【函数功能】: PPM 导入器工厂，创建并返回 PpmImporter 实例（所有权移交调用方）
//【参数】: 无
//【返回值】: std::unique_ptr<Importer> —— 新创建的导入器
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 20260805 由文件静态函数改为私有静态成员函数（要求 3.1）
//-------------------------------------------------------------------------------------------------------------------
std::unique_ptr<Importer> IoFormatRegistry::makePpmImporter() {
    return std::make_unique<PpmImporter>();
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::makePpmExporter（私有静态成员函数）
//【函数功能】: PPM 导出器工厂，创建并返回 PpmExporter 实例（所有权移交调用方）
//【参数】: 无
//【返回值】: std::unique_ptr<Exporter> —— 新创建的导出器
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 20260805 由文件静态函数改为私有静态成员函数（要求 3.1）
//-------------------------------------------------------------------------------------------------------------------
std::unique_ptr<Exporter> IoFormatRegistry::makePpmExporter() {
    return std::make_unique<PpmExporter>();
}

// ═══════════════════════════════════════════════════════════════════════════════════════════════════════
//  IoFormatRegistry 成员实现
// ═══════════════════════════════════════════════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::toLower
//【函数功能】: 将字符串转为全小写，用于格式名/扩展名的大小写不敏感匹配
//【参数】: s - 输入参数，原始字符串
//【返回值】: std::string —— 全小写字符串
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string IoFormatRegistry::toLower(const std::string& s) {
    std::string key = s;
    std::transform(key.begin(), key.end(), key.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return key;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::registerFormat
//【函数功能】: 注册一种格式。格式名作为主键，扩展名作为别名；
//   导入/导出工厂可为空指针，表示该格式不支持对应方向。
//【参数】: formatName - 输入参数，规范格式名（如 "ppm"）
//         extensions - 输入参数，关联的扩展名列表（不含点，如 {"ppm"}）
//         importerFactory - 输入参数，导入器工厂函数（可空）
//         exporterFactory - 输入参数，导出器工厂函数（可空）
//【返回值】: void
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
void IoFormatRegistry::registerFormat(const std::string& formatName,
                                      const std::vector<std::string>& extensions,
                                      ImporterFactory importerFactory,
                                      ExporterFactory exporterFactory) {
    const std::string name = toLower(formatName);
    FormatInfo& info = m_Formats[name];
    info.importerFactory = importerFactory;
    info.exporterFactory = exporterFactory;
    info.extensions      = extensions;
    // 为每个扩展名建立"扩展名 → 格式名"映射
    for (const auto& ext : extensions) {
        m_Extensions[toLower(ext)] = name;
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::resolveFormat
//【函数功能】: 将"格式名或文件路径/扩展名"解析为规范格式名。
//   处理步骤：转小写 → 去前导点（.ppm）→ 取最后一个 '.' 之后的末段（扩展名）→ 查扩展名表 → 查格式名表。
//   支持形如 "ppm"、".ppm"、"file.ppm"、"path/to/file.PPM" 的输入。
//【参数】: nameOrPath - 输入参数，格式名或文件路径
//【返回值】: std::string —— 规范格式名；无法识别返回空串
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::string IoFormatRegistry::resolveFormat(const std::string& nameOrPath) const {
    std::string key = toLower(nameOrPath);

    // 去掉前导点（".ppm" → "ppm"）
    if (!key.empty() && key[0] == '.') key = key.substr(1);

    // 取最后一个 '.' 之后的部分作为候选（扩展名）；无点则整体作为候选
    std::string candidate = key;
    const std::string::size_type dot = key.rfind('.');
    if (dot != std::string::npos) candidate = key.substr(dot + 1);

    // 依次匹配：扩展名表 → 格式名表
    const auto extIt = m_Extensions.find(candidate);
    if (extIt != m_Extensions.end()) return extIt->second;
    if (m_Formats.find(candidate) != m_Formats.end()) return candidate;
    return "";
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::hasImporter
//【函数功能】: 查询指定格式是否注册了导入器
//【参数】: formatName - 输入参数，格式名（大小写不敏感）
//【返回值】: bool —— true 表示支持导入
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
bool IoFormatRegistry::hasImporter(const std::string& formatName) const {
    const auto it = m_Formats.find(toLower(formatName));
    return it != m_Formats.end() && it->second.importerFactory != nullptr;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::hasExporter
//【函数功能】: 查询指定格式是否注册了导出器
//【参数】: formatName - 输入参数，格式名（大小写不敏感）
//【返回值】: bool —— true 表示支持导出
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
bool IoFormatRegistry::hasExporter(const std::string& formatName) const {
    const auto it = m_Formats.find(toLower(formatName));
    return it != m_Formats.end() && it->second.exporterFactory != nullptr;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::createImporter
//【函数功能】: 按格式名创建导入器实例
//【参数】: formatName - 输入参数，格式名（大小写不敏感）
//【返回值】: std::unique_ptr<Importer> —— 新导入器；未注册或该方向不支持返回 nullptr
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::unique_ptr<Importer> IoFormatRegistry::createImporter(const std::string& formatName) const {
    const auto it = m_Formats.find(toLower(formatName));
    if (it == m_Formats.end() || it->second.importerFactory == nullptr) return nullptr;
    return it->second.importerFactory();
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::createExporter
//【函数功能】: 按格式名创建导出器实例
//【参数】: formatName - 输入参数，格式名（大小写不敏感）
//【返回值】: std::unique_ptr<Exporter> —— 新导出器；未注册或该方向不支持返回 nullptr
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::unique_ptr<Exporter> IoFormatRegistry::createExporter(const std::string& formatName) const {
    const auto it = m_Formats.find(toLower(formatName));
    if (it == m_Formats.end() || it->second.exporterFactory == nullptr) return nullptr;
    return it->second.exporterFactory();
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::formatNames
//【函数功能】: 列出全部已注册格式名
//【参数】: 无
//【返回值】: std::vector<std::string> —— 格式名列表
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::vector<std::string> IoFormatRegistry::formatNames() const {
    std::vector<std::string> names;
    names.reserve(m_Formats.size());
    for (const auto& kv : m_Formats) names.push_back(kv.first);
    return names;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::extensionsOf
//【函数功能】: 列出指定格式注册的扩展名列表
//【参数】: formatName - 输入参数，格式名（大小写不敏感）
//【返回值】: std::vector<std::string> —— 扩展名列表（可能为空）
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
std::vector<std::string> IoFormatRegistry::extensionsOf(const std::string& formatName) const {
    const auto it = m_Formats.find(toLower(formatName));
    if (it == m_Formats.end()) return {};
    return it->second.extensions;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: IoFormatRegistry::createStandard
//【函数功能】: 构建内置标准注册表，集中注册所有已知格式（当前内置 ppm）。
//   未来新增格式在此追加一行注册即可，例如：
//     reg.registerFormat("json", {"json"}, makeJsonImporter, makeJsonExporter);
//【参数】: 无
//【返回值】: IoFormatRegistry —— 已注册内置格式的注册表
//【开发者及日期】: 罗江明，20260804
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
IoFormatRegistry IoFormatRegistry::createStandard() {
    IoFormatRegistry registry;
    // 内置格式：ppm（导入 + 导出均支持）
    registry.registerFormat("ppm", {"ppm"}, makePpmImporter, makePpmExporter);
    return registry;
}
