# 构建 AnimalWellSaveAnywhere 并复制到游戏根目录（文件名 xinput9_1_0.dll）。
#
# 用法：
#   pwsh -File scripts/build.ps1
#   pwsh -File scripts/build.ps1 -GameDir 'D:\steam\steamapps\common\Animal Well'

param(
    [string]$GameDir = '',
    [string]$Compiler = 'D:\Dev-Cpp\MinGW64\bin\g++.exe',
    [switch]$NoCopy
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($GameDir)) { $GameDir = $repoRoot }

$srcDir = Join-Path $repoRoot 'src\AnimalWellSaveAnywhere'
$outDir = Join-Path $repoRoot 'dist'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

if (-not (Test-Path -LiteralPath $Compiler)) { throw "找不到 g++：$Compiler" }
$sources = Get-ChildItem -LiteralPath $srcDir -Filter *.cpp | Sort-Object Name | ForEach-Object { $_.FullName }
$outDll = Join-Path $outDir 'xinput9_1_0.dll'

Write-Host '编译 AnimalWellSaveAnywhere ...'
& $Compiler -std=c++11 -O2 -Wall -Wextra -shared -static-libgcc -static-libstdc++ -o $outDll $sources -luser32
if ($LASTEXITCODE -ne 0) { throw "编译失败（exit $LASTEXITCODE）" }
Write-Host "构建完成：$outDll"

if (-not $NoCopy) {
    $target = Join-Path $GameDir 'xinput9_1_0.dll'
    Copy-Item -LiteralPath $outDll -Destination $target -Force
    Write-Host "已复制到：$target"
}
