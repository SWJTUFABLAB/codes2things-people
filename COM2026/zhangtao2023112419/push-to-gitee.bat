@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo.
echo === 把课程 Weblog 推送到 Gitee ===
echo.
git remote remove origin >nul 2>&1
git remote add origin https://gitee.com/chqdjl/from-code-to-thing.git
git branch -M main
git -c credential.helper=wincred push -u origin main
if errorlevel 1 goto fail
echo.
echo 成功！打开 → https://gitee.com/chqdjl/from-code-to-thing
goto end
:fail
echo.
echo 推送失败，检查两件事：
echo  1. 仓库是否已经创建（名字必须是 from-code-to-thing，必须公开）
echo     建库地址：https://gitee.com/projects/new
echo  2. 密码栏要填「私人令牌」，不是登录密码
echo     获取：头像 - 设置 - 安全设置 - 私人令牌 - 生成新令牌（勾 projects）
:end
echo.
pause
