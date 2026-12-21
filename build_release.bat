@echo off
call "E:\Microsoft Visual Studio18Community\VC\Auxiliary\Build\vcvars64.bat" >nul
set "PATH=E:\Microsoft Visual Studio18Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
set "CMAKE=E:\Microsoft Visual Studio18Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
"%CMAKE%" -S "E:\osu downloader" -B "E:\osu downloader\build" -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1
"%CMAKE%" --build "E:\osu downloader\build" --config Release
exit /b %errorlevel%
