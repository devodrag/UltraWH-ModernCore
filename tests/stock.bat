@echo off
setlocal
if "%~1"=="" exit /b 2
set "MC=%~f1"
cd /d "%~dp0.."
if not exist build\asi-test mkdir build\asi-test
copy /y "build\ultrawh.asi" "build\asi-test\ultrawh.asi" >nul || exit /b 1
if not exist "%MC%\build\obj\moderncore_test.lib" (
    lib /nologo /out:"%MC%\build\obj\moderncore_test.lib" "%MC%\build\obj\*.obj" || exit /b 1
)
cl /nologo /MT /O2 /std:c++20 /utf-8 /EHsc /DNOMINMAX /I"%MC%\src" tests\stock.cpp /Fo:build\asi-test\ /Fe:build\asi-test\stock.exe /link /LTCG "%MC%\build\obj\moderncore_test.lib" delayimp.lib user32.lib gdi32.lib kernel32.lib advapi32.lib shell32.lib psapi.lib winmm.lib dxgi.lib d3d11.lib dxguid.lib d3dcompiler.lib winhttp.lib || exit /b 1
cd build\asi-test
stock.exe
exit /b %errorlevel%
