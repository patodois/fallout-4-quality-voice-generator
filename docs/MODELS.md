# Voice models

The program runs any voice model that [audio.cpp](https://github.com/0xShug0/audio.cpp) runs and that can copy a voice from a recording. Each one is a folder inside `models`. Once the folder is there, changing models is one choice in **Setup**, or `QualityVoiceGeneratorCli.exe set --model <folder name>`.

## Settings

Each model has its own `model.ini`. In the program: **Setup**, **Models folder**, the folder of the model, `model.ini`. Change it in Notepad, save, and open the program again.

| Setting | Audio8 | VoXtream3 | What it does |
|---|---|---|---|
| `temperature` | 1.8 | 0.9 | How much each take varies. Higher acts more, and makes more mistakes |
| `top_p` | 0.95 | not set | How many options it considers. Close to 1, `temperature` works in full |
| `pauses` | 35 | 100 | How much of each long silence stays, in percent |
| `recordings` | 3 | 1 | How many game lines it follows. Do not go over 3 with Audio8, or over 1 with VoXtream3 |
| `limit` | 220 | 400 | The longest text. Past it, words get lost |
| `request.speaking_rate` | does not have it | 4 | Syllables per second, from 2 to 6. 0 lets the model choose |
| `request.guidance_scale` | does not have it | 2 | How strictly it follows the text and the voice together. It only works with `request.speaking_rate` at 0: with a set pace, the engine chooses this one by itself |
| `request.acoustic_guidance_scale` | does not have it | 3 | The same, only for the sound of the voice |
| `request.mog_guidance_scale` | does not have it | 3 | The same, only for the finest details of the sound |

What we measured with VoXtream3, one change at a time from the **Free pace** preset, in the voices of Nick, Piper and Codsworth:

| Change | Lines with a wrong word, of 9 |
|---|---|
| Nothing changed (`speaking_rate` 0) | 0 |
| `temperature` 0.6 | 0 |
| `temperature` 1.2 | 2 |
| `guidance_scale` 3 | 0 |
| `acoustic_guidance_scale` 3 | 1 |
| `mog_guidance_scale` 3 | 0 |
| `speaking_rate` 4 | 2 |

## Presets

A preset is a ready-made set of choices. Choose it in **Setup**, below the voice model, or with `QualityVoiceGeneratorCli.exe set --preset "Free pace"`. The program remembers one for each model.

| VoXtream3 | `speaking_rate` | `acoustic_guidance_scale` | `mog_guidance_scale` | What you get |
|---|---|---|---|---|
| **Standard** | 4 | 3 | 3 | Our favorite by ear: a steady pace, and closer to the game line |
| **Free pace** | 0 | 2 | 2 | The model chooses the pace. The authors' own values, and the fewest wrong words |
| **Steady pace** | 4 | 2 | 2 | Only the steady pace |
| **Stronger voice** | 4 | 3 | 2 | Closer to the sound of the voice |
| **Finer detail** | 4 | 2 | 3 | Closer in the finest details of the sound |
| **Quicker** | 5 | 3 | 3 | Less time for each line |
| **Slower** | 3 | 3 | 3 | More time for each line |

| Measured with Nick, Piper and Codsworth, 220 and 400 characters | Lines with a wrong word, of 12 |
|---|---|
| **Standard** | 1 |
| **Free pace** | 0 |

Audio8 has only **Standard**. To make one of your own, in the `model.ini` of any model:

    preset.1 = Calmer | temperature = 1.2, pauses = 50

The name, a bar, and what changes, with commas between. Up to nine, from `preset.1` to `preset.9`. They can change `temperature`, `top_p`, `pauses` and the `request.` keys.

## The recommended one: Audio8

| | |
|---|---|
| Folder | `models/audio8-realistic` |
| Model | [Audio8 TTS Realistic 0.6B](https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF), by [Edge0](https://huggingface.co/Edge0/Audio8-TTS-Realistic-0.6b) |
| File | [`audio8-tts-realistic-0.6b-bf16.gguf`](https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF/blob/main/audio8-tts-realistic-0.6b-bf16.gguf), 1.9 GB |
| SHA-256 | `77b1025faec0ef371d2c332f25bf1df5fae9f5c51f3b342f99cdf197e71a1394` |
| License | Apache 2.0 |

### The smaller file

| | |
|---|---|
| Folder | `models/audio8-realistic-small` |
| File | [`audio8-tts-realistic-0.6b-q8_0.gguf`](https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF/blob/main/audio8-tts-realistic-0.6b-q8_0.gguf), 1.4 GB: the same model, compressed to 8 bits |
| SHA-256 | `e8a2402b50341b12316f94e78afd8b69d38010c5d3ba3878d64ca8f9ea90a930` |
| How to get it | `get-voice-small.bat` |

Measured with Nick, Piper and Codsworth on a Radeon RX 6700 XT, six texts of 101 to 219 characters:

| | Audio8 | The smaller file |
|---|---|---|
| Lines with every word right, of 36 | 28 | 24 |
| Time for each second of speech | 0.47 seconds | 0.40 seconds |
| Most card memory used, whole lines | 3.1 GB | 3.4 GB |
| Most card memory used, streaming | 1.8 GB | 1.3 GB |

Half of the lines with something wrong came from one text, of 217 characters, that repeats its own words: 4 of 6 with Audio8 and 6 of 6 with the smaller file. Split a text like that.

### What we measured with Audio8

- **Text:** up to 220 characters it says everything, unless the text repeats itself. At 320 it swallows or repeats words. At 600 the engine closes.
- **Game lines at once:** one to three. With five the engine runs out of memory.
- **Emotion:** it comes from the game lines. Three with the same mood were our favorite by ear. Written marks such as `[laugh]` or `(whispering)` have no effect beyond chance, and the authors do not document any.
- **Temperature:** 1.8 with `top_p` 0.95 acts more than the defaults of the engine (0.8 and 0.8).
- **Pauses:** it stops for longer than the actors do, so the program keeps only 35% of each long silence.
- **Language:** it was only tested in English. The authors list others.

## The second one: VoXtream3

| | |
|---|---|
| Folder | `models/voxtream3` |
| Model | [VoXtream3](https://huggingface.co/herimor/voxtream3), by Nikita Torgashov, Gustav Eje Henter and Gabriel Skantze |
| File | [`voxtream3-q8_0.gguf`](https://huggingface.co/audio-cpp/audio.cpp-gguf/blob/main/VoXtream3-GGUF/voxtream3-q8_0.gguf), 0.9 GB |
| SHA-256 | `573e7cbc0d1820256a3ae36313ca15669745500113a6bfcd737bcfcb2aaaaaaf` |
| License | [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/): **not for commercial use**. Its authors also forbid making someone's speech without their consent |

What we measured with it:

- **Text:** of 12 texts of 220 to 400 characters, one lost a small word. At 450 words began to get lost, and at 600 the engine closed.
- **Game lines at once:** one. Its authors ask for 3 to 15 seconds.
- **Language:** it was only tested in English here. The authors list 80.
- **Radeon cards:** without `GGML_VK_DISABLE_F16=1`, one refused 8 of 24 recordings. `model.ini` already sets it.

### Installing VoXtream3 by hand

`get-voxtream3.bat` does all of this. By hand:

| Step | What to do |
|---|---|
| **1. Engine** | It has to be [audio.cpp 0.9.10](https://github.com/0xShug0/audio.cpp/releases/tag/v0.9.10-preview) or newer, `audio-v0.9.10-preview-bin-windows-x64-vulkan-portable.zip`. Unzip it into `engine`, over the old one |
| **2. eSpeak NG** | Install `espeak-ng.msi` from [its page](https://github.com/espeak-ng/espeak-ng/releases/tag/1.52.0). Copy `libespeak-ng.dll` from `C:\Program Files\eSpeak NG` to a new folder `engine\espeak`. Then you can uninstall it |
| **3. Model** | Put [`voxtream3-q8_0.gguf`](https://huggingface.co/audio-cpp/audio.cpp-gguf/blob/main/VoXtream3-GGUF/voxtream3-q8_0.gguf) in `models\voxtream3` |
| **4. Program** | Press **Look again** in **Setup**, and choose **VoXtream3** |

eSpeak NG is free software (GPL-3.0). Its code is on [the same page](https://github.com/espeak-ng/espeak-ng/tree/1.52.0).

## Adding a model

1. **Choose one.** The [model list of audio.cpp](https://github.com/0xShug0/audio.cpp/tree/v0.9.10-preview/docs/models) says which can clone a voice, and [this page](https://huggingface.co/audio-cpp) has the files already converted. Read the license: some forbid sharing or selling what they make.
2. **Make a folder** inside `models`, with a short name and no spaces, such as `models/my-model`.
3. **Put the `.gguf` file in it.**
4. **Write `model.ini`** beside it, starting from this:

       name = My Model
       note = One short sentence about it.
       page = https://huggingface.co/...
       file = my-model-q8_0.gguf
       family = kitten_tts2
       limit = 150
       recordings = 1

5. Press **Look again** in Setup, and choose it in the list.
6. **Measure the limit**, below, and write what you found in `limit`.
7. If it takes marks for laughs or whispers, or anything else worth knowing, write it in a `tips.txt` beside it. The **Tips** tab shows that text.

### What goes in model.ini

| Key | If left out | What it is |
|---|---|---|
| `file` | required | The name of the model file, in the same folder |
| `family` | required | What audio.cpp calls this kind of model: the name of its file in `engine/model_specs`, without `.json` |
| `name`, `note`, `page` | the folder's name | What Setup shows. `page` has to begin with `https://` |
| `limit` | 200 | The longest text, in characters. The program does not accept more |
| `recordings` | 1 | How many game lines it can follow at once, up to 5. Above 1, the model has to accept `multi_reference_cond` |
| `shortest`, `longest` | 0.8 and 15 | How long each game line may be, in seconds |
| `temperature`, `top_p` | the engine's own | How much it varies |
| `pauses` | 100 | How much of each long silence stays, in percent |
| `size` | not checked | The size of the file in bytes, to notice a download that stopped halfway |
| `also` | none | Another name the same file may have in the voice folder of the *Full AI Companions* mod. Needs `size` |
| `options` | none | Anything else for the command line of the engine, as its own page describes |
| `request.` and a name | none | Any option the model takes in each request, such as `request.speaking_rate = 4`. The names are in its file of `engine/model_specs` |
| `preset.1` to `preset.9` | none | What the **Preset** list offers after **Standard**: [how to write one](#presets) |
| `transcript` | yes | `no` for a model that does not accept the words of the game line |
| `needs` | none | Another file it cannot do without, inside `engine`. Its folder goes in the engine's `PATH` |
| `environment` | none | One `NAME=VALUE` for the engine alone |

### Measuring the limit

The number in the page of a model is rarely the one that works. To find it:

1. Write a text of 100 characters, and others of 150, 200, 250 and 300, with different words, no names and no numbers.
2. Set `limit = 2000` for now, and make each one with three different `--seed` numbers and two characters.
3. Listen to each one reading along. Count a line as wrong if a word is missing, repeated or changed, or if the end is cut.
4. `limit` is the longest size with nothing wrong in any of them.

Do the same for `recordings`, if the model takes more than one.

If the program says that the engine is older than the model, `engine/model_specs` has no file for its `family`: get a newer engine.

If it says that the engine closed while opening the model, `family` is wrong or the file is damaged.

## Streaming

This program always asks for the whole line. To use the same engine and Audio8 with streaming in a project of your own:

| Where | What |
|---|---|
| Starting `audiocpp_server.exe` | `--mode streaming --session-option audio8_tts.incremental_streaming=true`, instead of `--mode offline` |
| In the request to `/v1/audio/speech` | `"response_format":"pcm","stream_format":"audio"`, instead of `"response_format":"wav"` |
| What comes back | Raw sound with no header: mono, 16 bits, 44,100 Hz, in pieces of about half a second |

On a processor the line is made slower than it is spoken, so playing from the first piece leaves gaps. Hold the start until what is left can be made in time. The numbers are in the [README](../README.md#streaming-near-real-time-voices-inside-a-mod).

With VoXtream3:

| Where | What |
|---|---|
| Starting `audiocpp_server.exe` | `--mode streaming`, with `GGML_VK_DISABLE_F16=1` and the eSpeak NG folder in `PATH` |
| In the request | The same as above |
| What comes back | The same, at 24,000 Hz |
| First sound, on a Radeon RX 6700 XT | 0.13 seconds, against 0.3 with Audio8. The first line that follows new recordings takes about 1 second with either |
