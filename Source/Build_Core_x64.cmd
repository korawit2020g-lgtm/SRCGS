@echo off
setlocal
cd /d "%~dp0"
"C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" "%~dp0Tools\Build-GS-x64.py" --target "AgentServer;FieldServer;LoginServer;SessionServer;CacheServer;Basic;Emulator"
if errorlevel 1 exit /b %errorlevel%
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\GSCacheControl\Build.ps1"
if errorlevel 1 exit /b %errorlevel%
call "%~dp0Package_Latest_x64.cmd" -UpdatePlayerClient
exit /b %errorlevel%
