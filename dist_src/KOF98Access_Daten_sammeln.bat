@echo off
rem KOF98Access: Protokolle und Einstellungen als ZIP auf den Desktop legen.
setlocal
cd /d "%~dp0"
for /f %%i in ('powershell -NoProfile -Command "Get-Date -Format yyyy-MM-dd_HH-mm-ss"') do set "STAMP=%%i"
set "TMPD=%TEMP%\KOF98Access_Daten_%STAMP%"
if exist "%TMPD%" rmdir /s /q "%TMPD%"
mkdir "%TMPD%"
if exist "KOF98Access\*.log" copy /y "KOF98Access\*.log" "%TMPD%\" >nul
if exist "KOF98Access\*.ini" copy /y "KOF98Access\*.ini" "%TMPD%\" >nul
if exist "KOF98Access\*.txt" copy /y "KOF98Access\*.txt" "%TMPD%\" >nul
if exist "KOF98Access\Protokolle" xcopy /e /i /y /q "KOF98Access\Protokolle" "%TMPD%\Protokolle" >nul
if exist "%LOCALAPPDATA%\KOF98Access" xcopy /e /i /y /q "%LOCALAPPDATA%\KOF98Access" "%TMPD%\LocalAppData" >nul
dir /b > "%TMPD%\spielordner.txt" 2>nul
if exist "%LOCALAPPDATA%\CrashDumps" (
  for %%f in ("%LOCALAPPDATA%\CrashDumps\KingOfFighters98UM*.dmp") do copy /y "%%f" "%TMPD%\" >nul
)
if exist "%LOCALAPPDATA%\Microsoft\Windows\WER\ReportArchive" (
  for /d %%d in ("%LOCALAPPDATA%\Microsoft\Windows\WER\ReportArchive\AppCrash_KingOfFighters98*") do xcopy /e /i /y /q "%%d" "%TMPD%\WER\%%~nxd" >nul
)
set "ZIP=%USERPROFILE%\Desktop\KOF98Access_Daten_%STAMP%.zip"
for /f "usebackq delims=" %%d in (`powershell -NoProfile -Command "[Environment]::GetFolderPath('Desktop')"`) do set "ZIP=%%d\KOF98Access_Daten_%STAMP%.zip"
powershell -NoProfile -Command "Compress-Archive -Path '%TMPD%\*' -DestinationPath '%ZIP%' -Force"
rmdir /s /q "%TMPD%"
if exist "%ZIP%" (
  echo Fertig. Die Datei KOF98Access_Daten_%STAMP%.zip liegt auf dem Desktop.
) else (
  echo Die ZIP-Datei konnte nicht erstellt werden.
)
pause
