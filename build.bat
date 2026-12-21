@echo off
setlocal
cd /d "%~dp0"
if not exist lib\imgui\imgui.cpp git submodule update --init lib/imgui lib/json || exit /b 1
if not exist lib\json\single_include\nlohmann\json.hpp git submodule update --init lib/json || exit /b 1
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT exit /b 1
set "PATH=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%PATH%"
cmake -G "Visual Studio 17 2022" -A Win32 -S . -B build\vs -DBUILD_TESTING=ON || exit /b 1
cmake --build build\vs --config Release --parallel 4 || exit /b 1
ctest --test-dir build\vs -C Release --output-on-failure || exit /b 1
copy /y "build\vs\Release\ultrawh.asi" "build\ultrawh.asi" >nul || exit /b 1
cmake --install build\vs --config Release --prefix "%CD%\dist\standalone" || exit /b 1
