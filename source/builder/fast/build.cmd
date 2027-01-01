@echo off
rem build.cmd [name.dll]: makes fast.dll (Visual Studio 2022 or its build tools, C++)
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "OUT=fast.dll"
if not "%~1"=="" set "OUT=%~1"
set "V=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "!V!" -latest -products * -property installationPath`) do set "P=%%i"
call "%P%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
rem /fp:fast rounds the points of a piece the way the first pieces were made (a hundredth of a millimetre)
cl /nologo /c /std:c++20 /O2 /EHsc /MT /utf-8 /fp:fast /D_CRT_SECURE_NO_WARNINGS grid.cpp mesh.cpp arches.cpp || exit /b 1
cl /nologo /c /std:c++20 /O2 /EHsc /MT /utf-8 /fp:precise /D_CRT_SECURE_NO_WARNINGS land.cpp sea.cpp lay.cpp photo.cpp plants.cpp shade.cpp rock.cpp newland.cpp || exit /b 1
cl /nologo /LD grid.obj land.obj sea.obj lay.obj mesh.obj photo.obj plants.obj shade.obj rock.obj newland.obj arches.obj /Fe:%OUT% || exit /b 1
del /q *.obj *.exp *.lib 2>nul
