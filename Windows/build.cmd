@echo off
setlocal
cd /d "%~dp0"
set "OUT=..\Build\Windows"
set "CC=x86_64-w64-mingw32"
if not exist "%OUT%" mkdir "%OUT%"
%CC%-windres app.rc -O coff -o "%OUT%\art.o" || exit /b 1
%CC%-g++ -std=c++17 -Wall -Wextra -Wno-missing-field-initializers -Oz -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -municode -mwindows -static -s -Wl,--gc-sections,--no-insert-timestamp -Wl,--dynamicbase,--nxcompat,--high-entropy-va src\main.cpp "%OUT%\art.o" -lgdiplus -lshlwapi -lshell32 -lcomdlg32 -lole32 -lgdi32 -luser32 -ladvapi32 -ldwmapi -o "%OUT%\ZhuaZhua.exe" || exit /b 1
echo Built %OUT%\ZhuaZhua.exe
