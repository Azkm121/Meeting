@echo off
setlocal

set "ROOT=%~dp0.."
set "QTDIR=D:\Qt5.15.2\5.15.2\mingw81_64"
set "MINGW=D:\Qt5.15.2\Tools\mingw810_64"
set "FFMPEG=D:\third_party\ffmpeg-master-latest-win64-gpl-shared"
set "BUILD_DIR=%ROOT%\build-MeetingClient-Qt5152-64-Debug"

if not exist "%QTDIR%\bin\qmake.exe" (
    echo [ERROR] qmake not found: %QTDIR%\bin\qmake.exe
    exit /b 1
)

if not exist "%MINGW%\bin\mingw32-make.exe" (
    echo [ERROR] mingw32-make not found: %MINGW%\bin\mingw32-make.exe
    exit /b 1
)

set "PATH=%QTDIR%\bin;%MINGW%\bin;%PATH%"

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
pushd "%BUILD_DIR%"

echo [INFO] Using Qt:
"%QTDIR%\bin\qmake.exe" -v
echo.

echo [INFO] Generating Makefile...
"%QTDIR%\bin\qmake.exe" "%ROOT%\client\MeetingClient.pro" -spec win32-g++ "CONFIG+=debug"
if errorlevel 1 (
    popd
    exit /b 1
)

echo [INFO] Building MeetingClient with Qt 5.15.2 MinGW 64bit...
"%MINGW%\bin\mingw32-make.exe" -j2
set "BUILD_RESULT=%ERRORLEVEL%"
if "%BUILD_RESULT%"=="0" (
    echo [INFO] Copying FFmpeg runtime DLLs...
    if exist "%FFMPEG%\bin" (
        copy /Y "%FFMPEG%\bin\avcodec-62.dll" "%BUILD_DIR%\debug\" >nul
        copy /Y "%FFMPEG%\bin\avutil-60.dll" "%BUILD_DIR%\debug\" >nul
        copy /Y "%FFMPEG%\bin\swscale-9.dll" "%BUILD_DIR%\debug\" >nul
    )
)

popd
exit /b %BUILD_RESULT%
