@echo off
rem Starter hordespillet i et eget vindu. Bygger ikke; bruk "Bygg.bat" etter kodeendringer.
set "UE=C:\Users\mathi\Epic Games\UE_5.9\Engine"
if not exist "%~dp0Binaries\Win64\UnrealEditor-Hordespill.dll" call "%~dp0Bygg.bat"
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%~dp0Hordespill.uproject" -game -windowed -ResX=1920 -ResY=1080 -nosplash %*
