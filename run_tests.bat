@echo off
rem Compiles and runs every test suite in the tests folder.
setlocal enabledelayedexpansion
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 (
    echo [ERROR] g++ was not found. Add C:\msys64\ucrt64\bin to your PATH.
    exit /b 1
)

if not exist build\tests mkdir build\tests

set "SRC=backend\src\CyberTraceApp.cpp backend\src\InvestigationManager.cpp backend\src\HistoryStack.cpp backend\src\DeviceManager.cpp backend\src\DeviceList.cpp backend\src\NetworkGraph.cpp backend\src\IncidentManager.cpp backend\src\IncidentList.cpp backend\src\IncidentBST.cpp backend\src\AlertManager.cpp backend\src\AlertQueue.cpp"
set FAILED=0
set TOTAL=0

for %%T in (tests\*.cpp) do (
    set /a TOTAL+=1
    g++ -std=c++17 -Wall -Wextra -pedantic -I backend\include !SRC! "%%T" -o "build\tests\%%~nT.exe"
    if errorlevel 1 (
        echo [COMPILE ERROR] %%~nT
        set /a FAILED+=1
    ) else (
        "build\tests\%%~nT.exe" > "build\tests\%%~nT.log"
        if errorlevel 1 (
            echo [FAIL] %%~nT   see build\tests\%%~nT.log
            set /a FAILED+=1
        ) else (
            for /f "delims=" %%L in ('findstr /C:" passed, " "build\tests\%%~nT.log"') do echo [OK]   %%~nT: %%L
        )
    )
)

echo.
if !FAILED! equ 0 (
    echo All !TOTAL! test suites passed.
    exit /b 0
)
echo !FAILED! of !TOTAL! test suites failed.
exit /b 1
