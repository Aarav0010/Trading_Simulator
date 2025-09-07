# PowerShell script to build Trading Simulator on Windows
# Run with: powershell -ExecutionPolicy Bypass -File build_windows.ps1

Write-Host "🚀 Building High-Performance Trading Simulator for Windows" -ForegroundColor Green
Write-Host "=========================================================" -ForegroundColor Green

# Check for Visual Studio
$vsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vsWhere) {
    $vsPath = & $vsWhere -latest -property installationPath
    Write-Host "✅ Found Visual Studio at: $vsPath" -ForegroundColor Green
} else {
    Write-Host "❌ Visual Studio not found. Please install Visual Studio 2019 or 2022" -ForegroundColor Red
    exit 1
}

# Check for vcpkg
$vcpkgPath = "C:\vcpkg\scripts\buildsystems\vcpkg.cmake"
if (Test-Path $vcpkgPath) {
    Write-Host "✅ Found vcpkg at: C:\vcpkg" -ForegroundColor Green
} else {
    Write-Host "❌ vcpkg not found. Installing vcpkg..." -ForegroundColor Yellow
    git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
    Set-Location C:\vcpkg
    .\bootstrap-vcpkg.bat
    .\vcpkg integrate install
    Set-Location $PSScriptRoot
}

# Install dependencies
Write-Host "📦 Installing dependencies..." -ForegroundColor Yellow
& C:\vcpkg\vcpkg.exe install boost-system boost-thread boost-chrono gtest --triplet x64-windows

# Create build directory
if (Test-Path "build") {
    Remove-Item -Recurse -Force build
}
New-Item -ItemType Directory -Path "build" | Out-Null
Set-Location build

# Configure with CMake
Write-Host "⚙️  Configuring project..." -ForegroundColor Yellow
$cmakeArgs = @(
    "..",
    "-DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake",
    "-G", "Visual Studio 16 2019",
    "-A", "x64"
)

& cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) {
    Write-Host "❌ CMake configuration failed!" -ForegroundColor Red
    exit 1
}

# Build the project
Write-Host "🔨 Building project..." -ForegroundColor Yellow
& cmake --build . --config Release --parallel
if ($LASTEXITCODE -ne 0) {
    Write-Host "❌ Build failed!" -ForegroundColor Red
    exit 1
}

Write-Host "✅ Build successful!" -ForegroundColor Green
Write-Host ""
Write-Host "To run the simulator:" -ForegroundColor Cyan
Write-Host "  .\Release\TradingSimulator.exe" -ForegroundColor White
Write-Host ""
Write-Host "To run tests:" -ForegroundColor Cyan
Write-Host "  ctest --verbose" -ForegroundColor White
Write-Host ""

# Ask if user wants to run the simulator
$run = Read-Host "Would you like to run the simulator now? (y/n)"
if ($run -eq "y" -or $run -eq "Y") {
    Write-Host "🚀 Starting Trading Simulator..." -ForegroundColor Green
    & .\Release\TradingSimulator.exe
}


