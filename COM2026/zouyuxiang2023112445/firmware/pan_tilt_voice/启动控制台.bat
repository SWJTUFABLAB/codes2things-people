@echo off
chcp 65001 >nul
title 云台语音控制台
cd /d %~dp0
set PY=D:\noSpaceLocation\miniconda\envs\deskpet\python.exe
echo ==============================================
echo            云台语音控制台
echo ==============================================
echo  双击零输入：自动发现 S3（IP 变了也不用管）
echo  默认：SiliconFlow 真大模型回复 + edge-tts 播报（PC 音箱，回声由门控切断）
echo  声纹锁：先点[重新注册声纹]对 S3 说 3 句，之后只有你的声音会被识别
echo  浏览器会自动打开 http://127.0.0.1:5000
echo.
set S3IP=auto
if not "%~1"=="" set S3IP=%~1
echo 启动中... S3=%S3IP%
start "console" "%PY%" pc_console.py --s3-ip %S3IP% --llm siliconflow --tts edge
echo 已启动（本窗口可关闭；黑色的 console 窗口是服务本体，关闭它=停止控制台）
timeout /t 3 >nul
