# Quality Voice Generator

![Quality Voice Generator](docs/cover.jpg)

**Make new lines for your mod in the voice of a Fallout 4 character.**

Pick a character, pick a line of the game with the mood you want, write what they should say, and press **Make line**. The new line comes out as a WAV file, ready for your mod.

It reads the voices straight from the game you have installed. You only point it to the game folder. Nothing is unpacked, nothing in the game is changed, and nothing leaves your PC.

> **Still in development.** There is no public download yet.

![The window](docs/window.png)

## What you need

- Windows 10 or 11, 64 bits
- Fallout 4 for PC, with its English voices. The DLCs are read too. Tested with version 1.10.163
- 1.5 GB of free space, for the voice engine and the voice model
- A graphics card with Vulkan makes it quicker. It also runs on the processor alone, three to five times the length of the line on a Core i5-13400F

## Installing

There are two downloads, and you need only one:

- **With voice** (about 1.5 GB): everything is inside.
- **Without voice** (under 1 MB): run `get-voice.bat` once, from the program's folder. It downloads the engine and the model from their own pages and checks both. If you have the *Full AI Companions* mod with its voice, not even that: the program finds the files there.

Install it with your mod manager and start it from there, as you do with BodySlide. The program is in `Data\Tools\QualityVoiceGenerator\QualityVoiceGenerator.exe`. You can also unzip it anywhere and open it: it does not need to be inside the game.

The first time, open **Setup** and choose the folder of Fallout 4, if the program has not found it already.

## Making a line

1. **Who speaks.** Type a name, such as *Piper*. Voices shared by many people, such as *Female Boston*, are in the list too.
2. **A game line with the right mood.** Search for a word, click a line, and press **Hear the original**. Hold Ctrl and click up to two more for a closer voice.
3. **What they say.** Write the new line. The counter shows the limit of the model: **220 characters**, the longest that came out whole in our tests. Split longer text in two.
4. Choose your graphics card or the processor beside the button, and press **Make line**.

The files go to `Documents\Quality Voice Generator`, one folder per character. You can change that in **Setup**.

## How to get the emotion you want

The **Tips** tab shows this for the model you are using. For the one that comes with the program:

- **The mood comes from the game line, not from the text.** A sad line makes a sad line, a shout makes a shout.
- **Up to three lines of the same mood** bring the voice closer. The first one you click leads.
- **3 to 12 seconds, with a single mood,** is the best kind of line to follow.
- **Marks such as `[laugh]`, `[whisper]` or `(angry)` do nothing useful.** We measured ten of them with two characters: they are not read aloud, and they change the voice no more than a nonsense `[banana]` does. For a whisper, follow a whispered line.
- **Punctuation is acted.** "You came back?" rises at the end, and "You came back." falls.
- **Not quite right? Press the button again.** Each time comes out a little different.
- **It was only tested in English.** The authors of the model list other languages too.

## Using another voice model

Open **Setup** and choose it in the list. That is all.

For a model to be in the list, it needs a folder of its own inside `models`, with two files: the model, and a short text file that says what it is and how much text it takes. [How to add a model](docs/MODELS.md) explains it step by step.

## Using the line in your mod

The WAV is mono, 16 bits, 44,100 Hz, the format the Creation Kit works with. Save it with the name and in the folder that the Creation Kit gives to your line, `Data\Sound\Voice\<your plugin>\<voice type>\<number>_1.wav`, and make the lip movement and the `.fuz` there, as with any recording.

## Before you share

These voices belong to the actors who recorded them and to the owner of the game. Having the program gives you no right over them.

- **Say that your lines were made with AI.** [Nexus Mods asks for it](https://help.nexusmods.com/article/180-ai-policy-changes-2026) on the page of the mod.
- **Follow the rules of the site.** A page can be taken down if an actor or the owner of a voice complains.
- **Never use a voice to make it seem that a real person said something.** No insults, no politics, nothing sexual, no fake statements.

No recording comes with this program, and it never sends any.

## Questions

**Does it need the internet?** No. The program talks only to the voice engine on your own PC. Only `get-voice.bat` downloads anything, and only when you run it.

**Does it change my game or my saves?** No. It opens the game's files for reading and nothing else.

**A character is missing.** The list shows who has recorded lines in the official files of the game. Voices from other mods are not read.

**It says the graphics card may be out of memory.** Close the game, or choose CPU.

**My antivirus complained.** The program is new and not signed, which some antiviruses dislike. All of its code is here, and you can [build it yourself](docs/BUILDING.md).

---

## For agents and scripts

`QualityVoiceGeneratorCli.exe` does everything the window does, answers in JSON and can make many lines at once. [AGENTS.md](AGENTS.md) has the installation without a mouse, the commands, and a map of the code.

    QualityVoiceGeneratorCli.exe check
    QualityVoiceGeneratorCli.exe lines --character Piper --find "sorry" --limit 5
    QualityVoiceGeneratorCli.exe make --character Piper --line 00162CF3_1 --text "I walked into that vault, and nobody was there."

## How it works

The program reads the lines from the `.esm` files, their words from the string tables and the recordings from the `.ba2` archives, and decodes them in memory. The chosen recordings and their exact words go to [audio.cpp](https://github.com/0xShug0/audio.cpp), which runs the model on your PC and closes with the program. The result has its volume leveled and its pauses trimmed. It is written in C++ with only what comes with Windows. [Building](docs/BUILDING.md).

## Credits and license

- Voice model: [Audio8 TTS Realistic 0.6B](https://huggingface.co/Edge0/Audio8-TTS-Realistic-0.6b), by Edge0, Apache 2.0. [The converted file](https://huggingface.co/audio-cpp/Audio8-TTS-Realistic-0.6b-GGUF) is by the audio.cpp project.
- Voice engine: [audio.cpp](https://github.com/0xShug0/audio.cpp) 0.9.9, by ShugoAI, Apache 2.0.
- The drawing of the cover was made with AI.
- This program: [GPL-3.0](LICENSE).

Not made or approved by Bethesda. Fallout is a trademark of its owner.
