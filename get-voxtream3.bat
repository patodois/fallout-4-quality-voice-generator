@echo off
rem The second voice model. See docs\MODELS.md.
call "%~dp0get-voice.bat" voxtream3
set R=%errorlevel%
pause
exit /b %R%
