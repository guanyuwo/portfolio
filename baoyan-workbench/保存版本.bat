@echo off
cd /d "%~dp0"
setlocal enabledelayedexpansion

rem Use the local Clash proxy that can reach GitHub from this computer.
set HTTP_PROXY=http://127.0.0.1:7897
set HTTPS_PROXY=http://127.0.0.1:7897
set http_proxy=http://127.0.0.1:7897
set https_proxy=http://127.0.0.1:7897
set ALL_PROXY=
set all_proxy=
set GIT_TERMINAL_PROMPT=0

rem GitHub only: local proxy, Windows Credential Manager, and TLS backend.
git config --local credential.helper manager
git config --local http.sslBackend schannel
git config --local http.https://github.com.proxy http://127.0.0.1:7897

git add -A
git diff --cached --quiet
if not errorlevel 1 goto NOCHANGE

set VER=1.0
if exist VERSION set /p VER=<VERSION
set MAJ=1
set MIN=0
for /f "tokens=1,2 delims=." %%a in ("!VER!") do (
  set MAJ=%%a
  set MIN=%%b
)
set /a MIN=MIN+1
set NEWVER=!MAJ!.!MIN!

> VERSION echo !NEWVER!
>> CHANGELOG.md echo.
>> CHANGELOG.md echo ## V!NEWVER! - %DATE%

echo.
echo Saving V!NEWVER! ...
git add -A
git commit -m "V!NEWVER!: auto save" >nul
if errorlevel 1 goto FAIL
git tag -a "v!NEWVER!" -m "V!NEWVER!"
if errorlevel 1 goto FAIL

echo Pushing to GitHub ...
git push -u origin main
if errorlevel 1 goto FAIL
git push origin --tags
if errorlevel 1 goto FAIL

echo.
echo Done. Saved as V!NEWVER! and pushed with tag v!NEWVER!.
pause
exit /b 0

:NOCHANGE
echo.
echo No changes since last save. Current version is not bumped.
pause
exit /b 0

:FAIL
echo.
echo Failed. Read the message above.
echo If GitHub login is required, sign in in the Credential Manager window.
echo Your local commit is kept, run this file again after fixing the network.
pause
exit /b 1
