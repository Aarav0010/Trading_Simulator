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

REM Check what Visual Studio versions are available
echo Checking for Visual Studio installations...
for /f "usebackq tokens=*" %%i in (`powershell -Command "& '${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe' -all -property displayName"`) do (
    echo Found: %%i
)

REM Try different generators in order of preference
echo.
echo Trying Visual Studio 2019...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 16 2019" -A x64 >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Visual Studio 2019
    goto :build
)

echo Trying Visual Studio 2017...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 15 2017" -A x64 >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Visual Studio 2017
    goto :build
)

echo Trying Visual Studio 2015...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 14 2015" -A x64 >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Visual Studio 2015
    goto :build
)

echo Visual Studio not found. Installing MinGW...
choco install mingw -y
powershell -Command "Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1; refreshenv"

echo Trying MinGW...
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using MinGW
    goto :build
)

echo Trying Ninja...
choco install ninja -y
powershell -Command "Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1; refreshenv"

cmake .. -G "Ninja" -DCMAKE_BUILD_TYPE=Release >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Using Ninja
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


