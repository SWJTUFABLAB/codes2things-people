param(
  [ValidateSet('01_blink_s2mini', '02_input_test', '03_tft_test', '04_ui_test', '05_motor_test', '06_system')]
  [string]$Sketch = '06_system',
  [string]$Port = '',
  [switch]$NoUpload,
  [switch]$Monitor
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$sketchDir = Join-Path $root ("firmware\Task4_Programs\" + $Sketch)
$buildDir = Join-Path $root ("build\task4_flash\" + $Sketch)

# 中文用户名路径绕开：S: -> LOCALAPPDATA
if (-not (Test-Path 'S:\Arduino15')) {
  Write-Host '[1/4] 创建 ASCII 盘符 S: ...'
  $null = cmd /c "subst S: `"%LOCALAPPDATA%`"" 2>&1
  Start-Sleep -Milliseconds 800
}
if (-not (Test-Path 'S:\Arduino15\packages\esp32\hardware\esp32')) {
  Write-Host '错误：找不到 S:\Arduino15\packages\esp32\hardware\esp32。' -ForegroundColor Red
  exit 1
}

$srcLib = Join-Path $env:USERPROFILE 'Documents\Arduino\libraries'
$dstLib = 'C:\deepseek\arduino-user\libraries'
New-Item -ItemType Directory -Force -Path $dstLib | Out-Null
if (Test-Path $srcLib) {
  Write-Host '[2/4] 同步 Arduino 库 ...'
  $null = robocopy $srcLib $dstLib /E /NFL /NDL /NJH /NJS /NP
}

$candidates = @(
  (Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'),
  'C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe',
  'C:\deepseek\ArduinoIDE\resources\app\lib\backend\resources\arduino-cli.exe'
)
$cli = $null
foreach ($c in $candidates) {
  if (Test-Path $c) { $cli = $c; break }
}
if (-not $cli) {
  $cmd = Get-Command arduino-cli -ErrorAction SilentlyContinue
  if ($cmd) { $cli = $cmd.Source }
}
if (-not $cli) {
  Write-Host '错误：找不到 arduino-cli.exe。' -ForegroundColor Red
  exit 1
}

$config = Join-Path $PSScriptRoot 'arduino-cli.yaml'
Write-Host ("[3/4] 编译 " + $Sketch + " (LOLIN S2 Mini) ...")
& $cli --config-file $config compile --fqbn 'esp32:esp32:lolin_s2_mini' --build-path $buildDir $sketchDir
if ($LASTEXITCODE -ne 0) {
  Write-Host '编译失败，请把上面的错误发给编程负责人。' -ForegroundColor Red
  exit 1
}

if ($NoUpload) {
  Write-Host '编译成功（-NoUpload，不烧录）。'
  exit 0
}

if (-not $Port) {
  Write-Host '[4/4] 当前检测到的串口：'
  & $cli --config-file $config board list
  $Port = Read-Host '请输入 COM 口（例如 COM5）'
}
if (-not $Port) {
  Write-Host '没有输入 COM 口，退出。'
  exit 1
}

Write-Host ("[4/4] 上传到 " + $Port + " ...")
& $cli --config-file $config upload -p $Port --fqbn 'esp32:esp32:lolin_s2_mini' --input-dir $buildDir
if ($LASTEXITCODE -ne 0) {
  Write-Host '上传失败：按住 BOOT -> 点一下 RST -> 松开 BOOT 再试；确认插的是 S2 Mini 的 USB-C。' -ForegroundColor Yellow
  exit 1
}

Write-Host '上传完成。串口监视器 115200（S2 Mini 原生 USB，CDC 默认 Enabled）。' -ForegroundColor Green
if ($Monitor) {
  & $cli --config-file $config monitor -p $Port -c baudrate=115200
}
