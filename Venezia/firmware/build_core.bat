@echo off
setlocal EnableExtensions

rem ===========================================================================
rem  Venezia firmware - core build
rem
rem  Builds the kernel, drivers and runtime pieces into the static libraries
rem  under build\core (libkernel.a, libdrivers.a, libutil.a).  These are what
rem  build_application.bat links into the final image.
rem
rem    build_core.bat            build the core libraries
rem    build_core.bat clean      delete build\core
rem    set JOBS=4                (optional) limit parallel compiler jobs
rem ===========================================================================

set "ROOT=%~dp0"
set "MSYS=%ROOT%toolchain\msys"
set "BASH=%MSYS%\usr\bin\bash.exe"

if not exist "%BASH%" (
    echo ERROR: bundled toolchain not found:
    echo        "%BASH%"
    exit /b 1
)
if not exist "%ROOT%firmware_core\Makefile" (
    echo ERROR: firmware_core not found.
    exit /b 1
)
if not exist "%MSYS%\tmp" mkdir "%MSYS%\tmp" >nul 2>&1

set "PATH=%MSYS%\usr\bin;%SystemRoot%\system32;%SystemRoot%"
set "HOME=%MSYS%\home\user"
set "TMP=%MSYS%\tmp"
set "TEMP=%MSYS%\tmp"
set "MSYSTEM="
set "MSYS2_PATH_TYPE="

set "ROOT_U=%ROOT:\=/%"

"%BASH%" --noprofile --norc "%ROOT_U%firmware_core/build-core.sh" %*
set "RC=%ERRORLEVEL%"

echo.
if "%RC%"=="0" (
    if /i "%~1"=="clean" (
        echo Cleaned: %ROOT%build\core
    ) else (
        echo Core build completed: %ROOT%build\core
    )
) else (
    echo Core build FAILED ^(exit code %RC%^).
)

if not defined VNZ_NOPAUSE (
    echo %cmdcmdline% | find /i "%~nx0" >nul && pause
)
exit /b %RC%
