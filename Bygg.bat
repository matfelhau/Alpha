@echo off
set "UE=C:\Users\mathi\Epic Games\UE_5.9\Engine"
call "%UE%\Build\BatchFiles\Build.bat" HordespillEditor Win64 Development "-Project=%~dp0Hordespill.uproject" -WaitMutex
if errorlevel 1 pause
