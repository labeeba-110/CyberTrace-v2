@echo off
rem Builds the CyberTrace GUI (CyberTrace.exe) with MSYS2 UCRT64 g++ and raylib.
setlocal
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 (
    echo [ERROR] g++ was not found.
    echo Add C:\msys64\ucrt64\bin to your PATH, or open the "MSYS2 UCRT64" terminal.
    exit /b 1
)

echo Building CyberTrace GUI...
g++ -std=c++17 -O2 -Wall -Wextra -I backend\include ^
    gui\main.cpp ^
    backend\src\CyberTraceApp.cpp ^
    backend\src\InvestigationManager.cpp ^
    backend\src\HistoryStack.cpp ^
    backend\src\DeviceManager.cpp ^
    backend\src\DeviceList.cpp ^
    backend\src\NetworkGraph.cpp ^
    backend\src\IncidentManager.cpp ^
    backend\src\IncidentList.cpp ^
    backend\src\IncidentBST.cpp ^
    backend\src\AlertManager.cpp ^
    backend\src\AlertQueue.cpp ^
    -o CyberTrace.exe -lraylib -mwindows
if errorlevel 1 (
    echo.
    echo [ERROR] Build failed.
    echo If the error says "raylib.h: No such file or directory", install raylib in MSYS2:
    echo     pacman -S mingw-w64-ucrt-x86_64-raylib
    exit /b 1
)

rem Copy the runtime DLLs next to the exe so it also runs on PCs without MSYS2.
set "GPP_DIR="
for /f "delims=" %%G in ('where g++') do if not defined GPP_DIR set "GPP_DIR=%%~dpG"
for %%D in (libraylib.dll glfw3.dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll) do (
    if exist "%GPP_DIR%%%D" copy /y "%GPP_DIR%%%D" . >nul
)

echo.
echo Build succeeded. Start the program with:  .\CyberTrace.exe
exit /b 0
