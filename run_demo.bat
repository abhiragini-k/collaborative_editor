@echo off
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp -o collaborative_editor.exe
if errorlevel 1 exit /b 1
collaborative_editor.exe --demo
