@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "config=Debug"
set "clean="
set "tests=1"
set "enableTests=-DBUILD_TESTING=ON"
set "waitAtEnd="
set "testFilter=.*"
if "%~1"=="" set "waitAtEnd=1"
pushd "%~dp0" || exit /b 1
:parse
if "%~1"=="" goto configure
if /i "%~1"=="Debug" goto configArg
if /i "%~1"=="Release" goto configArg
if /i "%~1"=="RelWithDebInfo" goto configArg
if /i "%~1"=="MinSizeRel" goto configArg
if /i "%~1"=="-Rebuild" (
    set "clean=--clean-first"
    goto next
)
if /i "%~1"=="-Skip-Tests" (
    set "tests=0"
    set "enableTests=-DBUILD_TESTING=OFF"
    goto next
)
if /i "%~1"=="-Test-Suite" (
    if "%~2"=="" goto usage
    set "testFilter=^%~2[.]"
    shift
    goto next
)
echo Usage: Build.bat [Debug^|Release^|RelWithDebInfo^|MinSizeRel] [-Rebuild] [-Skip-Tests] [-TestSuite SuiteName]
set "rc=2"
goto done
:configArg
set "config=%~1"
:next
shift
goto parse

:configure
echo Configuring Freeside...
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 %enableTests%
if errorlevel 1 goto failed
echo Building Freeside (%config%)...
cmake --build build --config %config% --parallel %clean%
if errorlevel 1 goto failed
if "%tests%"=="0" goto success
ctest --test-dir build -C %config% --output-on-failure --no-tests=error -R "%testFilter%"
if errorlevel 1 goto failed

:success
echo Freeside %config% completed successfully.
set "rc=0"
goto done

:failed
set "rc=%errorlevel%"
echo Build or test step failed with exit code %rc%.

:done
popd
if defined waitAtEnd pause
exit /b %rc%