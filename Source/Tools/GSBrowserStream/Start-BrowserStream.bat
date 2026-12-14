@echo off
setlocal
cd /d "%~dp0"
echo Starting RAN REBIRTH x64 Live Browser Stream (Port 8095)...
start "" "http://localhost:8095/"
"%~dp0GSBrowserStream.exe"
pause
