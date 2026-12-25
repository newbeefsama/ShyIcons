@echo off
cd /d "%~dp0"
g++ -std=c++17 -O2 -s -static -municode -mwindows src\layer.cpp -o ShyIcons.exe -lole32 -luuid -lshlwapi -lshell32 -lgdi32 -lgdiplus -lcomctl32 -ldwmapi -lwinmm
exit /b %errorlevel%
