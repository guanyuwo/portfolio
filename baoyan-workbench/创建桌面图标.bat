@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo == BAOYAN Workbench : create desktop shortcut ==
echo.
where python >nul 2>nul
if not errorlevel 1 goto RUNPY
where py >nul 2>nul
if not errorlevel 1 goto RUNLAUNCHER
echo ERROR: Python not found. Install Python 3 and add it to PATH.
echo.
pause
exit /b 1

:RUNPY
python tools\make_icon.py
python tools\make_shortcut.py
goto DONE

:RUNLAUNCHER
py -3 tools\make_icon.py
py -3 tools\make_shortcut.py
goto DONE

:DONE
echo.
echo Done. Look for the new icon on your Desktop (name in Chinese).
echo If it shows a blank icon, press F5 on the Desktop to refresh.
echo.
pause
