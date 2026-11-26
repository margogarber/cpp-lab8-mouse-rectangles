@echo off
rem Run from Developer PowerShell / Developer Command Prompt for Visual Studio
if not exist build mkdir build
set FLAGS=/nologo /std:c++17 /W4 /O2 /utf-8 /EHsc /DUNICODE /D_UNICODE
set LIBS=user32.lib gdi32.lib kernel32.lib /SUBSYSTEM:WINDOWS
cl %FLAGS% src\main.cpp /Fe:build\Rectangles.exe /Fo:build\main.obj /link %LIBS% || goto :fail
echo Build OK: build\Rectangles.exe
exit /b 0
:fail
echo Build FAILED
exit /b 1
