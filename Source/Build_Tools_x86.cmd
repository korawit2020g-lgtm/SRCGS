@echo off
setlocal
cd /d "%~dp0"
set "GS_TOOLS_PYTHON=C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
"%GS_TOOLS_PYTHON%" "%~dp0Tools\Fetch-GSJpeg8d.py"
if errorlevel 1 exit /b %errorlevel%
"%GS_TOOLS_PYTHON%" "%~dp0Tools\Build-GSX86Prerequisites.py" Boost
if errorlevel 1 exit /b %errorlevel%
"%GS_TOOLS_PYTHON%" "%~dp0Tools\Build-GSX86Prerequisites.py" OpenSSL
if errorlevel 1 exit /b %errorlevel%
"%GS_TOOLS_PYTHON%" "%~dp0Tools\Build-GSVendorWrappers-x86.py"
if errorlevel 1 exit /b %errorlevel%
"%GS_TOOLS_PYTHON%" "%~dp0Tools\Build-GSTools-x86.py" --dependencies
if errorlevel 1 exit /b %errorlevel%
"%GS_TOOLS_PYTHON%" "%~dp0Tools\Build-GSTools-x86.py" %*
exit /b %errorlevel%
