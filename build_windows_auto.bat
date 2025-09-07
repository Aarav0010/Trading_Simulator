@echo off
echo Building High-Performance Trading Simulator for Windows...
echo ========================================================

REM Import Chocolatey profile and refresh environment
powershell -Command "Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1; refreshenv"

REM Check if CMake is available
cmake --version >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo CMake not found. Installing CMake...
    choco install cmake -y
    powershell -Command "Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1; refreshenv"
)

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
    cd /d %~dp0
    set VCPKG_TOOLCHAIN=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
)

REM Install dependencies
echo Installing dependencies...
C:\vcpkg\vcpkg.exe install boost-system boost-thread boost-chrono gtest --triplet x64-windows

REM Create build directory
if not exist "build" mkdir build
cd build

REM Try different generators in order of preference
echo Trying Visual Studio 2022...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 17 2022" -A x64 >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Visual Studio 2022
    set GENERATOR=Visual Studio 17 2022
    set ARCH=x64
    goto :build
)

echo Trying Visual Studio 2019...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 16 2019" -A x64 >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Visual Studio 2019
    set GENERATOR=Visual Studio 16 2019
    set ARCH=x64
    goto :build
)

echo Trying Ninja...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Ninja" -DCMAKE_BUILD_TYPE=Release >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Ninja
    set GENERATOR=Ninja
    set ARCH=
    goto :build
)

echo Trying MinGW...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using MinGW
    set GENERATOR=MinGW Makefiles
    set ARCH=
    goto :build
)

echo No suitable generator found. Installing Visual Studio...
choco install visualstudio2022community -y
echo Please restart this script after Visual Studio installation completes.
pause
exit /b 1

:build
REM Configure with selected generator
echo Configuring project with %GENERATOR%...
if defined ARCH (
    cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "%GENERATOR%" -A %ARCH%
) else (
    cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "%GENERATOR%" -DCMAKE_BUILD_TYPE=Release
)

if %ERRORLEVEL% neq 0 (
    echo CMake configuration failed!
    pause
    exit /b 1
)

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
if "%GENERATOR%"=="Ninja" (
    echo   .\TradingSimulator.exe
) else if "%GENERATOR%"=="MinGW Makefiles" (
    echo   .\TradingSimulator.exe
) else (
    echo   .\Release\TradingSimulator.exe
)
echo.
echo To run tests:
echo   ctest --verbose
echo.

pause


