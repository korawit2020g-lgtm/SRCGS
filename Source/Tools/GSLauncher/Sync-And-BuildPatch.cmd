@echo off
chcp 65001 >nul
powershell -NoProfile -ExecutionPolicy Bypass -File "D:\srcgs\SourceGS64bit\Source\Tools\GSLauncher\Sync-And-BuildPatch.ps1" %*
echo.
pause
