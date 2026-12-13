@echo off
setlocal EnableExtensions
rem Usage: pixel_bench.cmd [projectRoot]. Default build location is build\perf; PIXELDRIFT_BUILD overrides it.
rem Runs the pet painter benchmark and pixel scene painters; older sources use the original four scenes.
set "BENCH_SOURCE=%~dp0pixel_bench.cpp"
set "SCENE_BENCH_SOURCE=%~dp0scene_bench.cpp"
for %%I in ("%~dp0..") do set "PROJECT=%%~fI"
if not "%~1"=="" for %%I in ("%~1") do set "PROJECT=%%~fI"
if not defined PIXELDRIFT_BUILD set "PIXELDRIFT_BUILD=%~dp0..\build"
for %%I in ("%PIXELDRIFT_BUILD%\perf") do set "BENCH_ROOT=%%~fI"
for %%I in ("%PROJECT%") do set "PROJECT_NAME=%%~nxI"
set "B=%BENCH_ROOT%\%PROJECT_NAME%"
if not exist "%PROJECT%\src\pet_pixel.cpp" goto badproject
if not exist "%B%" mkdir "%B%"
if errorlevel 1 exit /b 1
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto ready
set "FINDER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%FINDER%" goto tools
for /f "usebackq tokens=*" %%V in (`"%FINDER%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT goto tools
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 goto tools
:ready
pushd "%PROJECT%" || exit /b 1
echo # project=%PROJECT%
set "COMMON=/nologo /std:c++17 /permissive- /EHsc /utf-8 /W4 /WX /O2 /MT /DNDEBUG /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_WIN32_WINNT=0x0A00 /Isrc"
cl %COMMON% /Fo"%B%\\" tools\bake.cpp /Fe:"%B%\bake.exe" /Fd"%B%\bake.pdb" /link /INCREMENTAL:NO windowscodecs.lib ole32.lib cabinet.lib >"%B%\bake-build.log" 2>&1 || goto failed
"%B%\bake.exe" "%B%" >"%B%\resources.log" 2>&1 || goto failed
rc /nologo /I "%B%" /I src /fo "%B%\art.res" src\art.rc >"%B%\resource-build.log" 2>&1 || goto failed
cl %COMMON% /Fo"%B%\\" "%BENCH_SOURCE%" src\pet_pixel.cpp src\art.cpp "%B%\art.res" /Fe:"%B%\pixel_bench.exe" /Fd"%B%\pixel_bench.pdb" /link /INCREMENTAL:NO cabinet.lib >"%B%\bench-build.log" 2>&1 || goto failed
"%B%\pixel_bench.exe" >"%B%\results.csv"
if errorlevel 1 goto failed
type "%B%\results.csv"
echo # results=%B%\results.csv
set "SCENE_EXTRA="
set "SCENE_FLAGS="
if exist src\signals_silk.cpp set "SCENE_EXTRA=src\wheat_launch.cpp src\matrix_scenes.cpp src\signals.cpp src\signals_silk.cpp"
if defined SCENE_EXTRA set "SCENE_FLAGS=/DDRIFT_MORE_BENCH_SCENES"
cl %COMMON% %SCENE_FLAGS% /Fo"%B%\\" "%SCENE_BENCH_SOURCE%" src\scenes.cpp src\snow.cpp src\aurora.cpp src\silk.cpp src\eclipse.cpp src\koi.cpp src\reaction.cpp src\sect.cpp src\moonvale.cpp %SCENE_EXTRA% src\art.cpp "%B%\art.res" /Fe:"%B%\scene_bench.exe" /Fd:"%B%\scene_bench.pdb" /link /INCREMENTAL:NO user32.lib gdi32.lib cabinet.lib >"%B%\scene-build.log" 2>&1 || goto failed
"%B%\scene_bench.exe" >"%B%\scene_results.csv"
if errorlevel 1 goto failed
type "%B%\scene_results.csv"
echo # results=%B%\scene_results.csv
popd
exit /b 0
:failed
echo FAIL: benchmark build or verification. Logs: %B%
popd
exit /b 1
:badproject
echo FAIL: projectRoot must contain src\pet_pixel.cpp.
exit /b 1
:tools
echo FAIL: Visual Studio C++ x64 build tools and Windows SDK required.
exit /b 1
