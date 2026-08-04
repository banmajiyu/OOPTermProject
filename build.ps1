#-------------------------------------------------------------------------------------------------------------------
#【文件名】: build.ps1
#【功能模块和目的】: Windows PowerShell 下的项目编译脚本。将全部源文件编译为 main.exe。
#                   说明：PowerShell 不支持 Bash 的行尾 "\" 续行符，也不自动展开 "*.cpp" 通配符，
#                         故此处显式列出全部源文件，并写为单行命令。
#【开发者及日期】: 罗江明，20260804
#【更改记录】: 无
#-------------------------------------------------------------------------------------------------------------------
$ErrorActionPreference = "Stop"

g++ -std=c++17 -I include -I include/Model -I include/Model/Entity -I include/Model/IO -I include/Model/Constant -I include/Model/DTO -I include/Controller -I include/View -o main.exe src/main.cpp src/Controller/cmd_handler.cpp src/Model/Entity/allocation.cpp src/Model/Entity/dependency.cpp src/Model/Entity/project.cpp src/Model/Entity/resource.cpp src/Model/Entity/task.cpp src/Model/IO/io_format_registry.cpp src/Model/IO/ppm_exporter.cpp src/Model/IO/ppm_importer.cpp src/Model/IO/ppm_parser.cpp src/View/cmd_reader.cpp src/View/console_ui.cpp src/View/reactor.cpp src/View/terminal.cpp

if ($LASTEXITCODE -eq 0) {
    Write-Host "BUILD OK -> main.exe" -ForegroundColor Green
} else {
    Write-Host "BUILD FAILED (exit code $LASTEXITCODE)" -ForegroundColor Red
    exit $LASTEXITCODE
}
