@echo off
rem Starter hordespillet i et eget vindu. Bygger ikke; bruk "Bygg.bat" etter kodeendringer.
set "UE=C:\Users\mathi\Epic Games\UE_5.9\Engine"
rem Unreal skal ikke vente paa et bygg som gaar. Gjelder bare spillet som startes her.
set "UE_SKIP_UBT_SDK_SETUP=1"
if not exist "%~dp0Binaries\Win64\UnrealEditor-Hordespill.dll" call "%~dp0Bygg.bat"
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%~dp0Hordespill.uproject" -game -nosplash %*
