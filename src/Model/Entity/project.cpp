//-------------------------------------------------------------------------------------------------------------------
//【文件名】: project.cpp
//【功能模块和目的】: 项目聚合根实现。统一管理实体增删、DAG 检测、验证与 CPM 计算。
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现增删联动清理、isDAG()、validate() 与 CPM 计算
//-------------------------------------------------------------------------------------------------------------------
#include "Entity/project.hpp"
#include "IO/importer.hpp"
#include "IO/exporter.hpp"
#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>

// ═══════════════════════════════════════════════════════════════
//  增删管理
// ═══════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::addTask
//【函数功能】: 添加任务，取得任务的所有权。名称不可与已有任务重复（要求 2.3.3）
//【参数】: task - 输入参数，待添加的任务（unique_ptr，所有权移交）
//【返回值】: bool —— true 添加成功；false 任务为空或名称重复
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由 set 改为 vector<unique_ptr>；20260805 增加名称唯一性检查
//-------------------------------------------------------------------------------------------------------------------
bool Project::addTask(std::unique_ptr<Task> task) {
    if (!task) return false;
    for (const auto& t : m_Tasks) {
        if (t->name == task->name) return false;   //名称不可重复
    }
    m_Tasks.push_back(std::move(task));
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::addResource
//【函数功能】: 添加资源。名称不可与已有资源重复（要求 2.3.10）
//【参数】: name - 输入参数，资源名称；unicost - 输入参数，单位成本
//【返回值】: bool —— true 添加成功；false 名称重复
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由 set 改为 vector；20260805 增加名称唯一性检查
//-------------------------------------------------------------------------------------------------------------------
bool Project::addResource(const std::string& name, double unicost) {
    for (const auto& r : m_Resources) {
        if (r.getName() == name) return false;   //名称不可重复
    }
    m_Resources.emplace_back(name, unicost);
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::addDependency
//【函数功能】: 添加依赖关系，添加后立即检查 DAG，若成环则回滚
//【参数】: preIdx - 输入参数，前驱任务索引；sucIdx - 输入参数，后继任务索引；
//        type - 输入参数，依赖类型；lag - 输入参数，延迟时间
//【返回值】: bool —— true 添加成功；false 索引越界、存在重复依赖或添加后成环
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 改为索引式 API；20260805 增加重复依赖检查（要求 2.3.8）
//-------------------------------------------------------------------------------------------------------------------
bool Project::addDependency(size_t preIdx, size_t sucIdx,
                            DependencyType type, int lag) {
    if (preIdx >= m_Tasks.size() || sucIdx >= m_Tasks.size())
        return false;

    Task* pre = m_Tasks[preIdx].get();
    Task* suc = m_Tasks[sucIdx].get();

    // 不允许存在两对前驱、后继完全相同的依赖（要求 2.3.8）
    for (const auto& dep : m_Dependencies) {
        if (dep.getPre() == pre && dep.getSuc() == suc) return false;
    }

    // 先添加
    m_Dependencies.emplace_back(pre, suc, type, lag);

    // 立即检查 DAG，违反则回滚
    if (!isDAG()) {
        m_Dependencies.pop_back();
        return false;
    }
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::addAllocation
//【函数功能】: 为 BasicTask 添加资源分配，里程碑任务拒绝分配
//【参数】: taskIdx - 输入参数，任务索引；resourceIdx - 输入参数，资源索引；amount - 输入参数，数量
//【返回值】: bool —— true 成功；false 索引越界或目标为非 BasicTask
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 分配移入 BasicTask 内部
//-------------------------------------------------------------------------------------------------------------------
bool Project::addAllocation(size_t taskIdx, size_t resourceIdx,
                            unsigned int amount) {
    if (taskIdx >= m_Tasks.size() || resourceIdx >= m_Resources.size())
        return false;
    if (amount == 0) return false;   //分配数量必须为正（要求 1.1）

    auto* bt = dynamic_cast<BasicTask*>(m_Tasks[taskIdx].get());
    if (!bt) return false;  // MilestoneTask 不接受资源分配

    bt->addAllocation(&m_Resources[resourceIdx], amount);
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::removeTask
//【函数功能】: 删除任务，并同步清理引用该任务的全部依赖
//【参数】: index - 输入参数，任务索引
//【返回值】: bool —— true 成功；false 索引越界
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 联动清理 Dependency
//-------------------------------------------------------------------------------------------------------------------
bool Project::removeTask(size_t index) {
    if (index >= m_Tasks.size()) return false;

    Task* target = m_Tasks[index].get();

    // 1. 清理所有引用该 Task 的 Dependency
    m_Dependencies.erase(
        std::remove_if(m_Dependencies.begin(), m_Dependencies.end(),
            [target](const Dependency& dep) {
                return dep.getPre() == target || dep.getSuc() == target;
            }),
        m_Dependencies.end());

    // 2. 删除 Task（unique_ptr 自动释放）
    m_Tasks.erase(m_Tasks.begin() + static_cast<long long>(index));
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::removeResource
//【函数功能】: 删除资源，并清理所有 BasicTask 中引用该资源的分配
//【参数】: index - 输入参数，资源索引
//【返回值】: bool —— true 成功；false 索引越界
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 联动清理 Allocation
//-------------------------------------------------------------------------------------------------------------------
bool Project::removeResource(size_t index) {
    if (index >= m_Resources.size()) return false;

    Resource* target = &m_Resources[index];

    // 清理所有 BasicTask 中引用该 Resource 的 Allocation
    for (auto& t : m_Tasks) {
        auto* bt = dynamic_cast<BasicTask*>(t.get());
        if (bt) {
            // 需要重建分配列表，移除引用 target 的项
            // 由于 Allocation 不支持直接比较，这里收集要保留的
            const auto& allocs = bt->allocations;
            std::vector<Allocation> kept;
            for (const auto& a : allocs) {
                if (a.getResource() != target) {
                    kept.push_back(a);
                }
            }
            // 用保留的替换
            bt->clearAllocations();
            for (auto& a : kept) {
                bt->addAllocation(const_cast<Resource*>(a.getResource()), a.getAmount());
            }
        }
    }

    // 删除 Resource（可能使已有的 Allocation 指针失效，
    // 但上一步已清理完毕）
    m_Resources.erase(m_Resources.begin() + static_cast<long long>(index));
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::removeDependency
//【函数功能】: 删除指定索引的依赖关系
//【参数】: index - 输入参数，依赖索引
//【返回值】: bool —— true 成功；false 索引越界
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
bool Project::removeDependency(size_t index) {
    if (index >= m_Dependencies.size()) return false;
    m_Dependencies.erase(m_Dependencies.begin() + static_cast<long long>(index));
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::removeAllocation
//【函数功能】: 删除指定任务的指定资源分配
//【参数】: taskIdx - 输入参数，任务索引；allocIdx - 输入参数，分配索引
//【返回值】: bool —— true 成功；false 索引越界或任务非 BasicTask
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 分配移入 BasicTask 内部
//-------------------------------------------------------------------------------------------------------------------
bool Project::removeAllocation(size_t taskIdx, size_t allocIdx) {
    if (taskIdx >= m_Tasks.size()) return false;
    auto* bt = dynamic_cast<BasicTask*>(m_Tasks[taskIdx].get());
    if (!bt) return false;
    if (allocIdx >= bt->allocations.size()) return false;
    bt->removeAllocation(allocIdx);
    return true;
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::replaceTask
//【函数功能】: 替换任务（用于 BasicTask 与 MilestoneTask 间的类型转换），自动更新依赖指针
//【参数】: index - 输入参数，被替换任务的索引；newTask - 输入参数，新任务（unique_ptr）
//【返回值】: bool —— true 成功；false 索引越界或 newTask 为空
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 新增
//-------------------------------------------------------------------------------------------------------------------
bool Project::replaceTask(size_t index, std::unique_ptr<Task> newTask) {
    if (index >= m_Tasks.size() || !newTask) return false;
    Task* oldPtr = m_Tasks[index].get();
    Task* newPtr = newTask.get();

    // 更新所有 Dependency 中的指针
    for (auto& dep : m_Dependencies) {
        if (dep.getPre() == oldPtr) dep.setPre(newPtr);
        if (dep.getSuc() == oldPtr) dep.setSuc(newPtr);
    }

    // 替换
    m_Tasks[index] = std::move(newTask);
    return true;
}

// ═══════════════════════════════════════════════════════════════
//  索引访问
// ═══════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::getTask
//【函数功能】: 按索引获取任务指针
//【参数】: index - 输入参数，任务索引
//【返回值】: Task* —— 任务指针；越界返回 nullptr
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由 set 改为 vector 索引访问
//-------------------------------------------------------------------------------------------------------------------
Task* Project::getTask(size_t index) {
    if (index >= m_Tasks.size()) return nullptr;
    return m_Tasks[index].get();
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::getTask
//【函数功能】: 按索引获取任务指针（const 版本）
//【参数】: index - 输入参数，任务索引
//【返回值】: const Task* —— 任务指针；越界返回 nullptr
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
const Task* Project::getTask(size_t index) const {
    if (index >= m_Tasks.size()) return nullptr;
    return m_Tasks[index].get();
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::getResource
//【函数功能】: 按索引获取资源指针
//【参数】: index - 输入参数，资源索引
//【返回值】: Resource* —— 资源指针；越界返回 nullptr
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 由 set 改为 vector 索引访问
//-------------------------------------------------------------------------------------------------------------------
Resource* Project::getResource(size_t index) {
    if (index >= m_Resources.size()) return nullptr;
    return &m_Resources[index];
}

// ═══════════════════════════════════════════════════════════════
//  DAG 检测（拓扑排序 / Kahn 算法）
// ═══════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::isDAG
//【函数功能】: 检测依赖图是否为有向无环图（DAG），使用 Kahn 拓扑排序算法
//【参数】: 无
//【返回值】: bool —— true 无环；false 存在环
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现 Kahn 算法
//             20260804 补充注释
//-------------------------------------------------------------------------------------------------------------------
bool Project::isDAG() const {
    if (m_Tasks.empty()) return true;   // 没有任务，天然是DAG

    // 建立 Task指针 -> 数组下标 的映射，方便构建邻接表
    std::unordered_map<const Task*, size_t> taskToIdx;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        taskToIdx[m_Tasks[i].get()] = i;
    }

    // 计算入度
    std::vector<int> indegree(m_Tasks.size(), 0);
    // 邻接表（后继列表）
    std::vector<std::vector<size_t>> adj(m_Tasks.size());

    // 遍历所有依赖关系，构建有向图
    for (const auto& dep : m_Dependencies) {
        auto preIt = taskToIdx.find(dep.getPre());  // 前驱任务
        auto sucIt = taskToIdx.find(dep.getSuc());  // 后驱任务

        // 依赖指向的任务不在本项目内 → 悬空依赖，跳过，不参与环路判断
        if (preIt == taskToIdx.end() || sucIt == taskToIdx.end())
            continue;  // 悬空引用，由 validate 处理
        adj[preIt->second].push_back(sucIt->second);    // 添加边
        indegree[sucIt->second]++;                      // 后继节点入度+1
    }

    // Kahn 拓扑排序
    std::queue<size_t> q;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        if (indegree[i] == 0) q.push(i);    // 入度为0的节点入队列
    }

    size_t visitedCount = 0;
    while (!q.empty()) {
        size_t u = q.front(); q.pop();
        visitedCount++;

        // 遍历u所有后继，删除u->v这条边
        for (size_t v : adj[u]) {
            // 入度变为0，代表所有前置条件完成，可以处理
            if (--indegree[v] == 0) q.push(v);
        }
    }

    // 所有节点都被访问 = 无环；未访问的节点全部处于环路中
    return visitedCount == m_Tasks.size();
}

// ═══════════════════════════════════════════════════════════════
//  验证
// ═══════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::validate
//【函数功能】: 验证项目合法性：无环、依赖引用有效、分配引用有效、无孤立任务
//【参数】: 无
//【返回值】: bool —— true 合法；false 非法（并更新 m_bIsValid）
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现 a/b/c/d 四项检查；20260804 成员按规范加 m_ 前缀
//-------------------------------------------------------------------------------------------------------------------
bool Project::validate() {
    // a. 严格 DAG（无环）
    // isDAG 内部会自动跳过悬空依赖，所以这里第一步先判环，后续再专门检查悬空指针。
    if (!isDAG()) {
        m_bIsValid = false;
        return false;
    }

    // b. 所有 Dependency 引用的 Task 都存在
    //    （Dependency 存的是指针，只要能解引用即可；
    //     删除 Task 时已同步清理 Dependency，此处为防御性检查）
    std::unordered_set<const Task*> taskSet;
    for (const auto& t : m_Tasks) {
        taskSet.insert(t.get());
    }
    for (const auto& dep : m_Dependencies) {
        // 只要前驱 / 后继指针不在集合中 → 依赖了一个已经被删除、不属于本项目的任务（悬空指针），校验失败
        if (taskSet.find(dep.getPre()) == taskSet.end() ||
            taskSet.find(dep.getSuc()) == taskSet.end()) {
            m_bIsValid = false;
            return false;
        }
    }

    // c. 所有 Allocation 引用的 Resource 都存在
    std::unordered_set<const Resource*> resourceSet;
    for (const auto& r : m_Resources) {
        resourceSet.insert(&r);
    }
    for (const auto& t : m_Tasks) {
        auto* bt = dynamic_cast<const BasicTask*>(t.get());
        if (bt) /*只有普通任务才能分配*/ {
            for (const auto& alloc : bt->allocations) {
                if (resourceSet.find(alloc.getResource()) == resourceSet.end()) {
                    // 分配引用的资源不在项目资源列表
                    m_bIsValid = false;
                    return false;
                }
                if (alloc.getAmount() == 0) {
                    // 不能分配 0 个资源
                    m_bIsValid = false;
                    return false;
                }
            }
        }
    }

    // d. 无孤立/悬挂节点（非里程碑节点入度+出度不同时为 0）
    std::vector<int> indegree(m_Tasks.size(), 0);
    std::vector<int> outdegree(m_Tasks.size(), 0);
    std::unordered_map<const Task*, size_t> taskToIdx;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        taskToIdx[m_Tasks[i].get()] = i;
    }
    // 统计每个任务的入度和出度
    for (const auto& dep : m_Dependencies) {
        auto preIt = taskToIdx.find(dep.getPre());
        auto sucIt = taskToIdx.find(dep.getSuc());
        if (preIt != taskToIdx.end() && sucIt != taskToIdx.end()) {
            outdegree[preIt->second]++;
            indegree[sucIt->second]++;
        }
    }
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        // 里程碑任务不检查孤立/悬挂
        if (dynamic_cast<MilestoneTask*>(m_Tasks[i].get())) continue;
        if (indegree[i] == 0 && outdegree[i] == 0) {
            // 孤立/悬挂节点
            m_bIsValid = false;
            return false;
        }
    }

    m_bIsValid = true;
    return true;
}

// ═══════════════════════════════════════════════════════════════
//  CPM 计算
// ═══════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::forwardPropagation
//【函数功能】: CPM 正向传播。按拓扑序计算每个任务的最早开始/最早结束时间 ES/EF 及总工期
//【参数】: 无
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现，支持 FS/SS/FF/SF 四种依赖类型
//-------------------------------------------------------------------------------------------------------------------
void Project::forwardPropagation() {
    if (m_Tasks.empty()) return;

    // 建立 Task* → 索引 映射
    std::unordered_map<const Task*, size_t> taskToIdx;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        taskToIdx[m_Tasks[i].get()] = i;
    }

    // 计算入度 + 邻接表
    std::vector<int> indegree(m_Tasks.size(), 0);
    std::vector<std::vector<std::pair<size_t, const Dependency*>>> adj(m_Tasks.size());
    for (const auto& dep : m_Dependencies) {
        auto preIt = taskToIdx.find(dep.getPre());
        auto sucIt = taskToIdx.find(dep.getSuc());
        if (preIt == taskToIdx.end() || sucIt == taskToIdx.end()) continue;
        adj[preIt->second].emplace_back(sucIt->second, &dep);
        indegree[sucIt->second]++;
    }

    // 拓扑排序 + 计算 ES/EF
    std::queue<size_t> q;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        Task* t = m_Tasks[i].get();
        t->setES(0);
        t->setEF(static_cast<int>(t->getDuration()));
        if (indegree[i] == 0) q.push(i);
    }

    while (!q.empty()) {
        size_t uIdx = q.front(); q.pop();
        Task* u = m_Tasks[uIdx].get();

        for (const auto& [vIdx, dep] : adj[uIdx]) {
            Task* v = m_Tasks[vIdx].get();

            // 根据依赖类型计算 v 的 ES
            int candidateES = 0;
            switch (dep->getType()) {
            case DependencyType::FS:
                candidateES = u->ef + dep->getLag();
                break;
            case DependencyType::SS:
                candidateES = u->es + dep->getLag();
                break;
            case DependencyType::FF:
                candidateES = u->ef + dep->getLag() - static_cast<int>(v->getDuration());
                break;
            case DependencyType::SF:
                candidateES = u->es + dep->getLag() - static_cast<int>(v->getDuration());
                break;
            }

            if (candidateES > v->es) {
                v->setES(candidateES);
                v->setEF(candidateES + static_cast<int>(v->getDuration()));
            }

            if (--indegree[vIdx] == 0) q.push(vIdx);
        }
    }

    // 计算总工期
    m_iTotalDuration = 0;
    for (const auto& t : m_Tasks) {
        if (t->ef > m_iTotalDuration) m_iTotalDuration = t->ef;
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::backwardPropagation
//【函数功能】: CPM 反向传播。按逆拓扑序计算每个任务的最迟开始/最迟结束时间 LS/LF
//【参数】: 无
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现，支持 FS/SS/FF/SF 四种依赖类型
//-------------------------------------------------------------------------------------------------------------------
void Project::backwardPropagation() {
    if (m_Tasks.empty()) return;

    // 建立 Task* → 索引 映射
    std::unordered_map<const Task*, size_t> taskToIdx;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        taskToIdx[m_Tasks[i].get()] = i;
        m_Tasks[i]->setLS(m_iTotalDuration);
        m_Tasks[i]->setLF(m_iTotalDuration);
    }

    // 出度 + 逆邻接表
    std::vector<int> outdegree(m_Tasks.size(), 0);
    std::vector<std::vector<std::pair<size_t, const Dependency*>>> revAdj(m_Tasks.size());
    for (const auto& dep : m_Dependencies) {
        auto preIt = taskToIdx.find(dep.getPre());
        auto sucIt = taskToIdx.find(dep.getSuc());
        if (preIt == taskToIdx.end() || sucIt == taskToIdx.end()) continue;
        revAdj[sucIt->second].emplace_back(preIt->second, &dep);
        outdegree[preIt->second]++;
    }

    // 反向拓扑排序
    std::queue<size_t> q;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        if (outdegree[i] == 0) {
            Task* t = m_Tasks[i].get();
            t->setLF(m_iTotalDuration);
            t->setLS(m_iTotalDuration - static_cast<int>(t->getDuration()));
            q.push(i);
        }
    }

    while (!q.empty()) {
        size_t vIdx = q.front(); q.pop();
        Task* v = m_Tasks[vIdx].get();

        for (const auto& [uIdx, dep] : revAdj[vIdx]) {
            Task* u = m_Tasks[uIdx].get();

            int candidateLF = 0;

            // 根据四种搭接关系，计算这条约束要求v必须满足的最早开始时间
            switch (dep->getType()) {
            case DependencyType::FS:
                candidateLF = v->ls - dep->getLag();
                break;
            case DependencyType::SS:
                candidateLF = v->ls - dep->getLag() + static_cast<int>(u->getDuration());
                break;
            case DependencyType::FF:
                candidateLF = v->lf - dep->getLag();
                break;
            case DependencyType::SF:
                candidateLF = v->lf - dep->getLag() + static_cast<int>(u->getDuration());
                break;
            }

            // 规则：任务的最早开始时间，取所有前置约束算出的最大值
            if (candidateLF < u->lf || u->lf == m_iTotalDuration) {
                u->setLF(candidateLF);
                u->setLS(candidateLF - static_cast<int>(u->getDuration()));
            }
            
            // 当前这条前置处理完毕；入度-1。所有前置都处理完才能继续向后传播
            if (--outdegree[uIdx] == 0) q.push(uIdx);
        }
    }
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::genCriticalPath
//【函数功能】: 生成关键路径。浮动为零（ES=LS 且 EF=LF）的任务即为关键任务，
//              并按拓扑序排序后输出（要求 2.5.2⑤）。
//【参数】: 无
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 20260803 完整实现；20260805 关键路径按拓扑序排序
//-------------------------------------------------------------------------------------------------------------------
void Project::genCriticalPath() {
    m_CriticalPath.clear();

    // 先收集全部关键任务（总时差 = 0）
    for (const auto& t : m_Tasks) {
        if (t->es == t->ls && t->ef == t->lf) {
            m_CriticalPath.push_back(t.get());
        }
    }

    // Kahn 拓扑排序，得到每个任务的拓扑序（用于关键路径排序）
    std::unordered_map<const Task*, size_t> taskToIdx;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        taskToIdx[m_Tasks[i].get()] = i;
    }
    std::vector<int> indegree(m_Tasks.size(), 0);
    std::vector<std::vector<size_t>> adj(m_Tasks.size());
    for (const auto& dep : m_Dependencies) {
        auto preIt = taskToIdx.find(dep.getPre());
        auto sucIt = taskToIdx.find(dep.getSuc());
        if (preIt == taskToIdx.end() || sucIt == taskToIdx.end()) continue;
        adj[preIt->second].push_back(sucIt->second);
        indegree[sucIt->second]++;
    }
    std::queue<size_t> q;
    for (size_t i = 0; i < m_Tasks.size(); ++i) {
        if (indegree[i] == 0) q.push(i);
    }
    std::vector<size_t> topoOrder;
    while (!q.empty()) {
        size_t u = q.front(); q.pop();
        topoOrder.push_back(u);
        for (size_t v : adj[u]) {
            if (--indegree[v] == 0) q.push(v);
        }
    }
    std::unordered_map<size_t, size_t> rank;
    for (size_t i = 0; i < topoOrder.size(); ++i) {
        rank[topoOrder[i]] = i;
    }

    // 按拓扑序稳定排序关键路径
    std::stable_sort(m_CriticalPath.begin(), m_CriticalPath.end(),
                     [&](const Task* a, const Task* b) {
                         return rank[taskToIdx[a]] < rank[taskToIdx[b]];
                     });
}

// ═══════════════════════════════════════════════════════════════
//  导入／导出
// ═══════════════════════════════════════════════════════════════

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::importFrom
//【函数功能】: 通过导入器从数据源导入项目数据
//【参数】: imp - 输入参数，导入器（策略）；source - 输入参数，数据源
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
void Project::importFrom(Importer& imp, const std::string& source) {
    imp.import(*this, source);
}

//-------------------------------------------------------------------------------------------------------------------
//【函数名称】: Project::exportTo
//【函数功能】: 通过导出器将项目数据写出到目标
//【参数】: exp - 输入参数，导出器（策略）；destination - 输入参数，目标
//【返回值】: void
//【开发者及日期】: 罗江明，20260709
//【更改记录】: 无
//-------------------------------------------------------------------------------------------------------------------
void Project::exportTo(Exporter& exp, const std::string& destination) const {
    exp.exportProject(*this, destination);
}
