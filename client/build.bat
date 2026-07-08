@echo off
setlocal
set "QT_DIR=D:\Qt\6.11.1\mingw_64"
set "CMAKE=D:\Qt\Tools\CMake_64\bin\cmake.exe"
set "MINGW=D:\Qt\Tools\mingw1310_64\bin"
set "PATH=%MINGW%;%QT_DIR%\bin;%PATH%"
cd /d D:\U+\myProjects\zcode01\project0\client
"%CMAKE%" --build build
echo.
echo === Done ===
pause
