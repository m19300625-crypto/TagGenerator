@echo off
REM Build script for TagGenerator on Windows
REM Requires: Visual Studio 2022, CMake 3.22+, JUCE cloned nearby

set JUCE_DIR=%~dp0..\..\JUCE
if not exist "%JUCE_DIR%\CMakeLists.txt" (
    echo JUCE not found at %JUCE_DIR%
    echo Please clone JUCE: git clone https://github.com/juce-framework/JUCE.git %JUCE_DIR%
    pause
    exit /b 1
)

echo Building TagGenerator...
echo JUCE_DIR = %JUCE_DIR%

cmake -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR="%JUCE_DIR%" -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (
    echo CMake configure failed
    pause
    exit /b 1
)

cmake --build build --config Release --parallel
if errorlevel 1 (
    echo Build failed
    pause
    exit /b 1
)

echo.
echo Build successful!
echo Output: %~dp0build\TagGenerator_artefacts\Release\VST3\TagGenerator.vst3
echo.
echo To install, copy the .vst3 folder to:
echo   C:\Program Files\Common Files\VST3\
echo or
echo   %%LOCALAPPDATA%%\Programs\Common Files\VST3\
echo.

pause