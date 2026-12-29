@echo off
rem Run in a x64 Native Tools Command Prompt for VS 2022. No library is needed. See docs\BUILDING.md.
cd /d "%~dp0"
if not exist build mkdir build
if not exist build\w mkdir build\w
if not exist build\c mkdir build\c
if not exist build\t mkdir build\t
set FLAGS=/nologo /std:c++20 /O2 /MT /EHsc /utf-8 /W4 /DUNICODE /D_UNICODE
set LIBS=shell32.lib ole32.lib user32.lib gdi32.lib advapi32.lib
if "%~1"=="" goto all
goto %~1
:all
:cli
cl %FLAGS% /Fobuild\c\ /Febuild\QualityVoiceGeneratorCli.exe src\cli.cpp %LIBS% || exit /b 1
if not "%~1"=="" goto done
:tests
cl %FLAGS% /Fobuild\t\ /Febuild\tests.exe src\tests.cpp %LIBS% || exit /b 1
build\tests.exe || exit /b 1
if not "%~1"=="" goto done
:window
cl %FLAGS% /Fobuild\w\ /Febuild\QualityVoiceGenerator.exe src\window.cpp %LIBS% comctl32.lib /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED "/MANIFESTDEPENDENCY:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'" || exit /b 1
:done
echo BUILD OK
