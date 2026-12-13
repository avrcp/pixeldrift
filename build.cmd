@echo off
setlocal EnableExtensions
pushd "%~dp0" || exit /b 1
if not defined PIXELDRIFT_BUILD set "PIXELDRIFT_BUILD=%CD%\build"
if not exist "%PIXELDRIFT_BUILD%" mkdir "%PIXELDRIFT_BUILD%"
set "B=%PIXELDRIFT_BUILD%"
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto ready
set "FINDER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%FINDER%" goto tools
for /f "usebackq tokens=*" %%V in (`"%FINDER%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT goto tools
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 goto tools
:ready
set "SCENES=src\scenes.cpp src\snow.cpp src\aurora.cpp src\silk.cpp src\eclipse.cpp src\koi.cpp src\reaction.cpp src\sect.cpp src\moonvale.cpp src\wheat_launch.cpp src\matrix_scenes.cpp src\signals.cpp src\signals_silk.cpp src\art.cpp"
set "COMMON=/nologo /std:c++17 /permissive- /EHsc /utf-8 /W4 /WX /O2 /MT /MP4 /DNDEBUG /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_WIN32_WINNT=0x0A00 /Isrc"
fxc /nologo /O3 /T vs_4_0 /E VSMain /Fh "%B%\blit_vs.h" /Vn g_blit_vs src\blit.hlsl || goto failed
fxc /nologo /O3 /T ps_4_0 /E PSMain /Fh "%B%\blit_ps.h" /Vn g_blit_ps src\blit.hlsl || goto failed
cl %COMMON% /Fo"%B%\\" tools\bake.cpp /Fe:"%B%\bake.exe" /link windowscodecs.lib ole32.lib cabinet.lib || goto failed
"%B%\bake.exe" "%B%" || goto failed
rc /nologo /I "%B%" /I src /fo "%B%\art.res" src\art.rc || goto failed
set ART="%B%\art.res" cabinet.lib
rc /nologo /I src /fo "%B%\app.res" src\app.rc || goto failed
cl %COMMON% /I"%B%" /Fo"%B%\\" src\main.cpp src\pet_window.cpp src\pet_smooth.cpp src\pet_pixel.cpp src\desktop.cpp src\settings.cpp %SCENES% src\tiles.cpp src\layer.cpp src\composition.cpp "%B%\app.res" %ART% /Fe:PixelDrift.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:NO /OPT:REF /OPT:ICF /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /DELAYLOAD:dcomp.dll /DELAYLOAD:d3d11.dll delayimp.lib user32.lib gdi32.lib shell32.lib wtsapi32.lib dwmapi.lib d3d11.lib dcomp.lib dxgi.lib uuid.lib || goto failed
if /i not "%~1"=="test" goto ok
set SCENEOBJS="%B%\scenes.obj" "%B%\snow.obj" "%B%\aurora.obj" "%B%\silk.obj" "%B%\eclipse.obj" "%B%\koi.obj" "%B%\reaction.obj" "%B%\sect.obj" "%B%\moonvale.obj" "%B%\wheat_launch.obj" "%B%\matrix_scenes.obj" "%B%\signals.obj" "%B%\signals_silk.obj" "%B%\art.obj" %ART% gdi32.lib
cl %COMMON% /Fo"%B%\\" tests\core_test.cpp %SCENEOBJS% /Fe:"%B%\core_test.exe" || goto failed
"%B%\core_test.exe" || goto failed
cl %COMMON% /Fo"%B%\\" tests\input_test.cpp %SCENEOBJS% "%B%\pet_window.obj" "%B%\pet_smooth.obj" "%B%\pet_pixel.obj" "%B%\settings.obj" "%B%\layer.obj" "%B%\tiles.obj" "%B%\composition.obj" "%B%\desktop.obj" /Fe:"%B%\input_test.exe" /link /SUBSYSTEM:CONSOLE user32.lib gdi32.lib shell32.lib wtsapi32.lib dwmapi.lib d3d11.lib dcomp.lib dxgi.lib uuid.lib || goto failed
"%B%\input_test.exe" || goto failed
cl %COMMON% /Fo"%B%\\" tests\pet_test.cpp "%B%\pet_smooth.obj" "%B%\pet_pixel.obj" "%B%\art.obj" %ART% /Fe:"%B%\pet_test.exe" /link user32.lib gdi32.lib || goto failed
"%B%\pet_test.exe" || goto failed
cl %COMMON% /Fo"%B%\\" tests\tiles_test.cpp "%B%\tiles.obj" /Fe:"%B%\tiles_test.exe" /link user32.lib gdi32.lib || goto failed
"%B%\tiles_test.exe" || goto failed
cl %COMMON% /Fo"%B%\\" tests\verify.cpp %SCENEOBJS% /Fe:"%B%\verify.exe" /link user32.lib gdi32.lib dwmapi.lib || goto failed
:ok
echo PixelDrift.exe built successfully.
popd
exit /b 0
:tools
echo Install Visual Studio C++ x64 build tools and Windows SDK.
:failed
popd
exit /b 1
