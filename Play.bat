@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=C:\Program Files\Epic Games\UE_5.8"
if not exist "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" (
    echo Set UE_ROOT to your Unreal Engine 5.8 directory.
    pause
    exit /b 1
)
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" AshenWardEditor Win64 Development -Project="%CD%\AshenWard.uproject" -WaitMutex
if errorlevel 1 (
    pause
    exit /b 1
)
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\AshenWard.uproject" -game -windowed -ResX=1440 -ResY=810 -NoSplash %*
