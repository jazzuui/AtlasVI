@echo off
rem build.cmd: makes out\ClearAir.asi and the two tests, out\clear_air_test.exe and out\own_car_test.exe
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
if not defined VS_PATH (
  echo Visual Studio with C++ was not found.
  exit /b 1
)
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
if not exist out mkdir out
set FLAGS=/nologo /std:c++20 /O2 /EHsc /MT /W4 /wd4324 /WX /permissive- /utf-8 /Iinclude
cl %FLAGS% /LD /Fo:out\ plugin\clear_air.cpp /Fe:out\ClearAir.asi /link /DLL /Brepro || exit /b 1
cl %FLAGS% /Fo:out\ tests\clear_air_test.cpp /Fe:out\clear_air_test.exe || exit /b 1
cl %FLAGS% /Fo:out\ /D_CRT_SECURE_NO_WARNINGS tests\own_car_test.cpp /Fe:out\own_car_test.exe || exit /b 1
