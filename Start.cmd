@echo off
title FH6 Free Look
if not exist "%~dp0FreeLook.ps1" (
  echo Please unzip the whole download first, then double-click Start in the unzipped folder.
  echo.
  pause
  exit /b 1
)
set "FL_SCRIPT=%~dp0FreeLook.ps1"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -Command "try { & $env:FL_SCRIPT -Friendly } catch { Write-Host; Write-Host $_.Exception.Message -ForegroundColor Yellow; exit 1 }"
set FL_CODE=%ERRORLEVEL%
echo.
pause
exit /b %FL_CODE%
