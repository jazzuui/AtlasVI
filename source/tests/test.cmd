@echo off
rem test.cmd <folder>: builds and runs the editor's test without the game
setlocal enabledelayedexpansion
cd /d "%~dp0\.."
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
if not exist out mkdir out
cl /nologo /bigobj /std:c++20 /O2 /arch:AVX2 /EHsc /MT /W4 /permissive- /utf-8 /Fo:out\editor_test.obj tests\editor_test.cpp /Fe:out\editor_test.exe /link /STACK:67108864 || exit /b 1
if "%~2"=="build" exit /b 0
out\editor_test.exe "%~1" %~2
