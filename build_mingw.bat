@echo off
rem MinGW-w64 (g++ must be in PATH)
if not exist build mkdir build
set FLAGS=-std=c++17 -O2 -Wall -Wextra -municode -mwindows -static -DUNICODE -D_UNICODE
g++ %FLAGS% src\main.cpp -o build\Rectangles.exe -lgdi32 || goto :fail
echo Build OK
exit /b 0
:fail
echo Build FAILED
exit /b 1
