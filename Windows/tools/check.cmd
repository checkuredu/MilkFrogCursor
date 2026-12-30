@echo off
setlocal
cd /d "%~dp0\..\.."
if not exist "Build\Windows\ZhuaZhua.exe" exit /b 2
start "" /b /wait "Build\Windows\ZhuaZhua.exe" --self-test
exit /b %ERRORLEVEL%
