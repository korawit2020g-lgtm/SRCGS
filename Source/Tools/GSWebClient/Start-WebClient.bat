@echo off
setlocal
cd /d "%~dp0"
echo Starting RAN REBIRTH x64 Web Client Server...
start "" "http://localhost:8090/"
"%~dp0GSWebServer.exe"
pause
