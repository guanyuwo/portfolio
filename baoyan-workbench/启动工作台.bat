@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo Starting BAOYAN workbench local server ...
echo Browser will open http://127.0.0.1:8765/index.html
echo Keep this window open. Press Ctrl+C to stop.
echo.
echo NOTE: If you opened this file in the preview panel, that only shows text.
echo       Double-click it in File Explorer, or use the desktop icon.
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
if exist "tools\make_shortcut.py" python tools\make_shortcut.py --if-missing >nul 2>nul
python server.py
if errorlevel 2 goto ALREADY
goto END

:RUNLAUNCHER
if exist "tools\make_shortcut.py" py -3 tools\make_shortcut.py --if-missing >nul 2>nul
py -3 server.py
if errorlevel 2 goto ALREADY
goto END

:ALREADY
echo Server was already running. Browser opened. Closing this window ...
timeout /t 2 >nul
exit /b 0

:END
echo.
echo Server stopped. If it crashed, screenshot this window and send it.
pause
