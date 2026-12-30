@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "preset=vs2026"
set "config="
set "clean="
set "fresh="
set "tests=ON"
set "suite="
set "target="
set "waitAtEnd="
if "%~1"=="" set "waitAtEnd=1"
pushd "%~dp0" || exit /b 1

:parse
if "%~1"=="" goto validate
for %%C in (Debug Development Profile Shipping) do if /i "%~1"=="%%C" (
    if defined config goto usage
    set "config=%%C"
    goto next
)
if /i "%~1"=="-Preset" (
    for %%P in (vs2026 ninja-msvc ninja-clangcl ninja-clangcl-asan) do if /i "%~2"=="%%P" (
        set "preset=%%P"
        shift
        goto next
    )
    goto usage
)
if /i "%~1"=="-Rebuild" (
    set "clean=--clean-first"
    goto next
)
if /i "%~1"=="-Fresh" (
    set "fresh=--fresh"
    goto next
)
if /i "%~1"=="-Skip-Tests" (
    set "tests=OFF"
    goto next
)
if /i "%~1"=="-Warp" (
    set "FS_TEST_WARP=1"
    goto next
)
if "%~2"=="" goto usage
rem These arguments are literal target and suite names, never extra command options.
for /f "delims=ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_" %%X in ("%~2") do goto usage
if /i "%~1"=="-Test-Suite" (
    set "suite=%~2"
    shift
    goto next
)
if /i "%~1"=="-Target" (
    set "target=%~2"
    shift
    goto next
)
goto usage

:next
shift
goto parse

:validate
if "%preset%"=="ninja-clangcl-asan" (
    if defined config if not "%config%"=="Development" (
        echo AddressSanitizer requires Development.
        goto usage
    )
    set "config=Development"
)
if not defined config set "config=Debug"
if defined suite if "%tests%"=="OFF" goto usage
if defined suite if defined target if /i not "%target:~-5%"=="Tests" goto usage
set "label=.*"
set "filter=.*"
set "buildTarget="
if defined target (
    set "buildTarget=--target %target%"
    set "label=/%target%$"
)
if defined suite set "filter=^%suite%[.]"

if "%preset%"=="vs2026" goto configure
if not defined VSCMD_ARG_TGT_ARCH call :developerShell
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" goto needTools
if not "%preset%"=="ninja-msvc" (
    if exist "%VCINSTALLDIR%Tools\Llvm\x64\bin\clang-cl.exe" set "PATH=%VCINSTALLDIR%Tools\Llvm\x64\bin;%PATH%"
)
where.exe ninja.exe >nul 2>&1 || goto needTools
where.exe cl.exe >nul 2>&1 || goto needTools
if "%preset%"=="ninja-msvc" goto configure
for %%T in (clang-cl.exe llvm-lib.exe lld-link.exe) do where.exe %%T >nul 2>&1 || goto needTools

:configure
set "tree=out\build\%preset%"
set "enableTests=%tests%"
if defined target if /i "%target:~-5%"=="Tests" set "enableTests=ON"
if defined fresh goto generate
if not exist "%tree%\CMakeCache.txt" goto generate
if "%preset%"=="vs2026" (
    if not exist "%tree%\ALL_BUILD.vcxproj" goto generate
) else (
    if not exist "%tree%\build.ninja" goto generate
)
findstr.exe /x /c:"BUILD_TESTING:BOOL=%enableTests%" "%tree%\CMakeCache.txt" >nul || goto generate
goto build

:generate
cmake --preset %preset% %fresh% -DBUILD_TESTING:BOOL=%enableTests%
if errorlevel 1 goto failed

:build
cmake --build --preset %preset% --config %config% --parallel %clean% %buildTarget%
if errorlevel 1 goto failed
if "%tests%"=="OFF" goto success
if defined target if /i not "%target:~-5%"=="Tests" goto success
ctest --preset %preset% -C %config% -L "%label%" -R "%filter%"
if errorlevel 1 goto failed

:success
echo Freeside %preset% %config% completed successfully.
set "rc=0"
goto done

:developerShell
set "vsRoot="
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vswhere%" exit /b 1
for /f "usebackq delims=" %%D in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vsRoot=%%D"
if not defined vsRoot exit /b 1
call "%vsRoot%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 -no_logo
exit /b %errorlevel%

:needTools
echo Ninja builds need an x64 Visual Studio developer shell with the selected compiler on PATH.
set "rc=1"
goto done

:usage
echo Usage: Build-Windows.bat [Debug^|Development^|Profile^|Shipping] [-Preset name]
echo        [-Fresh] [-Rebuild] [-Target name] [-Skip-Tests] [-Test-Suite name] [-Warp]
echo Presets: vs2026, ninja-msvc, ninja-clangcl, ninja-clangcl-asan ^(Development only^)
set "rc=2"
goto done

:failed
set "rc=%errorlevel%"
echo Build or test step failed with exit code %rc%.

:done
popd
if defined waitAtEnd pause
exit /b %rc%
