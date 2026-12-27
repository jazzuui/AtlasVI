@echo off
rem build.cmd plugin test: makes out\AtlasVILoader.asi and out\plugin_test.exe (any order, one or both)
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
set FLAGS=/nologo /std:c++20 /O2 /fp:fast /EHsc /MT /W4 /permissive- /utf-8 /Iinclude
for %%t in (%*) do (
  if "%%t"=="plugin" (
    cl %FLAGS% /WX /DUNICODE /D_UNICODE /LD /Fo:out\plugin.obj plugin\atlasvi_loader.cpp /Fe:out\AtlasVILoader.asi /link /DLL /Brepro || exit /b 1
  ) else if "%%t"=="test" (
    rem 4456 and 4459: a name used again inside a test
    cl %FLAGS% /wd4456 /wd4459 /DUNICODE /D_UNICODE /Fo:out\plugin_test.obj tests\plugin_test.cpp /Fe:out\plugin_test.exe || exit /b 1
  ) else (
    echo plugin or test, please.
    exit /b 1
  )
)
