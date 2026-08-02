@echo off
rem ---------------------------------------------------------------------------
rem BNRL build script (Windows). Uses the cmake bundled with Visual Studio
rem BuildTools and the "Visual Studio 17 2022" generator, so no vcvars
rem activation is needed. NOTE: no parenthesized blocks in this file - paths
rem like "Program Files (x86)" break cmd.exe block parsing otherwise.
rem
rem Usage:  scripts\build.bat [build-dir]     (default: build)
rem ---------------------------------------------------------------------------
setlocal EnableDelayedExpansion

set "BUILD_DIR=%~1"
if "%BUILD_DIR%"=="" set "BUILD_DIR=build"

set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio"
set "CMAKE=%VSROOT%\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

if exist "%CMAKE%" goto :have_cmake
echo [bnrl] ERROR: cmake.exe not found at %CMAKE%
echo [bnrl] Install "Desktop development with C++" via the Visual Studio Installer.
exit /b 1

:have_cmake
echo [bnrl] Configuring (%BUILD_DIR%)...
"%CMAKE%" -S . -B "%BUILD_DIR%" -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto :fail

echo [bnrl] Building...
"%CMAKE%" --build "%BUILD_DIR%" --config Release
if errorlevel 1 goto :fail

echo [bnrl] Done. Binary: %BUILD_DIR%\Release\bnrl_tool.exe
exit /b 0

:fail
echo [bnrl] ERROR: build failed.
exit /b 1
