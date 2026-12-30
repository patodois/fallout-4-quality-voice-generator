# Quality Voice Generator for Fallout 4

![Quality Voice Generator](docs/cover.jpg)

**A tool for people who make mods: it creates new lines in the voice of a Fallout 4 character.**

Pick a character, pick a line of the game with the mood you want, write what they should say, and press **Make line**. The new line comes out as a WAV file, ready for your mod.

It reads the voices straight from the game you have installed. You only point it to the game folder. Nothing is unpacked, nothing in the game is changed, and nothing leaves your PC.

[![Watch the video on YouTube](docs/video.jpg)](https://www.youtube.com/watch?v=eSuQaTBkoWs)

## Download

| | Size | For whom |
|---|---|---|
| **[Full version](https://github.com/patodois/fallout-4-quality-voice-generator/releases/latest/download/QualityVoiceGenerator-Full.zip)** | 1.9 GB | Almost everyone. Everything is inside: unzip it and open the program |
| **[Just the tool](https://github.com/patodois/fallout-4-quality-voice-generator/releases/latest/download/QualityVoiceGenerator-JustTheTool.zip)** | 1 MB | If you want to [download the voice yourself](#installing) |

You need only one. It is also [on Nexus Mods](https://www.nexusmods.com/fallout4/mods/113488). All versions are in [Releases](https://github.com/patodois/fallout-4-quality-voice-generator/releases).

![The window](docs/window.png)

## The two voice models

| | **Audio8** | **VoXtream3** |
|---|---|---|
| **For whom** | Almost everyone: it is the recommended one | Long lines, many lines, or a weak graphics card |
| **Emotion** | More: its voice moves more | Less |
| **Game lines it follows** | Up to 3 | 1 |
| **Longest text** | 220 characters | 400 characters |
| **7 seconds of speech, on a Radeon RX 6700 XT** | About 3 seconds | **1.3 seconds** |
| **Size** | 1.9 GB, or [1.4 GB in the smaller file](#the-smaller-audio8) | 0.9 GB |
| **Commercial use** | Allowed | **Not allowed** |
| **How to get it** | It comes in the full version | [One more download](#adding-voxtream3) |

## What you need

| | |
|---|---|
| **Windows** | 10 or 11, 64 bits |
| **Fallout 4** | For PC, with its English voices. The DLCs are read too. Tested with version 1.10.163 |
| **Free space** | 2 GB, for the voice engine and the recommended voice model. VoXtream3 takes 0.9 GB more, and the smaller Audio8 1.4 GB |
| **Graphics card** | Optional. Any with Vulkan makes it quicker. Without one it runs on the processor |

### How long a line takes

Times we measured with Audio8, in this program. Each line is made whole, without streaming:

| Runs on | Length of the new line | Time to make it |
|---|---|---|
| Radeon RX 6700 XT | 6.0 seconds | **2.5 seconds** |
| Radeon RX 6700 XT | 7.6 seconds | **3.5 seconds** |
| Radeon RX 6700 XT | 10.9 seconds | **5.0 seconds** |
| Radeon RX 6700 XT | 14.9 seconds | **6.5 seconds** |
| Core i5-13400F | 7.8 seconds | **28 seconds**, or 21 with [the smaller file](#the-smaller-audio8) |

The first line also opens the model: about 6 seconds more on the card, 16 on the processor.

And with VoXtream3, in this program:

| Runs on | Length of the new line | Time to make it |
|---|---|---|
| Radeon RX 6700 XT | 6.2 seconds | **1.1 seconds** |
| Radeon RX 6700 XT | 7.4 seconds | **1.4 seconds** |
| Core i5-13400F | 7.7 seconds | **16 seconds** |

### Streaming: near real-time voices inside a mod

The same model and engine can also run live, inside a game. With streaming, a character starts to speak **while the rest of the line is still being made**, so a mod can have voices for words that nobody recorded or wrote beforehand, such as the answers of an AI.

| | |
|---|---|
| **On a graphics card** | The first sound comes in **0.3 seconds** on a Radeon RX 6700 XT, and 7.8 seconds of speech are done in 3.0. The first line that follows new recordings takes 1.0 to start |
| **Card memory** | 1.8 GB, or 1.3 GB with the smaller file |
| **On a processor** | The first sound comes in **1.8 seconds** on a Core i5-13400F, instead of 6.6 to 9.0, with the smaller file |
| **Already built** | Two projects of ours do it: *AI Companion Framework*, for any game, and *Full AI Companions*, for Fallout 4. Their code will be open too |
| **In this program** | Not used. It makes files, so it waits for the whole line |

Processor, following one game line, with the smaller file:

| Length of the line | Without streaming | With streaming: first sound | With streaming: finished |
|---|---|---|---|
| 2.7 seconds | 6.6 seconds | **1.8 seconds** | 7.2 seconds |
| 3.7 seconds | 9.0 seconds | **1.8 seconds** | 9.8 seconds |

[How to turn streaming on](docs/MODELS.md#streaming).

## Installing

There are [two downloads](#download), and you need only one:

| Download | Size | What to do |
|---|---|---|
| **Full version** (on Nexus: *Full tool with voice model*) | 1.9 GB | Nothing else: everything is inside |
| **Just the tool** | 1 MB | Download the engine and the model yourself, as below |

For *Just the tool*:

| Download | Where to put it |
|---|---|
| **Engine:** `audio-v0.9.10-preview-bin-windows-x64-vulkan-portable.zip` (60 MB), from [audio.cpp 0.9.10](https://github.com/0xShug0/audio.cpp/releases/tag/v0.9.10-preview) | Unzip everything into a folder called `engine`, beside the program |
| **Model:** [`audio8-tts-realistic-0.6b-bf16.gguf`](https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF/blob/main/audio8-tts-realistic-0.6b-bf16.gguf) (1.9 GB) | `models\audio8-realistic` |

Prefer not to do it by hand? `get-voice.bat`, in the program's folder, does both steps and checks the files.

With either download:

1. Install it with your mod manager and start it from there, or unzip it anywhere and open `QualityVoiceGenerator.exe`, inside `Tools\QualityVoiceGenerator`.
2. Press **Choose folder** and pick the folder that has `Fallout4.exe` inside. Often the program has already found it.
3. When it says how many voices it found, press **Start**.

The program is new and not signed, so Windows may say that it does not know it. If you got it from this page or from Nexus Mods, press **More info**, then **Run anyway**.

![The first screen](docs/first-time.png)

### The smaller Audio8

The same model in a smaller file, for whoever has little space or a slow connection.

| Step | What to do |
|---|---|
| **1** | Close the program |
| **2** | Open `get-voice-small.bat`, in the program's folder. It downloads 1.4 GB, checks it, and ends with `READY` |
| **3** | Open the program and choose **Audio8 TTS Realistic 0.6B, smaller** in **Setup** |

| Measured on a Radeon RX 6700 XT | Audio8 | The smaller one |
|---|---|---|
| **Lines with every word right, of 36** | **28** | 24 |
| **Time for each second of speech** | 0.47 seconds | **0.40 seconds** |
| **Most card memory used** | 3.1 GB | 3.4 GB |

Do you have the file of version 1.1.1 or older? It is this one. The program finds it in the old folder, and goes on using it until you download the larger one.

### Adding VoXtream3

It works with either download.

| Step | What to do |
|---|---|
| **1** | Close the program |
| **2** | Open `get-voxtream3.bat`, in the program's folder. It downloads what is missing, checks it, and ends with `READY` |
| **3** | Open the program and choose **VoXtream3** in **Setup** |

| What it downloads | Size | From |
|---|---|---|
| The model | 0.9 GB | [Hugging Face](https://huggingface.co/audio-cpp/audio.cpp-gguf/tree/main/VoXtream3-GGUF) |
| eSpeak NG, which turns text into sounds for it | 13 MB | [Its own page](https://github.com/espeak-ng/espeak-ng/releases/tag/1.52.0) |
| The engine, only if yours is older | 60 MB | [audio.cpp](https://github.com/0xShug0/audio.cpp/releases/tag/v0.9.10-preview) |

| Its license | |
|---|---|
| **Not for commercial use** | It is [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). If your mod earns money in any way, use Audio8 |
| **Not without consent** | Its authors forbid making someone's speech without their consent. This program did not ask the actors of the game: that is up to you |

Prefer to do it by hand? [Here is how](docs/MODELS.md#installing-voxtream3-by-hand).

## Making a line

| Step | What to do |
|---|---|
| **1. Who speaks** | Type a name, such as *Piper* |
| **2. The game lines to follow** | Search for a word, click a line and press **Hear the original**. Ctrl+click adds up to two more, and they stay while you search for the next one. [Which ones to pick](#how-to-get-the-emotion-you-want) |
| **3. What they say** | Write the new line, up to **220 characters** with Audio8, or 400 with VoXtream3 |
| **Make line** | Choose your graphics card or the processor beside the button, and press it |

The files go to `Documents\Quality Voice Generator`, one folder per character.

## How to get the emotion you want

**With Audio8, we recommend three game lines with the same mood: the one you want.** VoXtream3 follows only one: choose it by its mood.

| Click | Which line | What it does |
|---|---|---|
| **1st** | The one that sounds most like what you want | The new line follows it most closely |
| **2nd**, with Ctrl | Another with that same mood | Makes the mood stronger |
| **3rd**, with Ctrl | One more with that mood | The same |

We chose this by ear, with Codsworth, in five moods. In 18 new lines, with him, Piper and Nick, one had a wrong word. With four game lines at once the voice repeated words, so the program takes three.

| You want | Do this |
|---|---|
| A sad, angry or happy line | Follow three game lines with that mood. It comes from them, not from the text |
| A whisper, a shout or a laugh | Follow only a line that whispers, shouts or laughs |
| A voice closer to the character | Put the line that sounds most like them first: it is the one the voice follows most |
| A clean result | Follow lines of 3 to 12 seconds, with a single mood |
| A question that sounds like one | Use punctuation: "You came back?" rises at the end, "You came back." falls |
| Another take | Press the button again. Each time comes out a little different |

| What does not work | Why |
|---|---|
| Marks such as `[laugh]`, `[whisper]` or `(angry)` | We measured ten of them: they change the voice no more than a nonsense `[banana]` |
| More text than the limit | Words get lost. Split the text in two |
| Long text that repeats itself, such as "If you hear three... If you hear two..." | Words get lost even under the limit. Split it too |
| Other languages | It was only tested in English |

The **Tips** tab shows this inside the program, for the model you are using.

## Using another voice model

| You want | Do this |
|---|---|
| To change models | Choose it in **Setup** |
| Another pace, or fewer wrong words, with VoXtream3 | Choose it in **Preset**, just below: [what each one does](docs/MODELS.md#presets) |
| To change how much each take varies, and more | [What each setting does](docs/MODELS.md#settings) |
| To add a model of your own | [How to add one](docs/MODELS.md#adding-a-model) |

## Before you share

These voices belong to the actors who recorded them and to the owner of the game. Having the program gives you no right over them.

| | |
|---|---|
| **Do** | Say that your lines were made with AI. [Nexus Mods asks for it](https://help.nexusmods.com/article/180-ai-policy-changes-2026) |
| **Do** | Follow the rules of the site. A page can be taken down if an actor or the owner of a voice complains |
| **Never** | Make it seem that a real person said something. No insults, no politics, nothing sexual, no fake statements |

## Questions

| | |
|---|---|
| **Which voices does it find?** | Every voice that speaks in the game and its official add-ons: 617 voices and more than 143,000 lines with all the DLCs |
| **What is left out?** | What has no words to copy, such as barks and beeps, very short lines such as a lone "Damn!", and voices from other mods |
| **Does it need the internet?** | No. Only the files that begin with `get-` download anything, and only when you run them |
| **Does it change my game or my saves?** | No. It only reads the game's files |
| **The graphics card ran out of memory** | Close the game, or choose CPU |
| **My antivirus complained** | The program is new and not signed. All of its code is here, and you can [build it yourself](docs/BUILDING.md) |

---

## Using the line in your mod

| | |
|---|---|
| **Format** | WAV, mono, 16 bits, 44,100 Hz, which the Creation Kit works with |
| **Where it goes** | `Data\Sound\Voice\<your plugin>\<voice type>\<number>_1.wav`, the name the Creation Kit gives to your line |
| **Lip movement** | Make it, and the `.fuz`, in the Creation Kit, as with any recording |

## For agents and scripts

`QualityVoiceGeneratorCli.exe` does everything the window does, answers in JSON and can make many lines at once. [AGENTS.md](AGENTS.md) has the installation without a mouse, the commands, and a map of the code.

    QualityVoiceGeneratorCli.exe check
    QualityVoiceGeneratorCli.exe lines --character Piper --find "sorry" --limit 5
    QualityVoiceGeneratorCli.exe make --character Piper --line 00162CF3_1 --text "I walked into that vault, and nobody was there."

## How it works

The program reads the lines from the `.esm` files, their words from the string tables and the recordings from the `.ba2` archives, and decodes them in memory. The chosen recordings and their exact words go to [audio.cpp](https://github.com/0xShug0/audio.cpp), which runs the model on your PC and closes with the program. The result has its volume leveled and its pauses trimmed. It is written in C++ with only what comes with Windows. [Building](docs/BUILDING.md).

## Credits and license

| | By | License |
|---|---|---|
| [Audio8 TTS Realistic 0.6B](https://huggingface.co/Edge0/Audio8-TTS-Realistic-0.6b), the voice model | Edge0. [Converted](https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF) by the audio.cpp project | Apache 2.0 |
| [VoXtream3](https://huggingface.co/herimor/voxtream3), the second voice model. It does not come with the program | Nikita Torgashov, Gustav Eje Henter and Gabriel Skantze. [Converted](https://huggingface.co/audio-cpp/audio.cpp-gguf) by the audio.cpp project | [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/): not for commercial use |
| [eSpeak NG](https://github.com/espeak-ng/espeak-ng) 1.52.0, used by VoXtream3. It does not come with the program | Its contributors | GPL-3.0 |
| [audio.cpp](https://github.com/0xShug0/audio.cpp) 0.9.10, the voice engine | ShugoAI | Apache 2.0 |
| This program | patodois | [GPL-3.0](LICENSE) |

The drawing of the cover was made with AI. No recording of the game comes with this program.

Not made or approved by Bethesda. Fallout is a trademark of its owner.
