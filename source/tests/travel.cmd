@echo off
rem travel.cmd <folder>: builds and runs the checks of AtlasVI Travel without the game
setlocal enabledelayedexpansion
cd /d "%~dp0\.."
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
cl /nologo /std:c++20 /O1 /EHsc /MT /W4 /permissive- /utf-8 /Fo:out\travel_test.obj tests\travel_test.cpp /Fe:out\travel_test.exe || exit /b 1
out\travel_test.exe "%~1"
