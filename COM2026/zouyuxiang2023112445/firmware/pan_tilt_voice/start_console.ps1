param(
    [string]$S3Ip = "auto",
    [switch]$ServoCmd,
    [switch]$CloudAsr
)

# pc_console 启动脚本（2026-12-11：L4 已 PASS，动作词改为显式开关）
# 先杀全部旧实例再启动并记录 PID，防多实例互抢 8080 音频流/CPU。
# 用法：powershell -File start_console.ps1
#       powershell -File start_console.ps1 -S3Ip 192.168.166.2
#       powershell -File start_console.ps1 -ServoCmd   # 演示动作词
#       powershell -File start_console.ps1 -CloudAsr   # 云端 qwen3-omni-flash 转写（默认 SenseVoice）
$dir = "d:\1workspace\temple-task\maker-course\2023112445-zouyuxiang-mylog-mygitee\firmware\pan_tilt_voice"
$py  = "D:\noSpaceLocation\miniconda\envs\deskpet\python.exe"

# 1. 杀掉所有旧实例（排除自身）
Get-CimInstance Win32_Process | Where-Object {
    $_.Name -eq 'python.exe' -and $_.CommandLine -match 'pc_console.py'
} | ForEach-Object {
    Write-Output ("killing old " + $_.ProcessId)
    Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
}
Start-Sleep -Seconds 1

# 2. 启动并记录 PID（默认禁用动作词/云端 ASR；-ServoCmd/-CloudAsr 显式开启）
$pyArgs = @("-X", "utf8", "pc_console.py", "--s3-ip", $S3Ip,
            "--tts", "edge", "--llm", "siliconflow", "--no-browser")
if ($ServoCmd) { $pyArgs += "--servo-cmd" }
if ($CloudAsr) { $pyArgs += "--cloud-asr" }
$p = Start-Process -FilePath $py `
    -ArgumentList $pyArgs `
    -WorkingDirectory $dir `
    -RedirectStandardOutput "$dir\console_out.log" `
    -RedirectStandardError "$dir\console_err.log" `
    -WindowStyle Hidden -PassThru
$p.Id | Out-File "$dir\console_pid.txt" -Encoding ascii
Write-Output ("started pid " + $p.Id + " (s3-ip " + $S3Ip +
              ", servo-cmd " + ($(if ($ServoCmd) { "ON" } else { "OFF" })) +
              ", cloud-asr " + ($(if ($CloudAsr) { "ON" } else { "OFF" })) + ")")
