@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo Rebuilding workbench data from local skill outputs ...
python tools\build_data.py
if errorlevel 1 goto FAIL
echo.
echo Done. Opening workbench ...
start "" "index.html"
pause
exit /b 0

:FAIL
echo.
echo Build failed. Check Python and the data paths in config.json.
pause
exit /b 1
