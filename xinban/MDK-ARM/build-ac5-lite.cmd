@echo off
setlocal
rem Pass the installed UV4.exe path. Use its MDK-Lite product configuration
rem for this process only. The project selects the registered AC5 compiler.
if "%~1"=="" (
    echo Usage: build-ac5-lite.cmd "path-to-Keil\UV4\UV4.exe" [flash^|open]
    exit /b 2
)
set "uv=%~f1"
if not exist "%uv%" exit /b 2
for %%I in ("%~dp1..\ARM\sw\mappings") do set "ARM_PRODUCT_PATH=%%~fI"
if not exist "%ARM_PRODUCT_PATH%\mdk_lite.elmap" exit /b 2
set "ARM_TOOL_VARIANT=mdk_lite"
if /i "%~2"=="open" (
    start "" "%uv%" "%~dp0xinban.uvprojx"
    exit /b
)
set "uv_action=-r"
set "uv_log=keil-build.txt"
if /i "%~2"=="flash" (
    set "uv_action=-f"
    set "uv_log=keil-flash.txt"
)
pushd "%~dp0" || exit /b 2
"%uv%" %uv_action% xinban.uvprojx -t xinban -j0 -o "%uv_log%"
set "build_result=%errorlevel%"
if exist "%uv_log%" type "%uv_log%"
popd
exit /b %build_result%
