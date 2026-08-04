# OOP Program Design

## Pipeline

1. 导入并读取文件
2. 根据文件类型选择解析器（目前仅ppm）
3. 使用ppm解析器解析，生成原始Project对象
4. 验证Project对象：
   a. 严格DAG（无环）
   b. 无孤立任务（每个任务至少有一个前驱或后继，起始任务除外）
   c. 所有依赖引用的任务ID真实存在
   d. 所有资源分配引用的任务ID和资源ID真实存在，且数量>0
   e. 依赖类型合法（FS/SS/FF/SF）
5. 执行CPM计算（正向+反向），得到：
   - 每个任务的ES/EF/LS/LF
   - 项目总工期（max EF）
   - 关键路径上的任务列表
6. 项目就绪，进入交互模式
   ...
7. 导出时：
   a. （可选）断言项目已验证且已计算，但不再重新验证
   b. 创建空文件
   c. 按PPM格式写入所有任务、依赖、资源、分配信息

类分配：

0.0 main
0.1 cmd_reader(View)
0.2 cmd_handler(core of View)命令调度
0.-1 reactor(View)

1.1 importer
2.0 ppm_importer
3.0 ppm_parser

4.0 validator(virtual)
4.1 ppm_validator
5.0 cpm_caculator
5.1 forward_prapagation
5.2 backward_prapagation
5.3 gen_key_route

6.0 cmd(virtual)
6.0 cmd_reader
6.1 cmd_handler
6.2 reactor

6.3 cmd_help
6.3.1 cmd_help_cmd
6.3.2 cmd_help_type

6.4 cmd_import
6.4.1 cmd_import_route
6.4.2 cmd_import_direct

6.5 cmd_export

6.6 cmd_list
6.6.1 cmd_list_all
6.6.2 cmd_list_task
6.6.3 cmd_list_dependency
6.6.4 cmd_list_resource
6.6.5 cmd_list_info

6.7 cmd_delete
6.7.1 cmd_delete_task
6.7.2 cmd_delete_dependency_task
6.7.3 cmd_delete_dependency_pre
6.7.4 cmd_delete_dependency_suc

6.8 cmd_add
6.9 cmd_set
6.10 cmd_allocate
6.11 cmd_exit

## View

以命令行形式控制。

```cmd
# all commands(ignore the upper/lower difference)

# help

help            # list all msg of cmds
help <cmd>      # list the msg of the given cmd
help <type>     # list the msg of the given type(only ppm is supported now)

# import & export

import <route>  # import a project file
import <name>   # file must in the root
export <type> <route> <name> 
# type default = .ppm
# route default = root
# name cannot be empty

# list

list --all            # list all msg of the project
list -task --all      # list all task msg by order
list -task <ID>    # list the Successors and Predecessors and msg of the ordered task
list -dependency --all # list all dependencies
list -resource --all   # list all resources
list info           # list the statistic information of the whole project

# delete

delete -task <ID>  # delete the task with its dependencies and resource dependencies by order
delete -dependency <taskID> # delete the dependency of the ordered task
delete -dependency -pre <PreTaskID>
delete -dependency -suc <SucTaskID>

# add

add -task <name> <timelimit>  # add a task with name and timelimit, if timelimit is 0, create MilestoneTask else BasicTask
add -dependency -pre <PreTaskID> -suc <SucTaskID> -type <type> -lag <Lag>
add -resource <name> <cost> <quantity> # add a resource object

# set

set -task <ID> --name <name> --timelimit <timelimit> # set the ordered task's name OR timelimit

# allocate

allocate <rscID> <taskID>   # allocate the ordered resource to the ordered task

# else

exit  # exit the program
```

## Controller

## Model
