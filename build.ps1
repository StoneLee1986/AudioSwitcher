# 用 MinGW-w64 编译「音源切换」（原生版）
# 用法：在 PowerShell 里执行  .\build.ps1

$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$gxx = 'C:\mingw64\bin\g++.exe'
if (-not (Test-Path $gxx)) { $gxx = 'g++' }

$windres = 'C:\mingw64\bin\windres.exe'
if (-not (Test-Path $windres)) { $windres = 'windres' }

New-Item -ItemType Directory -Force -Path build | Out-Null

$src = (Get-ChildItem src\*.cpp | ForEach-Object { '"' + $_.FullName + '"' }) -join ' '
$libs = '-lole32 -loleaut32 -luuid -lshell32 -lgdiplus -lshlwapi -luser32 -lgdi32 -ladvapi32'
$flags = '-std=c++17 -O2 -s -municode -mwindows -DUNICODE -D_UNICODE -static -static-libgcc -static-libstdc++'

Write-Host '编译版本资源...'
& cmd /c "$windres --codepage=65001 -O coff -o build\app_res.o resources\app.rc"
if ($LASTEXITCODE -ne 0) { throw '资源编译失败' }

Write-Host '编译主程序...'
& cmd /c "$gxx $flags -o build\音源切换.exe $src build\app_res.o $libs"
if ($LASTEXITCODE -ne 0) { throw '主程序编译失败' }

Write-Host '编译调试工具 defdev.exe（查看当前默认输出设备）...'
& cmd /c "$gxx -std=c++17 -O2 -municode -o build\defdev.exe tools\defdev.cpp -lole32 -luuid"

Write-Host '编译调试工具 setdef.exe（list / set N）...'
& cmd /c "$gxx -std=c++17 -O2 -municode -o build\setdef.exe tools\setdef.cpp -lole32 -luuid"

Get-ChildItem build\*.exe | Select-Object Name, Length | Format-Table -AutoSize
Write-Host '完成。'