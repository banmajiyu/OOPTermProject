//-------------------------------------------------------------------------------------------------------------------
//【文件名】: dependency.hpp
//【功能模块和目的】: 依赖关系实体定义。描述任务之间的先后关系（前驱/后继）。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 依赖类型改为 enum class DependencyType；访问器改为 getter 方法；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
#ifndef DEPENDENCY_HPP
#define DEPENDENCY_HPP

#include "Constant/dependency_type.hpp"

class Task;

//-------------------------------------------------------------------------------------------------------------------
//【类名】: Dependency
//【功能】: 依赖关系，描述任务之间的先后关系。是 Project 级别的结构。
//【接口说明】: getPre()/getSuc() 获取前驱/后继任务指针；getType()/getLag() 获取类型与延迟；
//             setPre()/setSuc() 仅由 Project 内部使用。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 公开引用成员改为 getter/setter 方法；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
class Dependency{
private:
    Task*          m_pPre;   //前驱任务指针（非拥有）
    Task*          m_pSuc;   //后继任务指针（非拥有）
    DependencyType m_Type;   //依赖类型
    int            m_iLag;   //延迟时间（可为负）

public:
    Dependency(Task* pre, Task* suc, DependencyType type, int lag)
        : m_pPre(pre), m_pSuc(suc), m_Type(type), m_iLag(lag) {}

    Dependency(const Dependency&) = default;
    Dependency& operator=(const Dependency&) = default;
    Dependency(Dependency&&) = default;
    Dependency& operator=(Dependency&&) = default;
    ~Dependency() = default;

    // 只读访问器
    Task*          getPre()  const { return m_pPre; }
    Task*          getSuc()  const { return m_pSuc; }
    DependencyType getType() const { return m_Type; }
    int            getLag()  const { return m_iLag; }

    // 写访问器（仅 Project 内部使用，用于 replaceTask）
    void setPre(Task* p) { m_pPre = p; }
    void setSuc(Task* s) { m_pSuc = s; }
};

#endif // DEPENDENCY_HPP