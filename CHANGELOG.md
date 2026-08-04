# 更新日志

## 2026-08-05：终端彩色效果（跨平台）

* 新增界面层工具类 `Terminal`（`View/terminal.{hpp,cpp}`）：基于 ANSI 转义序列实现跨平台彩色输出；
  通过 `isatty` 检测交互式终端，管道/重定向时自动退化为纯文本；遵循 `NO_COLOR` 约定与 `TERM=dumb`；
  不调用操作系统 API（作业要求 3.11）。
* 输入提示符 `>>>` 改为绿色加粗；欢迎信息改为青色横幅；表格表头以亮青色显示；错误/提示类消息（Failed/Invalid/Unknown/Usage 等前缀）以红色显示。
* `list tasks` 表格前驱/后继（Pre/Suc）列改为固定列宽，修正末两列对齐，并增加 Allocations 表头。

## 2026-08-05：评分问题修复 + 文档完善

* **单例模式（要求 3.9）**：`CmdHandler` 构造函数私有化，新增静态 `GetInstance()`，`ConsoleUI` 改为持有单例引用。
* **消除自由函数（要求 3.1）**：6 个文件内部静态函数（`extractFileExtension`/`parseIoArgs`/`formatListOutput`/`makePpmImporter`/`makePpmExporter`/`typeToString`）全部改为类私有静态成员函数。
* **补齐功能约束**：
  * `Project::addTask`/`addResource` 增加名称唯一性检查并返回 bool（要求 2.3.3 / 2.3.10）；
  * `Project::addDependency` 增加同前/后置重复依赖检查（要求 2.3.8）；
  * `Project::addAllocation` 即时拒绝数量为 0 的分配；
  * `list tasks` 增加前驱（Pre）/后继（Suc）列，新增 `list task <idx>` 显示指定任务的前驱/后继详情（要求 2.3.1 / 2.3.4）。
* **修复 CPM 重算 bug**：`set duration` 触发 BasicTask↔Milestone 类型转换后未重算 CPM 的问题；统一提取 `recalcCPM()` 重算入口。
* **关键路径拓扑序**：`Project::genCriticalPath` 输出按拓扑序排序（要求 2.5.2⑤）。
* **清理死代码**：删除遗留旧版 `include/Model/task.hpp`、`include/Model/resource.hpp`；移除未使用的 `hasProject()`、`Project::outputProjectInfo()` 及无用 include。
* **文档**：重写 README、完善开发环境版本说明、新增 .gitignore。

## Create (20260702)

* 创建仓库
* 添加 README、CHANGELOG、C++format 规范文档

## 20260709

* 建立 MVC 三层工程骨架（View / Controller / Model）
* 实现实体类（Task/Resource/Dependency/Allocation）与 PPM 解析/导入/导出

## 20260803

* Task 重构为多态设计（BasicTask / MilestoneTask），容器改用 `vector<unique_ptr<Task>>`
* 接口改为基于容器索引；实现 DAG 检测、项目验证与 FS/SS/FF/SF 四种依赖类型的 CPM 计算
* 实现 help/import/export/list/delete/add/set/allocate/exit 全部交互命令

## 20260804

* 私有成员按编码规范加 `m_` 前缀与类型前缀；修复文件编码问题
* 命令与参数增加简写（alias），符合行业 CLI 惯例
* 导入/导出接入 `IoFormatRegistry` 格式注册表，支持按扩展名自动识别与 `--format` 显式指定
