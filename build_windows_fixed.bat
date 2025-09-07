@echo off
echo Building High-Performance Trading Simulator for Windows...
echo ========================================================

REM Check if CMake is available
cmake --version >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo CMake not found. Installing CMake...
    echo.
    echo Please choose installation method:
    echo 1. Download from official website (recommended)
    echo 2. Use Chocolatey package manager
    echo 3. Use Visual Studio's built-in CMake
    echo.
    set /p choice="Enter choice (1-3): "
    
    if "%choice%"=="1" (
        echo.
        echo Please download CMake from: https://cmake.org/download/
        echo Make sure to check "Add CMake to system PATH" during installation
        echo After installation, restart this script
        pause
        exit /b 1
    ) else if "%choice%"=="2" (
        echo Installing CMake via Chocolatey...
        powershell -Command "Set-ExecutionPolicy Bypass -Scope Process -Force; [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))"
        choco install cmake -y
        refreshenv
    ) else if "%choice%"=="3" (
        echo Using Visual Studio's built-in CMake...
        set CMAKE_PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
        if exist "%CMAKE_PATH%" (
            for /f "usebackq tokens=*" %%i in (`"%CMAKE_PATH%" -latest -property installationPath`) do set VS_PATH=%%i
            set CMAKE_EXE=%VS_PATH%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe
            if exist "%CMAKE_EXE%" (
                set CMAKE_CMD="%CMAKE_EXE%"
            ) else (
                echo Visual Studio CMake not found!
                pause
                exit /b 1
            )
        ) else (
            echo Visual Studio not found!
            pause
            exit /b 1
        )
    ) else (
        echo Invalid choice!
        pause
        exit /b 1
    )
) else (
    set CMAKE_CMD=cmake
)

REM Check if vcpkg is available
if exist "C:\vcpkg\scripts\buildsystems\vcpkg.cmake" (
    echo Using vcpkg for dependencies...
    set VCPKG_TOOLCHAIN=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
) else (
    echo vcpkg not found. Installing vcpkg...
    git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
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


