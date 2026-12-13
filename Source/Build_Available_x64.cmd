@echo off
call "%~dp0Build_x64.cmd" --available %*
exit /b %errorlevel%
