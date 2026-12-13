@echo off
setlocal
set "GS_PYTHON=C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
if not exist "%GS_PYTHON%" (
  echo Python runtime missing. Open Smtm_2026_x64.sln in Visual Studio 2026 and select Release x64.
  exit /b 2
)
"%GS_PYTHON%" "%~dp0Tools\Build-GS-x64.py" %*
exit /b %errorlevel%
