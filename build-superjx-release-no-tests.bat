@echo off
rem SuperJX - editor and librarian for the Roland JX-10
rem SPDX-License-Identifier: AGPL-3.0-or-later
rem
rem Builds the VST3 plugin and the standalone program in Release, without the tests (RQ-BLD-002, RQ-BLD-008,
rem DEC-BLD-001, DEC-BLD-002).
rem Needs Git, CMake 3.25 or later and Visual Studio 2022 or later with "Desktop development with C++".
rem The first run downloads JUCE, so it needs a connection and takes longer.
rem To build and run the tests, use the "plugin" preset instead: see CONTRIBUTING.md.

setlocal

rem A folder of its own: SUPERJX_BUILD_TESTS=OFF stays in the CMake cache, and would remove the tests from build\plugin
set "BUILD_DIR=build\release-no-tests"
set "CONFIG=Release"
set "OUTPUT_DIR=%BUILD_DIR%\src\plugin\SuperJX_artefacts\%CONFIG%"

rem Work from the root of the project, wherever the script is called from
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: cmake was not found in the PATH.
    pause
    exit /b 1
)

echo === Configure ===
rem -B replaces the folder of the preset
cmake --preset plugin -B "%BUILD_DIR%" -DSUPERJX_BUILD_TESTS=OFF
if errorlevel 1 (
    echo ERROR: the configuration failed.
    pause
    exit /b 1
)

echo === Build ===
rem Only the two deliverables: the developer tools are left out
cmake --build "%BUILD_DIR%" --config %CONFIG% --parallel --target SuperJX_VST3 SuperJX_Standalone
if errorlevel 1 (
    echo ERROR: the build failed.
    pause
    exit /b 1
)

echo.
echo === Done ===
echo Standalone: %OUTPUT_DIR%\Standalone\SuperJX.exe
echo VST3:       %OUTPUT_DIR%\VST3\SuperJX.vst3
rem Keeps the window open after a double-click
pause
exit /b 0
