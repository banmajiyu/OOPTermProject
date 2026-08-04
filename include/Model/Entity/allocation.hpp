//-------------------------------------------------------------------------------------------------------------------
//【文件名】: allocation.hpp
//【功能模块和目的】: 资源分配实体定义。记录任务对某个资源的消耗情况，由 BasicTask 持有。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 简化为 Resource* + amount，去掉 Task* 成员；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
#ifndef ALLOCATION_HPP
#define ALLOCATION_HPP

class Resource;

//-------------------------------------------------------------------------------------------------------------------
//【类名】: Allocation
//【功能】: 资源分配，Task 级别的负载。只记录消耗哪个资源、消耗多少，所属 Task 由容器隐含。
//【接口说明】: getResource() 获取资源指针；getAmount() 获取分配数量。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 去掉 Task* 成员，访问器改为 getter 方法；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
class Allocation{
private:
    Resource*    m_pRes;     //资源指针（非拥有）
    unsigned int m_uiAmount; //分配数量

public:
    Allocation(Resource* res, unsigned int amount)
        : m_pRes(res), m_uiAmount(amount) {}

    Allocation(const Allocation&) = default;
    Allocation& operator=(const Allocation&) = default;
    Allocation(Allocation&&) = default;
    Allocation& operator=(Allocation&&) = default;
    ~Allocation() = default;

    Resource*    getResource() const { return m_pRes; }
    unsigned int getAmount()   const { return m_uiAmount; }
};

#endif