# Building

You need Windows and the Visual Studio 2022 Build Tools with C++. No library is downloaded.

In a *x64 Native Tools Command Prompt for VS 2022*:

    build.bat            everything, tests included
    build.bat window     only QualityVoiceGenerator.exe
    build.bat cli        only QualityVoiceGeneratorCli.exe
    build.bat tests      only the tests, which need neither the game nor a model

The programs come out in `build`. To try them there, copy `models` beside them, and run `get-voice.bat` from the folder where they are.

## The downloads

A release is two files, and a person installs only one of them. It takes Python 3.11 or newer:

    python build.py "Quality Voice Generator (no voice).zip"
    python build.py "Quality Voice Generator (with voice).zip" <engine folder> <model.gguf>

The engine folder is the unzipped [audio.cpp 0.9.10](https://github.com/0xShug0/audio.cpp/releases/tag/v0.9.10-preview), `audio-v0.9.10-preview-bin-windows-x64-vulkan-portable.zip`. The model is `audio8-tts-realistic-0.6b-bf16.gguf`. The smaller Audio8 is not packed, to keep one download of each kind. VoXtream3 is never packed: its license is not a free one, so each person downloads it. The script refuses another version or another model, because the notices in `voice/THIRD-PARTY-NOTICES.txt` are for these.
