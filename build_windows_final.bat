@echo off
echo Building High-Performance Trading Simulator for Windows...
echo ========================================================

REM Import Chocolatey profile and refresh environment
powershell -Command "Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1; refreshenv"

REM Clean build directory
echo Cleaning build directory...
if exist "build" (
    rmdir /s /q build
)
mkdir build
cd build

REM Check if vcpkg is available
if exist "C:\vcpkg\scripts\buildsystems\vcpkg.cmake" (
    echo Using existing vcpkg...
    set VCPKG_TOOLCHAIN=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
) else (
    echo Installing vcpkg...
    choco install vcpkg -y
    cd C:\vcpkg
    .\bootstrap-vcpkg.bat
    .\vcpkg integrate install
    cd /d %~dp0\build
    set VCPKG_TOOLCHAIN=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
)

REM Install dependencies
echo Installing dependencies...
C:\vcpkg\vcpkg.exe install boost-system boost-thread boost-chrono gtest --triplet x64-windows

REM Try Visual Studio Build Tools first
echo Trying Visual Studio Build Tools...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 17 2022" -A x64 >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Visual Studio Build Tools
    goto :build
)

REM Try Visual Studio 2019
echo Trying Visual Studio 2019...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 16 2019" -A x64 >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Visual Studio 2019
    goto :build
)

REM Try MinGW with C++17 fallback
echo Trying MinGW with C++17 fallback...
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using MinGW with C++17
    goto :build
)

REM Try Ninja
echo Trying Ninja...
choco install ninja -y
powershell -Command "Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1; refreshenv"

cmake .. -G "Ninja" -DCMAKE_BUILD_TYPE=Release >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Ninja
    goto :build
)

REM Install Visual Studio Build Tools as last resort
echo Installing Visual Studio Build Tools...
choco install visualstudio2022buildtools -y
powershell -Command "Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1; refreshenv"

echo Trying Visual Studio Build Tools again...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 17 2022" -A x64 >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Visual Studio Build Tools
    goto :build
)

echo No suitable generator found!
pause
exit /b 1

:build
REM Build the project
echo Building project...
cmake --build . --config Release
if %ERRORLEVEL% neq 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo.
echo Build successful! 
echo.
echo To run the simulator:
if "%GENERATOR%"=="MinGW Makefiles" (
    echo   .\TradingSimulator.exe
) else if "%GENERATOR%"=="Ninja" (
    echo   .\TradingSimulator.exe
) else (
    echo   .\Release\TradingSimulator.exe
)
echo.
echo To run tests:
echo   ctest --verbose
echo.

pause


