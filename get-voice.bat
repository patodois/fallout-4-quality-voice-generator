@echo off
rem Downloads the voice engine and the voice model from their own pages, checks them, and puts each in its place.
rem To use files you already have, put them in the "download" folder first, with the same names.
setlocal
cd /d "%~dp0"
set ZIP=audio-v0.9.9-bin-windows-x64-vulkan-portable.zip
set ZIP_SHA=99e8a05111441e504b9c3df7a4f8c4a3d79abc3fd2c4ea14e50d09e11718295f
set ZIP_URL=https://github.com/0xShug0/audio.cpp/releases/download/v0.9.9/%ZIP%
set MODEL=audio8-tts-realistic-0.6b-q8_0.gguf
set MODEL_SHA=e8a2402b50341b12316f94e78afd8b69d38010c5d3ba3878d64ca8f9ea90a930
set MODEL_URL=https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF/resolve/main/%MODEL%
set PLACE=models\audio8-realistic
if not exist %PLACE%\model.ini echo This file must stay beside the "models" folder of the program.& exit /b 1
if not exist download mkdir download

if exist engine\audiocpp_server.exe goto model
echo [1/2] Voice engine, 59 MB
call :get %ZIP% %ZIP_URL% %ZIP_SHA% || exit /b 1
if not exist engine mkdir engine
"%SystemRoot%\System32\tar.exe" -xf download\%ZIP% -C engine --exclude "tools" --exclude "tools/*" --exclude "audiocpp_cli.exe" --exclude "audiocpp_gguf.exe" || exit /b 1

:model
if exist %PLACE%\%MODEL% goto done
echo [2/2] Voice model, 1.4 GB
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
