param([string]$Port)

$ErrorActionPreference = "Stop"
$sketch = $PSScriptRoot
$cli    = "C:\Users\Lenovo\AppData\Local\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
$fqbn   = "arduino:avr:uno"

if (-not $Port) {
    Write-Host ""
    Write-Host "  用法:  .\flash.ps1 COM9" -ForegroundColor Yellow
    Write-Host ""
    Write-Host "  当前串口:" -ForegroundColor Cyan
    & $cli board list
    Write-Host ""
    Write-Host "  把板子对应的端口号填进去，例如: .\flash.ps1 COM9"
    exit 1
}

Write-Host ""
Write-Host "  工程目录 : $sketch"
Write-Host "  目标端口 : $Port"
Write-Host "  开发板   : Arduino UNO"
Write-Host ""

Write-Host "[1/2] 编译中..." -ForegroundColor Cyan
& $cli compile --fqbn $fqbn "$sketch"
if ($LASTEXITCODE -ne 0) { Write-Host "[失败] 编译没通过" -ForegroundColor Red; exit 1 }

Write-Host ""
Write-Host "[2/2] 烧录中..." -ForegroundColor Cyan
& $cli upload -p $Port --fqbn $fqbn "$sketch"
if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "[失败] 烧录没通过，常见原因：" -ForegroundColor Red
    Write-Host "   - 端口号填错，或板子刚插上端口号变了"
    Write-Host "   - Arduino IDE 的串口监视器开着，抢占了端口，先关掉"
    Write-Host "   - USB 线是充电线，只能供电不能传数据"
    exit 1
}

Write-Host ""
Write-Host "  烧录成功" -ForegroundColor Green
Write-Host "  打开串口监视器，波特率 9600"
Write-Host "  手指轻按传感器，应看到:  IR=xxxxx  L=xxx"
Write-Host ""