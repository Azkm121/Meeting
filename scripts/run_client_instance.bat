@echo off
setlocal

set "ROOT=%~dp0.."
set "QTDIR=D:\Qt5.15.2\5.15.2\mingw81_64"
set "MINGW=D:\Qt5.15.2\Tools\mingw810_64"
set "FFMPEG=D:\third_party\ffmpeg-master-latest-win64-gpl-shared"
set "BUILD_DIR=%ROOT%\build-MeetingClient-Qt5152-64-Debug\debug"

if not exist "%BUILD_DIR%\MeetingClient.exe" (
    set "BUILD_DIR=%ROOT%\build-MeetingClient-mingw64-Debug\debug"
)

if not exist "%BUILD_DIR%\MeetingClient.exe" (
    echo [ERROR] MeetingClient.exe not found. Build the client first.
    exit /b 1
)

if "%~1"=="" (
    set "INSTANCE=%RANDOM%"
) else (
    set "INSTANCE=%~1"
)

if not "%~2"=="" (
    set "MEETING_CAMERA_INDEX=%~2"
)

set "RUN_ID=%TIME::=%-%RANDOM%"
set "RUN_ID=%RUN_ID: =0%"
set "RUN_ID=%RUN_ID:.=%"
set "RUN_DIR=%ROOT%\runtime\client-%INSTANCE%-%RUN_ID%"
if not exist "%RUN_DIR%" mkdir "%RUN_DIR%"

copy /Y "%BUILD_DIR%\MeetingClient.exe" "%RUN_DIR%\" >nul
copy /Y "%QTDIR%\bin\Qt5Core.dll" "%RUN_DIR%\" >nul
copy /Y "%QTDIR%\bin\Qt5Gui.dll" "%RUN_DIR%\" >nul
copy /Y "%QTDIR%\bin\Qt5Widgets.dll" "%RUN_DIR%\" >nul
copy /Y "%QTDIR%\bin\Qt5Network.dll" "%RUN_DIR%\" >nul
copy /Y "%QTDIR%\bin\Qt5Multimedia.dll" "%RUN_DIR%\" >nul
copy /Y "%QTDIR%\bin\Qt5MultimediaWidgets.dll" "%RUN_DIR%\" >nul
copy /Y "%MINGW%\bin\libgcc_s_seh-1.dll" "%RUN_DIR%\" >nul
copy /Y "%MINGW%\bin\libstdc++-6.dll" "%RUN_DIR%\" >nul
copy /Y "%MINGW%\bin\libwinpthread-1.dll" "%RUN_DIR%\" >nul
copy /Y "%FFMPEG%\bin\*.dll" "%RUN_DIR%\" >nul

if not exist "%RUN_DIR%\platforms" mkdir "%RUN_DIR%\platforms"
copy /Y "%QTDIR%\plugins\platforms\qwindows.dll" "%RUN_DIR%\platforms\" >nul

if not exist "%RUN_DIR%\mediaservice" mkdir "%RUN_DIR%\mediaservice"
copy /Y "%QTDIR%\plugins\mediaservice\*.dll" "%RUN_DIR%\mediaservice\" >nul

if not exist "%RUN_DIR%\audio" mkdir "%RUN_DIR%\audio"
copy /Y "%QTDIR%\plugins\audio\*.dll" "%RUN_DIR%\audio\" >nul

if not exist "%RUN_DIR%\imageformats" mkdir "%RUN_DIR%\imageformats"
copy /Y "%QTDIR%\plugins\imageformats\*.dll" "%RUN_DIR%\imageformats\" >nul

set "PATH=%RUN_DIR%;%QTDIR%\bin;%MINGW%\bin;%FFMPEG%\bin;%PATH%"
echo [INFO] Starting MeetingClient-%INSTANCE% camera_index=%MEETING_CAMERA_INDEX% run_dir=%RUN_DIR%
start "MeetingClient-%INSTANCE%" "%RUN_DIR%\MeetingClient.exe"
