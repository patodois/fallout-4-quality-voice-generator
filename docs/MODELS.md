# Voice models

The program runs any voice model that [audio.cpp](https://github.com/0xShug0/audio.cpp) runs and that can copy a voice from a recording. Each one is a folder inside `models`. Once the folder is there, changing models is one choice in **Setup**, or `QualityVoiceGeneratorCli.exe set --model <folder name>`.

## The one that comes with it

| | |
|---|---|
| Folder | `models/audio8-realistic` |
| Model | [Audio8 TTS Realistic 0.6B](https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF), by [Edge0](https://huggingface.co/Edge0/Audio8-TTS-Realistic-0.6b) |
| File | [`audio8-tts-realistic-0.6b-q8_0.gguf`](https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF/blob/main/audio8-tts-realistic-0.6b-q8_0.gguf), 1.4 GB |
| SHA-256 | `e8a2402b50341b12316f94e78afd8b69d38010c5d3ba3878d64ca8f9ea90a930` |
| License | Apache 2.0 |

What we measured with it:

- **Text:** up to 220 characters it says everything. At 320 it swallows or repeats words. At 600 the engine closes.
- **Game lines at once:** one to three. With five the engine runs out of memory.
- **Emotion:** it comes from the game line. Written marks such as `[laugh]` or `(whispering)` have no effect beyond chance, and the authors do not document any.
- **Temperature:** 1.8 with `top_p` 0.95 acts more than the defaults of the engine (0.8 and 0.8).
- **Pauses:** it stops for longer than the actors do, so the program keeps only 35% of each long silence.
- **Language:** it was only tested in English. The authors list others.

## Adding a model

1. **Choose one.** The [model list of audio.cpp](https://github.com/0xShug0/audio.cpp/tree/v0.9.9/docs/models) says which can clone a voice, and [this page](https://huggingface.co/audio-cpp) has the files already converted. Read the license: some forbid sharing or selling what they make.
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

### Measuring the limit

The number in the page of a model is rarely the one that works. To find it:

1. Write a text of 100 characters, and others of 150, 200, 250 and 300, with different words, no names and no numbers.
2. Set `limit = 2000` for now, and make each one with three different `--seed` numbers and two characters.
3. Listen to each one reading along. Count a line as wrong if a word is missing, repeated or changed, or if the end is cut.
4. `limit` is the longest size with nothing wrong in any of them.

Do the same for `recordings`, if the model takes more than one.

If the program says that the engine closed while opening the model, `family` is wrong or the file is damaged.

## Streaming

This program always asks for the whole line. To use the same engine and model with streaming in a project of your own:

| Where | What |
|---|---|
| Starting `audiocpp_server.exe` | `--mode streaming --session-option audio8_tts.incremental_streaming=true`, instead of `--mode offline` |
| In the request to `/v1/audio/speech` | `"response_format":"pcm","stream_format":"audio"`, instead of `"response_format":"wav"` |
| What comes back | Raw sound with no header: mono, 16 bits, 44,100 Hz, in pieces of about half a second |

On a processor the line is made slower than it is spoken, so playing from the first piece leaves gaps. Hold the start until what is left can be made in time. The numbers are in the [README](../README.md#streaming-near-real-time-voices-inside-a-mod). The [AI Companion Framework](https://github.com/patodois/ai-companion-framework) does this in `program/main.cpp`.
