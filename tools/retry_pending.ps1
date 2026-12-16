# 网络恢复后自动完成：重试 github 学生仓库克隆 + 提交 + 推送
# 由 automation 定时调用，全部完成后各步骤为空操作
Set-Location 'C:\ljhome\dev\codes2things_Htmllog_example'
$py = 'C:\Users\leedser\AppData\Local\Programs\Python\Python312\python.exe'
$env:PYTHONIOENCODING = 'utf-8'

# 1) GitHub 连通性检查：不通直接等下一轮
git ls-remote --exit-code origin main 2>$null | Out-Null
if ($LASTEXITCODE -ne 0) {
    Write-Output "$(Get-Date -Format 'yyyy-MM-dd HH:mm') github offline, skip"
    exit 0
}

# 2) 重试 3 个因 github 断网失败的学生仓库
foreach ($sid in '2026112698', '2026112709', '2026112775') {
    & $py tools\sync_students.py --only $sid | Out-Null
}

# 3) 有变更则提交，有未推送提交则推送
git add -A 2>$null | Out-Null
if (git diff --cached --name-only) {
    git commit -m "auto: sync pending student sites" --quiet
}
$ahead = git rev-list --count origin/main..HEAD
if ([int]$ahead -gt 0) {
    git push origin main
    Write-Output "$(Get-Date -Format 'yyyy-MM-dd HH:mm') pushed $ahead commit(s)"
} else {
    Write-Output "$(Get-Date -Format 'yyyy-MM-dd HH:mm') up to date"
}
