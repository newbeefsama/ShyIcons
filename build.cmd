@echo off
setlocal
cd /d "%~dp0"
set "res=%TEMP%\CyberBandits-%RANDOM%-%RANDOM%.o"
windres -I bandits -i bandits\bandit.rc -o "%res%"
if errorlevel 1 exit /b 1
g++ -std=c++17 -Wall -Wextra -O2 -s -static -municode -mwindows -finput-charset=UTF-8 bandits\main.cpp src\layer.cpp "%res%" -o ShyIcons.exe -lole32 -luuid -lshlwapi -lshell32 -lgdi32 -lgdiplus -ldwmapi -lcomctl32
set "rc=%ERRORLEVEL%"
del /q "%res%"
exit /b %rc%
