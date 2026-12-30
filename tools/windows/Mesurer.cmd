@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "CSC=%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%CSC%" set "CSC=%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if not exist "%CSC%" goto compiler
if not defined LOCALAPPDATA goto failed
set "OUT=%LOCALAPPDATA%\BloodStudio"
if not exist "%OUT%\" mkdir "%OUT%"
if not exist "%OUT%\" goto failed
"%CSC%" /nologo /target:winexe /codepage:65001 /optimize+ /out:"%OUT%\Mesurer.exe" /reference:System.dll,System.Drawing.dll,System.Windows.Forms.dll "%~dp0Trial.cs" "%~dp0Mesurer.cs"
if errorlevel 1 goto failed
start "" "%OUT%\Mesurer.exe"
exit /b 0
:compiler
echo Compilateur .NET Framework introuvable. Aucun logiciel installe.
pause
exit /b 1
:failed
echo Impossible de lancer la mesure. Fermez la fenetre precedente si elle existe.
pause
exit /b 1
