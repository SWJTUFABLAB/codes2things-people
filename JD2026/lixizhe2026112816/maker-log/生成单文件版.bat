@echo off
cd /d "%~dp0"
echo Rebuilding single-file HTML ...
echo.
python tools\build-single.py
if errorlevel 1 (
  echo.
  echo python not found, trying "py" ...
  py tools\build-single.py
)
echo.
echo Done. Re-send the single-file HTML to your phone or teacher if needed.
echo (The website in the repo reads entries.js directly and needs no rebuild.)
echo.
pause
