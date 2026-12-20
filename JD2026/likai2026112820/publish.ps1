param([string]$Message)

$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot

$py = "C:\Users\A\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe"
if (-not (Test-Path -LiteralPath $py)) {
  $cmd = Get-Command python -ErrorAction SilentlyContinue
  if ($cmd -and $cmd.Source -notmatch 'WindowsApps') { $py = $cmd.Source }
  else { Write-Host "找不到 Python，请把脚本里的 py 改成你自己的 python 路径。" -ForegroundColor Red; exit 1 }
}

Write-Host "[1/3] 重新生成 html/ ..." -ForegroundColor Cyan
& $py "tools\build.py"
if ($LASTEXITCODE -ne 0) { Write-Host "build 失败" -ForegroundColor Red; exit 1 }

Write-Host "[2/3] 检查页面 ..." -ForegroundColor Cyan
& $py "tools\check.py"
if ($LASTEXITCODE -ne 0) { Write-Host "检查未通过，请先修正上面标出的问题。" -ForegroundColor Red; exit 1 }

if (-not $Message) { $Message = Read-Host "提交说明（直接回车用默认：更新站点内容）" }
if ([string]::IsNullOrWhiteSpace($Message)) { $Message = "更新站点内容" }

git add -A
$changes = git status --porcelain
if (-not $changes) { Write-Host "没有可提交的改动。" -ForegroundColor Yellow; exit 0 }

git commit -m $Message
if ($LASTEXITCODE -ne 0) { Write-Host "commit 失败" -ForegroundColor Red; exit 1 }

$ssh = "C:/Windows/System32/OpenSSH/ssh.exe"
if (Test-Path -LiteralPath $ssh) { $env:GIT_SSH = $ssh }

Write-Host "[3/3] 推送到 Gitee ..." -ForegroundColor Cyan
git push
if ($LASTEXITCODE -eq 0) {
  Write-Host "完成：https://gitee.com/likaiqqqqqq/sukura" -ForegroundColor Green
} else {
  Write-Host "推送失败，请把红字发给 AI。" -ForegroundColor Red
}