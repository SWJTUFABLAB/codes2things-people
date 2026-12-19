@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

set "PS=pwsh"
where pwsh >nul 2>nul || set "PS=powershell"

"%PS%" -NoProfile -ExecutionPolicy Bypass -File "%~dp0start.ps1" %*

echo.
echo Press any key to close this window (the server window must be closed separately).
pause >nul
endlocal
