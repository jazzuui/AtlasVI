@echo off
rem build.cmd: makes out\IslandSculptor.asi and out\AtlasVITravel.asi
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%i"
if not defined VS_PATH exit /b 1
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
if not exist out mkdir out
cl /nologo /bigobj /std:c++20 /O2 /arch:AVX2 /EHsc /MT /W4 /WX /permissive- /utf-8 /LD /Fo:out\sculptor.obj plugin\sculptor.cpp /Fe:out\IslandSculptor.asi /link /DLL || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /WX /permissive- /utf-8 /LD /Fo:out\travel.obj travel\travel.cpp /Fe:out\AtlasVITravel.asi /link /DLL /MANIFEST:EMBED,ID=2 || exit /b 1
