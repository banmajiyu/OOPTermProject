//-------------------------------------------------------------------------------------------------------------------
//【文件名】: task.hpp
//【功能模块和目的】: 任务实体定义。Task 抽象基类及其派生类 BasicTask / MilestoneTask 的声明。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 重构为多态设计，派生 BasicTask / MilestoneTask；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
#ifndef TASK_HPP
#define TASK_HPP

#include <string>
#include <vector>
#include "Entity/allocation.hpp"

//-------------------------------------------------------------------------------------------------------------------
//【类名】: Task
//【功能】: 任务抽象基类，定义所有任务共有的属性与接口。不可直接实例化。
//【接口说明】: getDuration() 获取任务工期；canAllocateResource() 判断是否可分配资源；
//             setES/setEF/setLS/setLF 由 Project 在 CPM 计算时写入时间参数。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由扁平 Task 重构为抽象基类，去掉工期成员（由派生类提供）
//-------------------------------------------------------------------------------------------------------------------
class Task{
private:
    std::string m_Name;   //任务名称
    int         m_iES;    //Earliest Start 最早开始时间
    int         m_iEF;    //Earliest Finish 最早结束时间
    int         m_iLS;    //Latest Start 最迟开始时间
    int         m_iLF;    //Latest Finish 最迟结束时间

public:
    const std::string& name{m_Name};
    const int&         es{m_iES};
    const int&         ef{m_iEF};
    const int&         ls{m_iLS};
    const int&         lf{m_iLF};

    Task(const std::string& name)
        : m_Name(name), m_iES(0), m_iEF(0), m_iLS(0), m_iLF(0) {}

    Task(const Task&) = default;
    Task& operator=(const Task&) = default;
    virtual ~Task() = default;

    /// 工期：BasicTask 返回 timelimit，MilestoneTask 返回 0
    virtual unsigned int getDuration() const = 0;

    /// 是否允许分配资源
    virtual bool canAllocateResource() const = 0;

    // CPM 计算时由 Project 修改这些值
    void setES(int v) { m_iES = v; }
    void setEF(int v) { m_iEF = v; }
    void setLS(int v) { m_iLS = v; }
    void setLF(int v) { m_iLF = v; }
};

//-------------------------------------------------------------------------------------------------------------------
//【类名】: BasicTask
//【功能】: 普通任务，拥有工期并可分配资源。
//【接口说明】: addAllocation() 添加资源分配；removeAllocation() 删除分配；
//             timelimit 为工期（只读），allocations 为资源分配列表（只读）。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由扁平 Task 重构而来，新增 Allocation 列表；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
class BasicTask : public Task{
private:
    unsigned int            m_uiTimelimit;  //任务工期
    std::vector<Allocation> m_Allocations;  //资源分配列表

public:
    const unsigned int&            timelimit{m_uiTimelimit};
    const std::vector<Allocation>& allocations{m_Allocations};

    BasicTask(const std::string& name, unsigned int timelimit)
        : Task(name), m_uiTimelimit(timelimit) {}

    BasicTask(const BasicTask&) = default;
    BasicTask& operator=(const BasicTask&) = default;
    ~BasicTask() override = default;

    unsigned int getDuration() const override { return m_uiTimelimit; }
    bool canAllocateResource() const override { return true; }

    void addAllocation(Resource* res, unsigned int amount) {
        m_Allocations.emplace_back(res, amount);
    }

    void removeAllocation(size_t index) {
        m_Allocations.erase(m_Allocations.begin() + static_cast<long long>(index));
    }

    void clearAllocations() { m_Allocations.clear(); }
};

//-------------------------------------------------------------------------------------------------------------------
//【类名】: MilestoneTask
//【功能】: 里程碑任务，工期恒为 0，不可分配资源。
//【接口说明】: 无额外接口，getDuration() 恒返回 0，canAllocateResource() 恒返回 false。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由扁平 Task 重构而来
//-------------------------------------------------------------------------------------------------------------------
class MilestoneTask : public Task{
public:
    MilestoneTask(const std::string& name)
        : Task(name) {}

    MilestoneTask(const MilestoneTask&) = default;
    MilestoneTask& operator=(const MilestoneTask&) = default;
    ~MilestoneTask() override = default;

    unsigned int getDuration() const override { return 0; }
    bool canAllocateResource() const override { return false; }
};

#endif
