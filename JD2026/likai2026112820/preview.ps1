$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot

$py = "C:\Users\A\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe"
if (-not (Test-Path -LiteralPath $py)) {
  $cmd = Get-Command python -ErrorAction SilentlyContinue
  if ($cmd -and $cmd.Source -notmatch 'WindowsApps') { $py = $cmd.Source }
  else { Write-Host "找不到 Python。" -ForegroundColor Red; exit 1 }
}

$run = Start-Process -FilePath $py -ArgumentList @("-m","http.server","8765","--bind","127.0.0.1","--directory","html") -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 1
Start-Process "http://127.0.0.1:8765/"
Write-Host ""
Write-Host "预览地址：http://127.0.0.1:8765/" -ForegroundColor Green
Write-Host "按回车结束预览并关闭服务器。" -ForegroundColor DarkGray
Read-Host
Stop-Process -Id $run.Id -Force -ErrorAction SilentlyContinue