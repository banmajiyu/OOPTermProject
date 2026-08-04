//-------------------------------------------------------------------------------------------------------------------
//【文件名】: project.hpp
//【功能模块和目的】: 项目聚合根实体定义。Project 作为整个模型的一致性守护者，
//                   拥有任务/资源/依赖等实体容器并提供统一的增删改接口。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 容器由 set<T*> 改为 vector<unique_ptr<Task>> / vector<值>；
//                   全部接口改为基于容器索引操作；新增 replaceTask()；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
#ifndef PROJECT_HPP
#define PROJECT_HPP

#include <string>
#include <vector>
#include <memory>
#include "Entity/task.hpp"
#include "Entity/resource.hpp"
#include "Entity/dependency.hpp"
#include "Constant/dependency_type.hpp"

class Importer;
class Exporter;

//-------------------------------------------------------------------------------------------------------------------
//【类名】: Project
//【功能】: 项目聚合根，拥有所有实体容器，统一管理增删改接口，保证业务规则一致性。
//【接口说明】: addTask/addResource/addDependency/addAllocation 增；
//             removeTask/removeResource/removeDependency/removeAllocation 删；
//             validate() 验证、isDAG() 环检测、forwardPropagation() 等 CPM 计算；
//             importFrom()/exportTo() 导入导出。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 容器与接口重构，禁止拷贝（拷贝构造函数 = delete）；20260804 私有成员按规范加 m_ 前缀；
//             20260805 addTask/addResource 增加名称唯一性检查；addDependency 增加重复检查；
//                       genCriticalPath 按拓扑序输出关键路径
//-------------------------------------------------------------------------------------------------------------------
class Project{
private:
    std::string                        m_ProjectName;    //项目名称
    std::vector<std::unique_ptr<Task>> m_Tasks;          //任务容器（多态，所有权归 Project）
    std::vector<Resource>              m_Resources;      //资源容器
    std::vector<Dependency>            m_Dependencies;   //依赖容器
    bool                               m_bIsValid;       //是否合法
    int                                m_iTotalDuration; //项目总工期
    std::vector<const Task*>           m_CriticalPath;   //关键路径任务列表

public:
    const std::string&                         projectName{m_ProjectName};
    const std::vector<std::unique_ptr<Task>>&  tasks{m_Tasks};
    const std::vector<Resource>&               resources{m_Resources};
    const std::vector<Dependency>&             dependencies{m_Dependencies};
    const bool&                                isValid{m_bIsValid};
    const int&                                 totalDuration{m_iTotalDuration};
    const std::vector<const Task*>&            criticalPath{m_CriticalPath};

    Project(const std::string& projectName)
        : m_ProjectName(projectName), m_bIsValid(false), m_iTotalDuration(0) {}

    Project(const Project&) = delete;
    Project& operator=(const Project&) = delete;
    Project(Project&&) = default;
    Project& operator=(Project&&) = default;
    ~Project() = default;

    // ── 增删管理（通过索引操作） ──

    /// 添加任务（移交所有权）。名称不可与已有任务重复（要求 2.3.3）
    /// @return true 成功；false 名称重复或 task 为空
    bool addTask(std::unique_ptr<Task> task);

    /// 添加资源。名称不可与已有资源重复（要求 2.3.10）
    /// @return true 成功；false 名称重复
    bool addResource(const std::string& name, double unicost);

    /// 添加依赖关系，添加后立即检查 DAG，违反则回滚；存在同前/后置的重复依赖则拒绝（要求 2.3.8）
    /// @return 成功返回 true，环/越界/重复返回 false
    bool addDependency(size_t preIdx, size_t sucIdx, DependencyType type, int lag);

    /// 为 BasicTask 添加资源分配（数量必须为正）
    /// @return 成功返回 true，taskIdx 越界、非 BasicTask 或 amount 为 0 返回 false
    bool addAllocation(size_t taskIdx, size_t resourceIdx, unsigned int amount);

    /// 删除任务（同时清理相关的 Dependency 和 Allocation）
    bool removeTask(size_t index);

    /// 删除资源（同时清理所有引用该资源的 Allocation）
    bool removeResource(size_t index);

    /// 删除依赖关系
    bool removeDependency(size_t index);

    /// 删除某个任务的某项资源分配
    bool removeAllocation(size_t taskIdx, size_t allocIdx);

    /// 替换任务（用于 BasicTask ↔ MilestoneTask 转换）
    /// 自动更新所有 Dependency 中指向旧 Task 的指针
    /// @return 成功返回 true
    bool replaceTask(size_t index, std::unique_ptr<Task> newTask);

    // ── 索引访问 ──
    Task*       getTask(size_t index);
    const Task* getTask(size_t index) const;
    Resource*   getResource(size_t index);

    // ── 验证 ──
    bool validate();

    // ── DAG 检测 ──
    bool isDAG() const;

    // ── CPM 计算 ──
    void forwardPropagation();
    void backwardPropagation();
    void genCriticalPath();

    // ── 导入／导出（策略模式） ──
    void importFrom(Importer& imp, const std::string& source);
    void exportTo(Exporter& exp, const std::string& destination) const;
};

#endif // PROJECT_HPP