# Makes the download: inside the Tools folder of Data.
# usage: python build.py <output.zip> [<engine folder> <model.gguf>]
#   engine folder: audio.cpp 0.9.10-preview for Windows, vulkan. model: audio8-tts-realistic-0.6b-bf16.gguf. Without them, it is the version with no voice files.
import hashlib, pathlib, subprocess, sys, zipfile

APPROVED = "77b1025faec0ef371d2c332f25bf1df5fae9f5c51f3b342f99cdf197e71a1394"
VERSION = "0.9.10-preview"
INSIDE = "Tools/QualityVoiceGenerator/"

if len(sys.argv) not in (2, 4):
    raise SystemExit("usage: python build.py <output.zip> [<engine folder> <model.gguf>]")
here = pathlib.Path(__file__).resolve().parent
out = pathlib.Path(sys.argv[1])
files = {here / "build" / n: n for n in ("QualityVoiceGenerator.exe", "QualityVoiceGeneratorCli.exe")}
for n in ("README.md", "AGENTS.md", "LICENSE", "get-voice.bat", "get-voice-small.bat", "get-voxtream3.bat", "docs/MODELS.md", "docs/cover.jpg", "docs/window.png", "docs/first-time.png", "models/audio8-realistic/model.ini", "models/audio8-realistic/tips.txt", "models/audio8-realistic-small/model.ini", "models/audio8-realistic-small/tips.txt", "models/voxtream3/model.ini", "models/voxtream3/tips.txt"):
    files[here / n] = n
if len(sys.argv) == 4:
    engine, model = map(pathlib.Path, sys.argv[2:])
    with open(model, "rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != APPROVED:
            raise SystemExit("this is not the approved voice model: see docs/MODELS.md")
    said = subprocess.run([engine / "audiocpp_server.exe", "--version"], capture_output=True, text=True).stdout.split("\n")[0].strip()
    if said != f"audio.cpp {VERSION}":
        raise SystemExit(f"the notices are for audio.cpp {VERSION}, and this one says: {said!r}")
    for f in (engine / "audiocpp_server.exe", engine / "LICENSE", *sorted(engine.glob("*.dll")), *sorted((engine / "model_specs").glob("*.json"))):
        files[f] = "engine/" + f.relative_to(engine).as_posix()
    files[here / "voice" / "THIRD-PARTY-NOTICES.txt"] = "engine/THIRD-PARTY-NOTICES.txt"
    files[model] = "models/audio8-realistic/audio8-tts-realistic-0.6b-bf16.gguf"
for f in files:
    if not f.exists():
        raise SystemExit(f"missing: {f}")
if out.exists():
    raise SystemExit(f"already exists: {out}")
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    for f, n in files.items():
        z.write(f, INSIDE + n, zipfile.ZIP_STORED if f.suffix == ".gguf" else None)  # the model is already as small as it gets
print("done:", out, f"{out.stat().st_size / 1e6:.1f} MB")
