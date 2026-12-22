@echo off
rem Henter tilbake en tidligere versjon av spillet. Skriptet ligger i scripts\pc i repoet.
chcp 65001 >nul
powershell -NoProfile -ExecutionPolicy Bypass -File "D:\Hordespill-versjoner\versjoner.ps1" meny %*
echo.
pause
