@echo off
setlocal
set "PROJECT=%~f1"
pushd "%~dp0" || exit /b 1
where node.exe >nul 2>nul
if errorlevel 1 (
  echo Install Node.js 24 or later from nodejs.org, then reopen BloodStudio.
  popd
  pause
  exit /b 1
)
if not defined PROJECT (
  node.exe agents\bloodstudio.mjs ui
) else (
  node.exe agents\bloodstudio.mjs ui --project "%PROJECT%"
)
set "STATUS=%errorlevel%"
popd
if not "%STATUS%"=="0" pause
exit /b %STATUS%
