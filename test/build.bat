@echo off
rem ============================================================
rem  VSCode + OpenCV environment test - build main.cpp
rem  Compiler : MSVC (Visual Studio 2022)
rem  OpenCV   : D:\opencv (4.12.0 prebuilt, vc16 x64)
rem ============================================================
setlocal

set "VSDIR=%~dp0..\..\Visual Studio\2022"
set "OPENCV_DIR=%~dp0..\..\opencv\build"

call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
    echo [ERROR] vcvars64.bat failed
    exit /b 1
)

if not exist "%~dp0build" mkdir "%~dp0build"

cl /nologo /utf-8 /EHsc /std:c++17 /MD /O2 /W3 ^
   /Fo"%~dp0build\\" /Fd"%~dp0build\vc140.pdb" ^
   "%~dp0main.cpp" ^
   /I"%OPENCV_DIR%\include" ^
   /link /LIBPATH:"%OPENCV_DIR%\x64\vc16\lib" opencv_world4120.lib ^
   /OUT:"%~dp0build\app.exe"
if errorlevel 1 (
    echo [ERROR] build failed
    exit /b 1
)

copy /y "%OPENCV_DIR%\x64\vc16\bin\opencv_world4120.dll" "%~dp0build\" >nul
echo [OK] build\app.exe
exit /b 0
