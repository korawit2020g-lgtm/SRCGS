@echo off
setlocal
cd /d "%~dp0"
"C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" "%~dp0Tools\Build-GS-x64.py" --target "AgentServer;FieldServer;LoginServer;SessionServer;Basic;Emulator"
exit /b %errorlevel%
