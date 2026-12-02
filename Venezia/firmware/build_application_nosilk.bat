@echo off
setlocal EnableExtensions

rem ===========================================================================
rem  Venezia firmware - application build without SILK
rem
rem  Builds firmware_application_nosilk and links build\nosilk\vnzimg.bin
rem  against the core static libraries.  The core is built first if needed.
rem
rem    build_application_nosilk.bat            build build\nosilk\vnzimg.bin
rem    build_application_nosilk.bat clean      delete build\nosilk
rem    set JOBS=4                              (optional) limit parallel jobs
rem ===========================================================================

set "ROOT=%~dp0"

if not exist "%ROOT%firmware_application_nosilk\Makefile" (
    echo ERROR: firmware_application_nosilk not found.
    exit /b 1
)

if /i not "%~1"=="clean" (
    call "%ROOT%build_core.bat"
    if errorlevel 1 (
        echo Application build stopped: core build failed.
        exit /b 1
    )
)

set "MSYS=%ROOT%toolchain\msys"
set "BASH=%MSYS%\usr\bin\bash.exe"
if not exist "%BASH%" (
    echo ERROR: bundled toolchain not found:
    echo        "%BASH%"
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

"%BASH%" --noprofile --norc "%ROOT_U%firmware_application_nosilk/build-app-nosilk.sh" %*
set "RC=%ERRORLEVEL%"

echo.
if "%RC%"=="0" (
    if /i "%~1"=="clean" (
        echo Cleaned: %ROOT%build\nosilk
    ) else (
        echo Build completed: %ROOT%build\nosilk\vnzimg.bin
    )
) else (
    echo Build FAILED ^(exit code %RC%^).
)

if not defined VNZ_NOPAUSE (
    echo %cmdcmdline% | find /i "%~nx0" >nul && pause
)
exit /b %RC%
