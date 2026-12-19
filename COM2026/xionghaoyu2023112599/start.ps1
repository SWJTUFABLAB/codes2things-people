#Requires -Version 5.1
<#
    HTML Log 本地启动 / 自检脚本
    ---------------------------------------------------------------
    做什么：
      1. 先跑一遍站点自检（死链、HTML 结构、四件套、离线依赖）
      2. 再起一个本地静态服务器，用浏览器打开，效果与 GitHub Pages 一致
      3. 端口被占用会自动换一个，不需要联网、不需要装任何东西

    用法（在本目录打开 PowerShell）：
      .\start.ps1                起服务并自动打开浏览器
      .\start.ps1 -CheckOnly     只检查，不启动服务
      .\start.ps1 -Port 9000     指定端口
      .\start.ps1 -NoBrowser     只起服务，不自动打开浏览器

    也可以直接双击 start.cmd（带自检后启动）或 check.cmd（只检查）。
#>
[CmdletBinding()]
param(
    [int]$Port = 8788,
    [switch]$CheckOnly,
    [switch]$NoBrowser
)

$ErrorActionPreference = 'Stop'

$root = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
$checker = Join-Path $root 'tools\check_site.py'
try { $Host.UI.RawUI.WindowTitle = 'HTML Log - 本地预览' } catch { }

function Write-Head([string]$Text) {
    Write-Host ''
    Write-Host "== $Text" -ForegroundColor Cyan
}

function Find-Python {
    $candidates = @(
        @{ Exe = 'python';  Args = @() },
        @{ Exe = 'python3'; Args = @() },
        @{ Exe = 'py';      Args = @('-3') }
    )
    foreach ($c in $candidates) {
        $cmd = Get-Command $c.Exe -ErrorAction SilentlyContinue
        if (-not $cmd) { continue }
        try {
            $ver = & $c.Exe @($c.Args + @('-c', 'import sys; print(sys.version_info.major)')) 2>$null
            if ("$ver".Trim() -eq '3') { return @{ Exe = $cmd.Source; Args = $c.Args } }
        }
        catch { }
    }
    return $null
}

function Test-PortBusy([int]$P) {
    $client = New-Object System.Net.Sockets.TcpClient
    try {
        $iar = $client.BeginConnect('127.0.0.1', $P, $null, $null)
        if ($iar.AsyncWaitHandle.WaitOne(300) -and $client.Connected) { return $true }
        return $false
    }
    catch { return $false }
    finally { $client.Close() }
}

function Wait-Server([int]$P, [int]$Seconds = 20) {
    $deadline = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $deadline) {
        try {
            $r = Invoke-WebRequest -UseBasicParsing -Uri "http://127.0.0.1:$P/index.html" -TimeoutSec 2
            if ($r.StatusCode -eq 200) { return $true }
        }
        catch { Start-Sleep -Milliseconds 400 }
    }
    return $false
}

# ------------------------------------------------------------------
Write-Head 'HTML Log 本地预览'
Write-Host "目录：$root"

if (-not (Test-Path (Join-Path $root 'index.html'))) {
    Write-Host ''
    Write-Host '✗ 当前目录下找不到 index.html，请在 html-log 仓库根目录运行此脚本。' -ForegroundColor Red
    exit 1
}

# 1. 自检 ---------------------------------------------------------
$python = Find-Python
$checkFailed = $false

if ($python) {
    if (Test-Path $checker) {
        Write-Head '站点自检'
        & $python.Exe @($python.Args + @($checker))
        if ($LASTEXITCODE -ne 0) { $checkFailed = $true }
    }
    else {
        Write-Host "! 未找到自检脚本：$checker（跳过检查）" -ForegroundColor Yellow
    }
}
else {
    Write-Host ''
    Write-Host '! 没有检测到 Python 3，跳过自检，也无法启动本地服务器。' -ForegroundColor Yellow
    Write-Host '  安装方式：https://www.python.org 下载后勾选 "Add Python to PATH"。'
    Write-Host '  临时方案：直接用浏览器打开 index.html（file:// 方式，功能基本正常）。'
    if (-not $CheckOnly) {
        if (-not $NoBrowser) { Start-Process (Join-Path $root 'index.html') }
    }
    exit 1
}

if ($CheckOnly) {
    Write-Host ''
    if ($checkFailed) {
        Write-Host '结果：检查未通过，请先按上面的提示修复。' -ForegroundColor Red
        exit 1
    }
    Write-Host '结果：检查通过。' -ForegroundColor Green
    exit 0
}

if ($checkFailed) {
    Write-Host ''
    Write-Host '! 自检发现问题，仍继续启动预览（方便肉眼确认）。' -ForegroundColor Yellow
}

# 2. 选一个空闲端口 -------------------------------------------------
$startPort = $Port
for ($i = 0; $i -lt 20; $i++) {
    if (-not (Test-PortBusy $Port)) { break }
    $Port++
}
if ($Port -ne $startPort) {
    Write-Host "! 端口 $startPort 已被占用，改用 $Port" -ForegroundColor Yellow
}

$url = "http://127.0.0.1:$Port/"

# 3. 启动服务器 -----------------------------------------------------
Write-Head '启动本地服务器'
$serverArgs = @($python.Args) + @('-m', 'http.server', "$Port", '--bind', '127.0.0.1')
$proc = Start-Process -FilePath $python.Exe -ArgumentList $serverArgs -WorkingDirectory $root -PassThru

if (-not (Wait-Server $Port)) {
    Write-Host "✗ 服务器没有在 $url 正常响应，可能端口被占用或 Python 启动失败。" -ForegroundColor Red
    try { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue } catch { }
    exit 1
}

Write-Host "✓ 服务已启动（进程 PID $($proc.Id)）"
Write-Host "✓ 预览地址：$url" -ForegroundColor Green

if (-not $NoBrowser) { Start-Process $url }

# 4. 使用说明 -------------------------------------------------------
Write-Host ''
Write-Host '页面清单：'
$pages = @(
    @{ File = 'index.html'; Name = '首页 · 实验进度总览' },
    @{ File = 'lab1.html';  Name = '实验一 · 串口通信 Hello World' },
    @{ File = 'lab2.html';  Name = '实验二 · 数字输出：LED 闪烁' },
    @{ File = 'lab3.html';  Name = '实验三 · 数字输入：按键状态读取' },
    @{ File = 'lab4.html';  Name = '实验四 · 模拟输出：呼吸灯' },
    @{ File = 'lab5.html';  Name = '实验五 · 模拟输入：光敏电阻采样' }
)
foreach ($p in $pages) {
    Write-Host ("  {0,-11} {1,-28} {2}{3}" -f $p.File, $p.Name, $url, $p.File)
}

Write-Host ''
Write-Host '提示：'
Write-Host '  · 本地预览和 GitHub Pages 的路径规则完全一致，这里能打开，线上就能打开。'
Write-Host '  · 服务器在另一个窗口运行（标题为 Python 路径），关闭该窗口即停止服务。'
Write-Host "  · 若浏览器缓存了旧页面，按 Ctrl+F5 强制刷新。"
Write-Host '  · 只做检查不启动服务：.\start.ps1 -CheckOnly'
Write-Host ''
Write-Host "按 Ctrl+C 结束本脚本不会自动关闭服务器窗口，请手动关闭 PID $($proc.Id) 对应的窗口。"
