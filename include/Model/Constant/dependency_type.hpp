//-------------------------------------------------------------------------------------------------------------------
//【文件名】: dependency_type.hpp
//【功能模块和目的】: 依赖类型枚举定义。FS/SS/FF/SF 四种任务依赖关系类型。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由 constexpr int 改为 enum class DependencyType
//-------------------------------------------------------------------------------------------------------------------
#ifndef DEPENDENCY_TYPE_HPP
#define DEPENDENCY_TYPE_HPP

// 依赖类型：描述前驱任务与后继任务时间点的约束关系
enum class DependencyType {
    FS = 0,  // Finish-to-Start  前驱结束 → 后继开始
    SS = 1,  // Start-to-Start   前驱开始 → 后继开始
    FF = 2,  // Finish-to-Finish 前驱结束 → 后继结束
    SF = 3   // Start-to-Finish  前驱开始 → 后继结束
};

#endif // DEPENDENCY_TYPE_HPP
