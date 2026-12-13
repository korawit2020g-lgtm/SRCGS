@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Package_Latest_x64.ps1" %*
exit /b %errorlevel%
