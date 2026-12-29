@echo off
rem build.cmd [out.exe]: makes "AtlasVI Launcher.exe" with the compiler that every Windows 10 has
cd /d "%~dp0"
set "OUT=%~1"
if "%OUT%"=="" set "OUT=..\..\AtlasVI Launcher.exe"
%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /target:winexe /platform:x64 /optimize+ /warn:4 /win32icon:atlas.ico /win32manifest:app.manifest /res:sky.jpg,sky.jpg /res:neon.jpg,neon.jpg /res:atlas.ico,atlas.ico /res:atlas_sunset.ico,atlas_sunset.ico /res:atlas_neon.ico,atlas_neon.ico /res:map_names.txt,map_names.txt /res:world_sea.jpg,world_sea.jpg /res:world_sea_wide.jpg,world_sea_wide.jpg /res:world_sea_small.jpg,world_sea_small.jpg /res:world_leonida.jpg,world_leonida.jpg /res:world_leonida_wide.jpg,world_leonida_wide.jpg /res:world_leonida_small.jpg,world_leonida_small.jpg /r:System.Management.dll /out:"%OUT%" Core.cs Canvas.cs NewMap.cs Worlds.cs Bin.cs Overview.cs Binds.cs Window.cs Travel.cs Program.cs || exit /b 1
