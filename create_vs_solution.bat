@echo off
echo Creating Visual Studio solution without CMake...
echo ================================================

REM Check if Visual Studio is available
set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
if not exist "%VSWHERE%" (
    echo Visual Studio not found! Please install Visual Studio 2019 or 2022
    pause
    exit /b 1
)

REM Find Visual Studio path
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -property installationPath`) do set VS_PATH=%%i

REM Create solution file
echo Creating TradingSimulator.sln...
(
echo Microsoft Visual Studio Solution File, Format Version 12.00
echo # Visual Studio Version 16
echo VisualStudioVersion = 16.0.28729.10
echo MinimumVisualStudioVersion = 10.0.40219.1
echo Project("{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}"} = "TradingSimulator", "TradingSimulator.vcxproj", "{12345678-1234-1234-1234-123456789012}"
echo EndProject
echo Global
echo     GlobalSection(SolutionConfigurationPlatforms^) = preSolution
echo         Debug|x64 = Debug|x64
echo         Release|x64 = Release|x64
echo     EndGlobalSection
echo     GlobalSection(ProjectConfigurationPlatforms^) = preSolution
echo         {12345678-1234-1234-1234-123456789012}.Debug|x64.ActiveCfg = Debug|x64
echo         {12345678-1234-1234-1234-123456789012}.Debug|x64.Build.0 = Debug|x64
echo         {12345678-1234-1234-1234-123456789012}.Release|x64.ActiveCfg = Release|x64
echo         {12345678-1234-1234-1234-123456789012}.Release|x64.Build.0 = Release|x64
echo     EndGlobalSection
echo     GlobalSection(SolutionProperties^) = preSolution
echo         HideSolutionNode = FALSE
echo     EndGlobalSection
echo EndGlobal
) > TradingSimulator.sln

echo Solution file created! You can now open TradingSimulator.sln in Visual Studio
echo.
echo Note: You'll need to manually add source files and configure dependencies
echo For easier setup, we recommend installing CMake instead
echo.

pause


