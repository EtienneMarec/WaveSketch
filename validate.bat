@echo off
rem Validates the built VST3 with pluginval, at the highest strictness level (10).
rem pluginval must be in tools\pluginval\pluginval.exe (see README.md).
setlocal
cd /d "%~dp0"

set "PLUGINVAL=tools\pluginval\pluginval.exe"
set "PLUGIN=%~dp0build\WaveSketch_artefacts\Release\VST3\WaveSketch.vst3"
set "LOGS=%~dp0build\pluginval-logs"

if not exist "%PLUGINVAL%" (
    echo pluginval not found: %PLUGINVAL%
    echo Download pluginval_Windows.zip from https://github.com/Tracktion/pluginval/releases
    echo and extract pluginval.exe into tools\pluginval\
    exit /b 1
)

if not exist "%PLUGIN%" (
    echo Plugin not found: run build.bat first
    exit /b 1
)

if not exist "%LOGS%" mkdir "%LOGS%"

rem pluginval is a windowed application: "start /wait" waits for it to finish and gets its exit code.
start "" /wait "%PLUGINVAL%" --strictness-level 10 --timeout-ms 600000 --output-dir "%LOGS%" --validate "%PLUGIN%"
set "RESULT=%errorlevel%"

echo.
if "%RESULT%"=="0" (
    echo pluginval: SUCCESS ^(strictness 10^). Log in %LOGS%
) else (
    echo pluginval: FAILED ^(code %RESULT%^). See the log in %LOGS%
)
exit /b %RESULT%
