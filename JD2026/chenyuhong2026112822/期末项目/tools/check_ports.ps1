Write-Host "=== SpinCoat Mini 串口诊断 ==="
Write-Host "时间: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"
Write-Host ""

Write-Host "--- 1) 系统里的串口设备 ---"
$ports = @(Get-PnpDevice -Class Ports -ErrorAction SilentlyContinue)
if ($ports.Count -eq 0) {
  Write-Host "没有发现任何端口。"
} else {
  $ports | Select-Object Status, FriendlyName, InstanceId |
    Format-Table -AutoSize | Out-String | Write-Host
}

Write-Host "--- 2) Espressif / USB-UART 设备 ---"
$usb = @(Get-PnpDevice -ErrorAction SilentlyContinue |
  Where-Object { $_.InstanceId -match 'VID_303A|VID_10C4|VID_1A86|VID_0403' })
if ($usb.Count -eq 0) {
  Write-Host "没有发现 ESP32 / CP210x / CH340 / FTDI 设备。"
} else {
  $usb | Select-Object Status, Class, FriendlyName, InstanceId |
    Format-Table -AutoSize | Out-String | Write-Host
}

Write-Host "--- 3) 判断建议 ---"
$okPorts = @($ports | Where-Object { $_.Status -eq 'OK' })
$uartBridge = @($usb | Where-Object {
  $_.Status -eq 'OK' -and $_.InstanceId -match 'VID_10C4|VID_1A86|VID_0403'
})
$native = @($usb | Where-Object {
  $_.Status -eq 'OK' -and $_.InstanceId -match 'VID_303A.*PID_1001'
})
$download = @($usb | Where-Object {
  $_.InstanceId -match 'VID_303A.*PID_0002'
})
$downloadOk = @($download | Where-Object { $_.Status -eq 'OK' })

if ($uartBridge.Count -gt 0) {
  Write-Host "[UART 口] 发现 USB 转串口桥（CP210x/CH340/FTDI）。"
  Write-Host "          -> 先试：tools\flash_test.bat"
  Write-Host "          -> 串口监视器：选这个 COM 口，115200。"
}
if ($native.Count -gt 0) {
  Write-Host "[原生 USB 口] 发现 Espressif USB Serial/JTAG（VID_303A:1001）。"
  Write-Host "          -> S3 旧板：tools\flash_test_usb.bat（CDC On Boot = Enabled）"
  Write-Host "          -> S2 Mini（最终 5 键版）：tools\flash_task4.bat 06_system COMx（CDC 默认已开）"
  Write-Host "          -> 串口监视器：115200；如果没字，确认板子型号/CDC 设置。"
}
if ($downloadOk.Count -gt 0) {
  Write-Host "[下载模式/ROM] 发现 VID_303A:0002。"
  Write-Host "          -> S2 Mini：按一下 RST 让它跑起来；要烧录就按住 BOOT -> 点 RST -> 松开 BOOT。"
  Write-Host "          -> S3 旧板：同样先按 RST/EN；上传卡住再 BOOT+RST。"
} elseif ($download.Count -gt 0) {
  Write-Host "[历史记录] 检测到 Espressif 设备但当前是已拔出状态（Status=Unknown）。"
  Write-Host "          -> 插上板子、换数据线/换 USB 口后，再运行本脚本。"
}
if ($okPorts.Count -eq 0) {
  Write-Host "[未发现可用 COM 口]"
  Write-Host "  1. 换一根能传数据的 USB-C 线；"
  Write-Host "  2. 换板子的另一个 USB-C 口（UART <-> USB）；"
  Write-Host "  3. 设备管理器里看有没有黄色感叹号；"
  Write-Host "  4. UART 口常见驱动：CP210x（Silicon Labs）/ CH340（WCH）；"
  Write-Host "  5. 仍不行：按住 BOOT，点 RST，松开 BOOT，插拔一次再运行本脚本。"
  Write-Host "  6. S2 Mini：只插 USB-C；用 tools\flash_task4.bat 01_blink_s2mini COMx 烧录（CDC 默认开）。"
}
if ($okPorts.Count -gt 0 -or $download.Count -gt 0) {
  Write-Host ""
  Write-Host "把上面这段输出整段发给编程负责人。"
}

Write-Host ""
Write-Host "提示：烧录时不要接电机 12V；先把 USB/串口跑通。"
