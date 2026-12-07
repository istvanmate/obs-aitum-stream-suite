@echo off
rem ---------------------------------------------------------------------------
rem  Aitum Stream Suite - local Windows build (+ optional install)
rem
rem  Prerequisites (one time):
rem    - Visual Studio 2022 (Community is fine) with "Desktop development with C++"
rem      and a Windows 10/11 SDK
rem    - CMake 3.28 or newer on PATH   (winget install Kitware.CMake)
rem    - Git on PATH                   (winget install Git.Git)
rem
rem  Usage:
rem    build-windows.cmd            build only
rem    build-windows.cmd install    build, then install into OBS (run as Administrator,
rem                                 OBS must be closed)
rem
rem  The sources are copied to %LOCALAPPDATA%\aitum-build first, so building works
rem  even when this folder is a shared/network folder from the Mac. The first run
rem  downloads OBS sources, obs-deps and Qt (a few hundred MB) into that folder;
rem  later runs reuse them.
rem ---------------------------------------------------------------------------
setlocal EnableExtensions

set "SRC=%~dp0"
set "WORK=%LOCALAPPDATA%\aitum-build\src"
set "RELEASE=%LOCALAPPDATA%\aitum-build\release"
set "CONFIG=RelWithDebInfo"
set "PLUGIN=aitum-stream-suite"
set "OBS_PLUGINS=%ProgramData%\obs-studio\plugins"

where cmake >nul 2>&1 || (echo [x] cmake not found on PATH & goto :fail)
where git >nul 2>&1 || (echo [x] git not found on PATH & goto :fail)

echo [1/4] Copying sources to %WORK%
rem /XD keeps downloaded deps and the build folder between runs
robocopy "%SRC%." "%WORK%" /MIR /XD build_x64 release .deps /NFL /NDL /NJH /NJS /NP >nul
if %ERRORLEVEL% GEQ 8 (echo [x] copying sources failed & goto :fail)

pushd "%WORK%" || goto :fail

echo [2/4] Configuring
cmake --preset windows-x64 || goto :fail_pop

echo [3/4] Building (%CONFIG%)
cmake --build --preset windows-x64 --config %CONFIG% --parallel -- /consoleLoggerParameters:Summary /noLogo || goto :fail_pop

echo [4/4] Staging to %RELEASE%
if exist "%RELEASE%" rmdir /s /q "%RELEASE%"
cmake --install build_x64 --prefix "%RELEASE%" --config %CONFIG% || goto :fail_pop
popd

echo.
echo Build OK:
echo   %RELEASE%\%PLUGIN%\bin\64bit\%PLUGIN%.dll
echo   %RELEASE%\%PLUGIN%\data\

if /i not "%~1"=="install" (
	echo.
	echo Run "build-windows.cmd install" as Administrator to install it into OBS.
	goto :done
)

rem --- install -------------------------------------------------------------
net session >nul 2>&1 || (echo [x] install needs an Administrator command prompt & goto :fail)
tasklist /fi "imagename eq obs64.exe" | find /i "obs64.exe" >nul && (echo [x] close OBS first & goto :fail)

for /f %%t in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"') do set "STAMP=%%t"
set "BACKUP=%LOCALAPPDATA%\aitum-build\backup-%STAMP%"

rem Move the current install out of the plugins folder entirely (a backup inside
rem plugins\ would be loaded by OBS as a second plugin).
if exist "%OBS_PLUGINS%\%PLUGIN%" (
	echo Backing up current install to %BACKUP%
	move "%OBS_PLUGINS%\%PLUGIN%" "%BACKUP%" >nul || (echo [x] backup failed & goto :fail)
)

robocopy "%RELEASE%\%PLUGIN%" "%OBS_PLUGINS%\%PLUGIN%" /E /NFL /NDL /NJH /NJS /NP >nul
if %ERRORLEVEL% GEQ 8 (echo [x] install copy failed & goto :fail)

echo.
echo Installed to %OBS_PLUGINS%\%PLUGIN%
if defined BACKUP if exist "%BACKUP%" (
	echo To undo: delete that folder and move "%BACKUP%" back to "%OBS_PLUGINS%\%PLUGIN%"
)
goto :done

:fail_pop
popd
:fail
echo.
echo FAILED
endlocal
exit /b 1

:done
endlocal
exit /b 0
