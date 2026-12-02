@echo off
setlocal EnableExtensions

rem ===========================================================================
rem  HelloDraw - sample firmware build
rem
rem  Builds the sample's firmware_core + firmware_application and links the MeP
rem  image to build\vnzimg.bin.
rem
rem  Uses the MeP toolchain bundled with the main Venezia firmware tree
rem  (Venezia\firmware\toolchain).  Nothing has to be installed.
rem
rem    build_firmware.bat             build build\vnzimg.bin
rem    build_firmware.bat clean       delete build\
rem    set JOBS=4                     (optional) limit parallel compiler jobs
rem    set TOOLCHAIN_DIR=...          (optional) use another bundled toolchain
rem ===========================================================================

set "ROOT=%~dp0"

if /i "%~1"=="clean" (
    if exist "%ROOT%build" rmdir /s /q "%ROOT%build"
    echo Cleaned: %ROOT%build
    goto :done
)

if not exist "%ROOT%firmware_core\Makefile" (
    echo ERROR: firmware_core not found next to this script.
    exit /b 1
)
if not exist "%ROOT%firmware_application\Makefile" (
    echo ERROR: firmware_application not found next to this script.
    exit /b 1
)

rem --- locate the bundled toolchain -------------------------------------------
rem  1. TOOLCHAIN_DIR, if set by the user
rem  2. the main firmware tree next to samples\ (VVNZRunner\Venezia\firmware)
rem  3. a toolchain copied directly into this folder
if defined TOOLCHAIN_DIR goto :tc_check
set "TC_DEFAULT=%ROOT%..\..\..\Venezia\firmware\toolchain"
set "TOOLCHAIN_DIR=%TC_DEFAULT%"
if exist "%TOOLCHAIN_DIR%\mep\bin\mep-elf-gcc.exe" goto :tc_ok
set "TOOLCHAIN_DIR=%ROOT%toolchain"

:tc_check
if exist "%TOOLCHAIN_DIR%\mep\bin\mep-elf-gcc.exe" goto :tc_ok
echo ERROR: bundled MeP toolchain not found.
if defined TC_DEFAULT echo        looked in: "%TC_DEFAULT%"
echo        looked in: "%ROOT%toolchain"
echo        set TOOLCHAIN_DIR to the toolchain directory and retry.
exit /b 1

:tc_ok
set "MSYS=%TOOLCHAIN_DIR%\msys"
set "BASH=%MSYS%\usr\bin\bash.exe"
if not exist "%BASH%" (
    echo ERROR: bundled MSYS shell not found:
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
set "TOOLCHAIN_DIR=%TOOLCHAIN_DIR:\=/%"

echo.
echo == HelloDraw firmware build ==
echo toolchain: %TOOLCHAIN_DIR%

"%BASH%" --noprofile --norc "%ROOT_U%firmware_core/build-core.sh" %*
if errorlevel 1 (
    echo Core build FAILED.
    goto :fail
)

"%BASH%" --noprofile --norc "%ROOT_U%firmware_application/build-app.sh" %*
if errorlevel 1 (
    echo Application build FAILED.
    goto :fail
)

echo.
echo Build completed.
for %%F in ("%ROOT%build\vnzimg.bin") do (
    echo   image : %%~fF  ^(%%~zF bytes^)
    if %%~zF GTR 1205268 (
        echo.
        echo WARNING: the image is larger than the original Venezia firmware
        echo          ^(0x126B14 = 1,205,268 bytes^); vnzBridgeInit will reject it.
    )
)
goto :done

:fail
echo.
echo Build FAILED.
if not defined VNZ_NOPAUSE (
    echo %cmdcmdline% | find /i "%~nx0" >nul && pause
)
exit /b 1

:done
if not defined VNZ_NOPAUSE (
    echo %cmdcmdline% | find /i "%~nx0" >nul && pause
)
exit /b 0
