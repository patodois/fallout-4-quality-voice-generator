# For agents

This file has two parts: **using** the program without a mouse, and **changing** its code.

# Using it

Everything goes through `QualityVoiceGeneratorCli.exe`, in the same folder as the window. Results go to the normal output, one JSON object per line. Errors go to the error output, starting with `error:`.

Exit codes: `0` done, `1` it did not work, `2` the command is wrong, `3` something is not installed or not chosen.

## Installing

1. **The program.** Unzip the download anywhere, or into `<game>\Data` to have it in `Tools\QualityVoiceGenerator`. From the source: `build.bat` (see `docs/BUILDING.md`), then copy `models`, the three `get-*.bat` files and the two programs of `build` to one folder.
2. **The voice**, only for the version without it: run `get-voice.bat` in that folder. It downloads 60 MB from GitHub and 1.9 GB from Hugging Face, checks the SHA-256 of both, and ends with `READY`. Ask the person first: it is a large download. If the files are already on the PC, put them in a `download` folder beside it, with their original names, and it uses those.
   **The same model in a smaller file, only if the person wants it:** `get-voice.bat small` downloads 1.4 GB, for the model `audio8-realistic-small`.
   **The second model, only if the person wants it:** `get-voice.bat voxtream3`, in the same folder and with the program closed. It downloads 0.9 GB from Hugging Face and 13 MB from GitHub (eSpeak NG), and replaces an engine older than 0.9.10. Tell the person first that VoXtream3 is not for commercial use, and that its authors forbid making someone's speech without their consent. `get-voice-small.bat` and `get-voxtream3.bat` are the same for a double click: they wait for a key at the end.
3. **The game.** `QualityVoiceGeneratorCli.exe set --game "C:\path\to\Fallout 4"`. Not needed when the program is inside the game's `Data`, or when Windows knows where the game is.
   The window asks for it the first time. `QualityVoiceGenerator.exe --first-time` shows that screen again, as on a PC where the game was not found.
4. **Check.** `QualityVoiceGeneratorCli.exe check` answers `"ready":true` and exits with 0. If not, the error output says what is missing, and where it should be.

To remove it, delete the folder and `Documents\Quality Voice Generator`. Look inside first: the lines that were made are there.

## Commands

| Command | What it does |
|---|---|
| `check` | What is ready and what is missing, the name of the graphics card, the model and its limit |
| `set [--game <folder>] [--model <id>] [--preset <name>] [--run gpu\|cpu] [--out <folder>]` | Remembers a choice. The window uses the same ones |
| `models` | The models in the `models` folder, and which can be used |
| `characters [--find <text>]` | Who can speak. `character` is the name to use in the other commands |
| `lines --character <name> [--find <text>] [--limit <n>]` | The game's lines of that character, with their words and length |
| `original --character <name> --line <id> --out <file.wav>` | A recording of the game, as a WAV, to listen to |
| `make --character <name> --line <id> [--line <id>] --text <text> [--out <file.wav>]` | Makes a line. The first `--line` is the one the voice follows most closely |
| `batch --file <list.tsv>` | Many at once: character, line, text and output file, separated by tabs. Several lines in the second column are separated by spaces |

`make` and `batch` also take `--model`, `--preset`, `--run`, `--seed <number>` and `--replace`. Every command takes `--game`.

    QualityVoiceGeneratorCli.exe characters --find piper
    QualityVoiceGeneratorCli.exe lines --character NPCFPiper --find "sorry" --limit 10
    QualityVoiceGeneratorCli.exe make --character NPCFPiper --line 00162CF3_1 --text "Nobody was there." --out C:\work\piper.wav

- **Use `batch` for more than one line.** The model is opened only once. Measured with Audio8, following three game lines: on a Core i5-13400F, about 16 seconds to open it, then 28 for a line of 7.8. On a Radeon RX 6700 XT, about 6 to open it, then 3.5 for a line of 7.6.
- `batch` checks every row before making the first line, so a mistake costs nothing.
- **The same text, lines and seed give the same result.** For another take, change `--seed`. The default is 7.
- An existing file is never overwritten without `--replace`.
- Text over the limit is refused, not cut. Split it where a person would breathe.

## Choosing the line to follow

It decides the emotion, so it matters more than the text. `models/<id>/tips.txt` says what each model accepts. For Audio8, the recommended one:

- Search `lines` for words that go with the mood, and prefer 3 to 12 seconds. You cannot hear them: go by the words, and tell the person which ones you chose.
- **Recommended: three lines with the same mood, the one you want.** The new line follows the first most closely. Chosen by ear with Codsworth, in five moods.
- Do not raise `recordings` to four: 3 to 7 of every 24 lines repeated words.
- Do not write marks such as `[laugh]` or `(whispering)`: measured, they do nothing.
- Punctuation changes the way it is said. Write numbers the way they should be heard.

With VoXtream3, give a single `--line` of 3 to 15 seconds, chosen by its mood. It refuses a second one.

## Changing the model

`QualityVoiceGeneratorCli.exe set --model <id>`, with an `id` of `models`: `audio8-realistic`, `audio8-realistic-small` or `voxtream3`. `make` and `batch` take `--model` for one time only. `--preset <name>` chooses a ready-made set of choices, such as `"Free pace"` of VoXtream3, the one with the fewest wrong words; the command `models` lists the presets of each. The other settings are in the `model.ini` of each, explained in `docs/MODELS.md`. To add one, follow `docs/MODELS.md`: a folder, a `model.ini`, and a limit that was **measured**, never copied from the page of the model.

## Do not

- Do not publish, upload or send lines or recordings anywhere unless the person asks for it.
- Do not make lines that pass for a real person, or that are sexual or hateful.
- When you write the page of a mod that uses these lines, say that they were made with AI.

# Changing it

## Where things are

| Path | What it holds |
|---|---|
| `src/game.h` | Reading the game: archives, string tables, plugins, voices and their lines |
| `src/inflate.h` | Opening what is compressed (zlib) |
| `src/xwm.h`, `sound.h` | Decoding the game's sound; WAV files, volume and pauses |
| `src/engine.h` | The models, the graphics card, and the voice engine while it is open |
| `src/maker.h` | What the window and the commands share: settings, folders, limits, and making a line from start to end |
| `src/text.h` | Text, JSON and `key = value` files |
| `src/window.cpp` | The window |
| `src/cli.cpp` | The commands |
| `src/tests.cpp` | The tests, with a tiny made-up game and made-up models |
| `models/<id>/` | One voice model each: `model.ini` and `tips.txt` |
| `get-voice.bat`, `get-voice-small.bat`, `get-voxtream3.bat` | Download and check the engine and each model |
| `build.py` | Makes the two downloads |

## Rules

1. **The game is only read.** Nothing is ever written in its folder.
2. **No internet.** The programs talk only to `127.0.0.1`. Whatever downloads is a separate script, which the person runs.
3. **Nothing of the game in the repository**: no recordings, no text of its lines beyond an example or two, no voices, no models.
4. **What the window can do, the commands can do**, and with the same code: it goes in `maker.h`.
5. **A limit is a measured number.** Say in `model.ini` how it was found.
6. **No new libraries.** Windows and the C++ standard library are enough.
7. Everything is in English: names, comments, messages and guides.
8. Run `build.bat` before committing. It has to end with `TESTS OK` and `BUILD OK`, without warnings.
