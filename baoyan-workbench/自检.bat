@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo === BAOYAN WORKBENCH INSTALL SELF-CHECK ===
echo.
where python >nul 2>nul
if not errorlevel 1 goto RUNPY
where py >nul 2>nul
if not errorlevel 1 goto RUNLAUNCHER
echo ERROR: Python not found. Install Python 3 first.
echo.
pause
exit /b 1
:RUNPY
python tools\selftest.py
goto END
:RUNLAUNCHER
py -3 tools\selftest.py
goto END
:END
echo.
echo A Chinese-named report TXT was saved in this folder.
pause
