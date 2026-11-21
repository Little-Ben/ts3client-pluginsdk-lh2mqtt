@echo off

REM --- Parameter aus Visual Studio abfangen ---
set "DLL_PATH=%1"
set "PLATFORM=%2"
set "CONFIG=%3"
set "PROJECT_DIR=%~4"

REM --- Falls PROJECT_DIR am Ende keinen Backslash hat, einen anhaengen ---
if not "%PROJECT_DIR:~-1%"=="\" set "PROJECT_DIR=%PROJECT_DIR%\"

REM --- Versionen felsenfest via PowerShell auslesen (ignoriert Kommentare durch ^) ---
FOR /F "usebackq tokens=*" %%A IN (`powershell -Command "if ((Get-Content '%PROJECT_DIR%plugin.c' -Raw) -match '(?m)^#define\s+PLUGIN_API_VERSION\s+(\d+)') { $Matches[1] } else { '999' }"`) DO set "API_VERSION=%%A"
FOR /F "usebackq tokens=*" %%B IN (`powershell -Command "if ((Get-Content '%PROJECT_DIR%plugin.c' -Raw) -match '(?m)^#define\s+SUB_VERSION\s+(\d+)') { $Matches[1] } else { '999' }"`) DO set "SUB_VERSION=%%B"

REM --- Ueberpruefen, ob das Auslesen fehlgeschlagen ist (Wert ist "999" oder leer) ---
if "%API_VERSION%"=="999" goto :version_error
if "%SUB_VERSION%"=="999" goto :version_error
if "%API_VERSION%"==""  goto :version_error
if "%SUB_VERSION%"==""  goto :version_error

echo [%CONFIG% ^| %PLATFORM%] Kopiere DLL fuer API %API_VERSION% (Sub: %SUB_VERSION%)...
copy %DLL_PATH% %AppData%\TS3Client\plugins


REM ===========================================================================
REM WEICHE 1: Wenn es ein Debug-Build ist, hier aufhoeren
REM ===========================================================================
if /I "%CONFIG%"=="Debug" (
    echo.
    echo ---------------------------------------------------------------------------
    echo [HINWEIS] Debug-DLL kopiert. Installer wird nur im Release-Modus erstellt!
    echo ---------------------------------------------------------------------------
    exit /b 0
)

REM ===========================================================================
REM WEICHE 2: Wenn es Release, aber Win32 ist, hier aufhoeren
REM ===========================================================================
if /I "%PLATFORM%"=="Win32" (
    echo.
    echo ---------------------------------------------------------------------------
    echo [HINWEIS] Win32-Release-DLL kopiert. Installer wird beim x64-Build erzeugt!
    echo ---------------------------------------------------------------------------
    exit /b 0
)


REM ===========================================================================
REM AB HIER: Nur noch Release + x64 (erstellt den finalen Installer)
REM ===========================================================================
echo.
echo Kopiere Icons
if not exist %AppData%\TS3Client\plugins\lh2mqtt mkdir %AppData%\TS3Client\plugins\lh2mqtt
copy icons\lh2mqtt\*.png %AppData%\TS3Client\plugins\lh2mqtt\
copy icons\lh2mqtt\*.crt %AppData%\TS3Client\plugins\lh2mqtt\

echo.
echo Bereite Installer vor
if not exist %AppData%\TS3Client\plugins\installer mkdir %AppData%\TS3Client\plugins\installer
if not exist %AppData%\TS3Client\plugins\installer\plugins mkdir %AppData%\TS3Client\plugins\installer\plugins
if not exist %AppData%\TS3Client\plugins\installer\plugins\lh2mqtt mkdir %AppData%\TS3Client\plugins\installer\plugins\lh2mqtt
copy "..\README.md" "%AppData%\TS3Client\plugins\installer"
copy icons\lh2mqtt\*.png %AppData%\TS3Client\plugins\installer\plugins\lh2mqtt
copy icons\lh2mqtt\*.crt %AppData%\TS3Client\plugins\installer\plugins\lh2mqtt

echo.
echo Erstelle package.ini
type icons\lh2mqtt\package_%API_VERSION%_begin.tmpl > %AppData%\TS3Client\plugins\installer\package.ini
echo Version = 1.%API_VERSION%.%SUB_VERSION% >> %AppData%\TS3Client\plugins\installer\package.ini
type icons\lh2mqtt\package_end.tmpl >> %AppData%\TS3Client\plugins\installer\package.ini

REM Pfade anpassen, falls die DLLs je nach Config woanders liegen (VS Standard)
copy %AppData%\TS3Client\plugins\lh2mqtt_x86.dll %AppData%\TS3Client\plugins\installer\plugins\lh2mqtt_x86.dll
copy %AppData%\TS3Client\plugins\lh2mqtt_x64.dll %AppData%\TS3Client\plugins\installer\plugins\lh2mqtt_x64.dll

cd /d %AppData%\TS3Client\plugins\installer\

echo.
echo Loesche vorhandenen TS3-Plugin Installer
del /Q lh2mqtt_1_%API_VERSION%_%SUB_VERSION%.ts3_plugin 2>nul

REM echo.
REM echo Erstelle TS3-Plugin Installer via PowerShell...
REM powershell -Command "Compress-Archive -Path 'package.ini', 'plugins' -DestinationPath 'lh2mqtt_1_%API_VERSION%_%SUB_VERSION%.zip' -Force"
REM ren "lh2mqtt_1_%API_VERSION%_%SUB_VERSION%.zip" "lh2mqtt_1_%API_VERSION%_%SUB_VERSION%.ts3_plugin"

echo.
echo Erstelle TS3-Plugin Installer via 7-Zip...
"C:\Program Files\7-Zip\7z.exe" a -tzip "lh2mqtt_1_%API_VERSION%_%SUB_VERSION%.ts3_plugin" package.ini README.md plugins

REM --- Ueberpruefung ---
echo.
if exist "lh2mqtt_1_%API_VERSION%_%SUB_VERSION%.ts3_plugin" (
    echo [ERFOLG] Installer lh2mqtt_1_%API_VERSION%_%SUB_VERSION%.ts3_plugin wurde erfolgreich erstellt!
) else (
    echo [FEHLER] Installer konnte nicht erstellt werden!
)

echo.
echo.
cd /d "%PROJECT_DIR%"
exit /b 0

:version_error
echo.
echo ---------------------------------------------------------------------------
echo [FEHLER] API_VERSION oder SUB_VERSION konnte nicht ausgelesen werden!
echo          Bitte die Definitionen in der plugin.c ueberpruefen.
echo ---------------------------------------------------------------------------
echo.
cd /d "%PROJECT_DIR%"
exit /b 1