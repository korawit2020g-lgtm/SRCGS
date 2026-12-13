@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Build-Patch.ps1" %*
echo.
pause
exit /b %errorlevel%
