@echo off
cd /d "%~dp0"
call Play.bat -WardPlus -UseFixedTimeStep -FPS=60 -stdout
