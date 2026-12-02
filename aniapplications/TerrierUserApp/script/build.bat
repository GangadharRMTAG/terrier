@echo off
setlocal

echo ==============================
echo TerrierApplication Build Started
echo ==============================

REM ==================================
REM Paths
REM ==================================

set PROJECT_ROOT=%~dp0..

set BUILD_AREA=%PROJECT_ROOT%\build-area

set PACKAGE_AREA=%PROJECT_ROOT%\package-area

set APP_PACKAGE=%PACKAGE_AREA%\TerrierApplication

REM ==================================
REM Qt
REM ==================================

set QTDIR=C:\Qt\6.8.2\msvc2022_64

set WINDEPLOYQT=%QTDIR%\bin\windeployqt.exe

REM ==================================
REM Application
REM ==================================

set APP_NAME=TerrierApplication.exe

REM ==================================
REM Clean old build/package
REM ==================================

if exist "%BUILD_AREA%" (
    rmdir /s /q "%BUILD_AREA%"
)

if exist "%PACKAGE_AREA%" (
    rmdir /s /q "%PACKAGE_AREA%"
)

mkdir "%BUILD_AREA%"
mkdir "%APP_PACKAGE%"

REM ==================================
REM Configure CMake
REM ==================================

echo Configuring CMake...

cmake -G "Visual Studio 17 2022" ^
      -A x64 ^
      -S "%PROJECT_ROOT%" ^
      -B "%BUILD_AREA%" ^
      -DCMAKE_PREFIX_PATH="%QTDIR%"

if errorlevel 1 (
    echo CMake configuration failed
    exit /b 1
)

REM ==================================
REM Build Application
REM ==================================

echo Building Application...

cmake --build "%BUILD_AREA%" --config Release

if errorlevel 1 (
    echo Build failed
    exit /b 1
)

REM ==================================
REM Copy EXE
REM ==================================

echo Copying Application...

copy "%BUILD_AREA%\bin\Release\%APP_NAME%" "%APP_PACKAGE%"

if errorlevel 1 (
    echo EXE copy failed
    exit /b 1
)


REM ==================================
REM Run windeployqt
REM ==================================

echo Deploying Qt libraries...


"%WINDEPLOYQT%" ^
--release ^
--qmldir "%PROJECT_ROOT%" ^
"%APP_PACKAGE%\%APP_NAME%"


if errorlevel 1 (
    echo windeployqt failed
    exit /b 1
)


REM ==================================
REM Package complete
REM ==================================

echo.
echo ==============================
echo Package Created Successfully
echo ==============================

echo Location:
echo %PACKAGE_AREA%


pause