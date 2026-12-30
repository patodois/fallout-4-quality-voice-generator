@echo off
rem Downloads the voice engine and a voice model from their own pages, checks them, and puts each in its place.
rem   get-voice.bat              Audio8, the recommended one
rem   get-voice.bat small        Audio8 in a smaller file
rem   get-voice.bat voxtream3    VoXtream3, the second one, and eSpeak NG, which it needs
rem To use files you already have, put them in the "download" folder first, with the same names.
setlocal
cd /d "%~dp0"
set ZIP=audio-v0.9.10-preview-bin-windows-x64-vulkan-portable.zip
set ZIP_SHA=3a80ed863d0e1fd348e27234ee64f9846135f12c135acd8e770a66658374e5b2
set ZIP_URL=https://github.com/0xShug0/audio.cpp/releases/download/v0.9.10-preview/%ZIP%
set MSI=espeak-ng.msi
set MSI_SHA=7f673c709ea5dd579d3b5ebb98688cc575328a6ab7438d2bc405b88cedaeafb9
set MSI_URL=https://github.com/espeak-ng/espeak-ng/releases/download/1.52.0/%MSI%
if "%~1"=="" goto audio8
if /i "%~1"=="small" goto small
if /i "%~1"=="voxtream3" goto voxtream3
echo Use get-voice.bat alone, get-voice.bat small, or get-voice.bat voxtream3
exit /b 2

:audio8
set MODEL=audio8-tts-realistic-0.6b-bf16.gguf
set MODEL_SHA=77b1025faec0ef371d2c332f25bf1df5fae9f5c51f3b342f99cdf197e71a1394
set MODEL_URL=https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF/resolve/main/%MODEL%
set PLACE=models\audio8-realistic
set SIZE=1.9 GB
goto start

:small
set MODEL=audio8-tts-realistic-0.6b-q8_0.gguf
set MODEL_SHA=e8a2402b50341b12316f94e78afd8b69d38010c5d3ba3878d64ca8f9ea90a930
set MODEL_URL=https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF/resolve/main/%MODEL%
set PLACE=models\audio8-realistic-small
set SIZE=1.4 GB
rem Until version 1.1.1 this file was in the folder of the larger one.
if not exist %PLACE%\%MODEL% if exist models\audio8-realistic\%MODEL% move /y models\audio8-realistic\%MODEL% %PLACE%\ >nul
goto start

:voxtream3
set MODEL=voxtream3-q8_0.gguf
set MODEL_SHA=573e7cbc0d1820256a3ae36313ca15669745500113a6bfcd737bcfcb2aaaaaaf
set MODEL_URL=https://huggingface.co/audio-cpp/audio.cpp-gguf/resolve/main/VoXtream3-GGUF/%MODEL%
set PLACE=models\voxtream3
set SIZE=0.9 GB
echo VoXtream3 is NOT for commercial use (CC BY-NC 4.0), and its authors forbid making someone's speech without their consent.

:start
if not exist %PLACE%\model.ini echo This file must stay beside the "models" folder of the program.& exit /b 1
if not exist download mkdir download

rem An engine from before VoXtream3 is replaced by this one, which runs both.
if exist engine\audiocpp_server.exe if exist engine\model_specs\voxtream3.json goto espeak
echo Voice engine, 60 MB
call :get %ZIP% %ZIP_URL% %ZIP_SHA% || exit /b 1
if not exist engine mkdir engine
"%SystemRoot%\System32\tar.exe" -xf download\%ZIP% -C engine --exclude "tools" --exclude "tools/*" --exclude "audiocpp_cli.exe" --exclude "audiocpp_gguf.exe" || (echo The engine could not be unzipped. Close the program and run this again.& exit /b 1)

:espeak
if /i not "%~1"=="voxtream3" goto model
if exist engine\espeak\libespeak-ng.dll goto model
echo eSpeak NG, 13 MB
call :get %MSI% %MSI_URL% %MSI_SHA% || exit /b 1
rem Only takes the file out of its package. Nothing is installed in Windows.
"%SystemRoot%\System32\msiexec.exe" /a "%~dp0download\%MSI%" /qn TARGETDIR="%~dp0download\espeak" || (echo eSpeak NG could not be unpacked.& exit /b 1)
if not exist engine\espeak mkdir engine\espeak
copy /y "download\espeak\eSpeak NG\libespeak-ng.dll" engine\espeak\ >nul || exit /b 1

:model
if exist %PLACE%\%MODEL% goto done
echo Voice model, %SIZE%
call :get %MODEL% %MODEL_URL% %MODEL_SHA% || exit /b 1
move /y download\%MODEL% %PLACE%\ >nul || exit /b 1

:done
echo READY
exit /b 0

:get
if not exist download\%1 (
  "%SystemRoot%\System32\curl.exe" -L --fail --retry 3 -C - -o download\%1.part %2 || (echo The download stopped. Run this again to go on from where it was.& exit /b 1)
  move /y download\%1.part download\%1 >nul
)
"%SystemRoot%\System32\certutil.exe" -hashfile download\%1 SHA256 | "%SystemRoot%\System32\findstr.exe" /i /x "%3" >nul && exit /b 0
echo download\%1 is not the expected file. Delete it and run this again.
exit /b 1
