@echo off
rem The recommended voice model in a smaller file. See docs\MODELS.md.
call "%~dp0get-voice.bat" small
set R=%errorlevel%
pause
exit /b %R%
