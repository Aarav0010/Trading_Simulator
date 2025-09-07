@echo off
echo Building High-Performance Trading Simulator for Windows...
echo ========================================================

REM Check if vcpkg is available
if exist "C:\vcpkg\scripts\buildsystems\vcpkg.cmake" (
    echo Using vcpkg for dependencies...
    set VCPKG_TOOLCHAIN=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
) else (
    echo vcpkg not found. Please install vcpkg first.
    echo Download from: https://github.com/Microsoft/vcpkg
    pause
    exit /b 1
)

REM Create build directory
if not exist "build" mkdir build
cd build

REM Configure with CMake
echo Configuring project...
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN% -G "Visual Studio 16 2019" -A x64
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
echo   .\Release\TradingSimulator.exe
echo.
echo To run tests:
echo   ctest --verbose
echo.

pause


