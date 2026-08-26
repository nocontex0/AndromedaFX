@echo off
setlocal
pushd "%~dp0" || exit /b 1

if not exist "build" mkdir "build"
if errorlevel 1 (
    echo ERROR: build klasoru olusturulamadi.
    goto failed_without_log
)

call :compile > "build\build.log" 2>&1
set "BUILD_RESULT=%ERRORLEVEL%"
type "build\build.log"

if not "%BUILD_RESULT%"=="0" goto failed

echo.
echo Build completed: build\AndromedaFX.asi
echo Build log: build\build.log
popd
exit /b 0

:compile
if "%VSCMD_ARG_TGT_ARCH%"=="x64" goto build

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo ERROR: Visual Studio Installer veya vswhere.exe bulunamadi.
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if "%VSPATH%"=="" (
    echo ERROR: C++ masaustu derleme araclari bulunan bir Visual Studio kurulumu bulunamadi.
    exit /b 1
)

call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b %ERRORLEVEL%

:build
if not exist "build\intermediates" mkdir "build\intermediates"
if errorlevel 1 exit /b %ERRORLEVEL%

rc /nologo /fo build\intermediates\AndromedaFX.res AndromedaFX.rc
if errorlevel 1 exit /b %ERRORLEVEL%

cl /nologo /std:c++20 /utf-8 /W4 /EHsc /MT /O2 /DNDEBUG /LD ^
 /Fo:build\intermediates\ /Fd:build\intermediates\AndromedaFX.pdb ^
 /Isrc /Ithird_party\minhook\include /Ithird_party\minhook\src ^
 src\DllMain.cpp src\core\Console.cpp src\core\Logger.cpp src\core\Paths.cpp src\core\memory\PatternScanner.cpp ^
 src\streaming\ResourceAudit.cpp src\streaming\OverrideService.cpp ^
 src\placement\PlacementService.cpp src\budget\TextureBudget.cpp src\core\UpdateService.cpp src\runtime\PluginRuntime.cpp ^
 third_party\minhook\src\buffer.c third_party\minhook\src\hook.c ^
 third_party\minhook\src\trampoline.c third_party\minhook\src\hde\hde64.c ^
 build\intermediates\AndromedaFX.res /Fe:build\AndromedaFX.asi ^
 /link /DLL /IMPLIB:build\intermediates\AndromedaFX.lib user32.lib winhttp.lib shell32.lib
exit /b %ERRORLEVEL%

:failed
echo.
echo Build failed. Ayrintilar: build\build.log
if /I not "%~1"=="--no-pause" pause
popd
exit /b %BUILD_RESULT%

:failed_without_log
if /I not "%~1"=="--no-pause" pause
popd
exit /b 1
