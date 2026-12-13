@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" amd64_x86 10.0.26100.0 -vcvars_ver=14.50
exit /b %errorlevel%
