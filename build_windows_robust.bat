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
    
    REM Refresh environment again
    powershell -Command "Import-Module $env:ChocolateyInstall\helpers\chocolateyProfile.psm1; refreshenv"
    
    REM Check again
    cmake --version >nul 2>&1
    if %ERRORLEVEL% neq 0 (
        echo CMake still not found. Trying alternative approach...
        
        REM Find CMake in Chocolatey installation
        for /f "usebackq tokens=*" %%i in (`powershell -Command "Get-ChildItem 'C:\ProgramData\chocolatey\lib\cmake' -Recurse -Name 'cmake.exe' | Select-Object -First 1"`) do set CMAKE_PATH=%%i
        
        if defined CMAKE_PATH (
            set CMAKE_CMD=C:\ProgramData\chocolatey\lib\cmake\%CMAKE_PATH%
            echo Found CMake at: %CMAKE_CMD%
        ) else (
            echo CMake installation failed. Please install manually from https://cmake.org/download/
            pause
            exit /b 1
        )
    ) else (
        set CMAKE_CMD=cmake
    )
) else (
    set CMAKE_CMD=cmake
)

REM Check if vcpkg is available
if exist "C:\vcpkg\scripts\buildsystems\vcpkg.cmake" (
    echo Using existing vcpkg...
    set VCPKG_TOOLCHAIN=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
) else (
    echo Installing vcpkg...
    choco install vcpkg -y
    
    REM Set up vcpkg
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

REM Configure with CMake
echo Configuring project...
%CMAKE_CMD% .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 16 2019" -A x64
if %ERRORLEVEL% neq 0 (
    echo CMake configuration failed!
    pause
    exit /b 1
)

REM Build the project
echo Building project...
%CMAKE_CMD% --build . --config Release
if %ERRORLEVEL% neq 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo.
echo Build successful! 
echo.
echo To run the simulator:
echo   .\Release\TradingSimulator.exe
echo.
echo To run tests:
echo   ctest --verbose
echo.

pause


