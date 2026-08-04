//-------------------------------------------------------------------------------------------------------------------
//【文件名】: resource.hpp
//【功能模块和目的】: 资源实体定义。描述资源的名称与单位成本。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 去掉 const 私有成员，改用 getter 方法以便存入 vector；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
#ifndef RESOURCE_HPP
#define RESOURCE_HPP

#include <string>

//-------------------------------------------------------------------------------------------------------------------
//【类名】: Resource
//【功能】: 资源实体，描述资源的名称与单位成本。
//【接口说明】: getName() 获取资源名称；getUnicost() 获取单位成本。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 访问器由公开引用改为 getter 方法；20260804 私有成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
class Resource{
private:
    std::string m_Name;     //资源名称
    double      m_rUnicost; //单位成本

public:
    Resource(const std::string& name, double unicost)
        : m_Name(name), m_rUnicost(unicost) {}

    Resource(const Resource&) = default;
    Resource& operator=(const Resource&) = default;
    Resource(Resource&&) = default;
    Resource& operator=(Resource&&) = default;
    ~Resource() = default;

    const std::string& getName()    const { return m_Name; }
    double             getUnicost() const { return m_rUnicost; }
};

#endif // RESOURCE_HPP