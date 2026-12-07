# 目的：用本机Visual Studio 2022编译C++工程。只在项目目录生成build和release，不修改系统环境变量。
param([switch]$Test)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $root
$locator=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if(-not (Test-Path -LiteralPath $locator)){throw '未找到Visual Studio Installer。请安装Visual Studio 2022，并勾选“使用C++的桌面开发”。'}
$installation=& $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(-not $installation){throw '缺少Visual Studio C++编译器，请在安装器中添加“使用C++的桌面开发”。'}
$cmake=Join-Path $installation 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
if(-not (Test-Path -LiteralPath $cmake)){throw '缺少CMake组件，请在Visual Studio Installer中安装“适用于Windows的C++ CMake工具”。'}
& $cmake --preset vs2022-x64
if($LASTEXITCODE -ne 0){throw 'CMake配置失败，请查看上面的报错。'}
& $cmake --build --preset release --parallel 4
if($LASTEXITCODE -ne 0){throw '编译失败，请查看上面的报错。'}
New-Item -ItemType Directory -Path 'release' -Force | Out-Null
Copy-Item -LiteralPath 'build\Release\TheQuietAnnex.exe' -Destination 'release\TheQuietAnnex.exe' -Force
Copy-Item -LiteralPath 'shaders' -Destination 'release' -Recurse -Force
if($Test){
    & '.\release\TheQuietAnnex.exe' --self-test --test-output docs/self-test.json
    if($LASTEXITCODE -ne 0){throw '布局或碰撞测试失败。'}
}
Write-Host '编译成功。双击“运行后室.cmd”，成功标志：出现第一人称场景和右上角小地图。'
