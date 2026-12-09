#!/usr/bin/env python3
"""Erzeugt die Sprachansagen mit ElevenLabs und die Zuordnungstabelle voice_map.h.

Aufruf:
    ELEVENLABS_API_KEY=... python3 scripts/generate_voices.py
    python3 scripts/generate_voices.py --dry-run   # nur voice_map.h, kein API-Aufruf
    python3 scripts/generate_voices.py --force     # alle Clips neu erzeugen

Ablage auf der SD-Karte (DFPlayer-Ordnerformat):
    01/001.mp3 ...      ein Clip pro Repo
    02/001.mp3 ...      ein Clip pro Person
    03/001.mp3          Intro ("Ich bitte um eure Aufmerksamkeit.")
    03/002.mp3          Outro ("Wir wünschen viel Erfolg.")
    03/003.mp3          Allgemein ("Ein Deployment wurde gestartet.")
    mp3/0001.mp3        das Lied

Nur Python-Standardbibliothek ab Python 3.11; mit Python 3.9/3.10 zusätzlich: pip install tomli.
"""

import argparse
import json
import os
import sys
import urllib.error
import urllib.request
from pathlib import Path

try:
    import tomllib  # Python 3.11+
except ModuleNotFoundError:  # macOS bringt oft Python 3.9 mit
    try:
        import tomli as tomllib
    except ModuleNotFoundError:
        sys.exit("Python 3.11+ nötig, oder vorher: python3 -m pip install --user tomli")

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "voice" / "voices.toml"
SD_DIR = ROOT / "sd-card"
LOCK = SD_DIR / "voices.lock.json"
HEADER = ROOT / "firmware" / "deployment_buzzer" / "voice_map.h"
API_URL = "https://api.elevenlabs.io/v1/text-to-speech/{voice_id}?output_format=mp3_44100_128"

FOLDER_REPOS = 1
FOLDER_PEOPLE = 2
FOLDER_FIXED = 3
MAX_TRACKS = 255  # DFPlayer: max. 255 Dateien pro Ordner


def ascii_lower(text: str) -> str:
    """Wie String::toLowerCase() auf dem ESP32: nur A-Z wird klein."""
    return "".join(c.lower() if c.isascii() else c for c in text.strip())


def c_string(text: str) -> str:
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def build_clips(cfg):
    texts = cfg["texts"]
    clips = [
        (FOLDER_FIXED, 1, texts["intro"]),
        (FOLDER_FIXED, 2, texts["outro"]),
        (FOLDER_FIXED, 3, texts["generic"]),
    ]
    repo_map, people_map = [], []

    for track, repo in enumerate(cfg.get("repos", []), start=1):
        clips.append((FOLDER_REPOS, track, texts["repo"].format(name=repo["say"])))
        repo_map.append((ascii_lower(repo["slug"]), track))

    for track, person in enumerate(cfg.get("people", []), start=1):
        clips.append((FOLDER_PEOPLE, track, texts["person"].format(name=person["say"])))
        for key in [person["say"], *person.get("match", [])]:
            people_map.append((ascii_lower(key), track))

    for folder, track, _ in clips:
        if track > MAX_TRACKS:
            sys.exit(f"Zu viele Einträge in Ordner {folder:02d} (max. {MAX_TRACKS}).")
    return clips, repo_map, people_map


def write_header(repo_map, people_map):
    def table(name, entries):
        rows = "".join(f"  {{{c_string(k)}, {t}}},\n" for k, t in entries)
        return f"const VoiceEntry {name}[] = {{\n{rows}  {{nullptr, 0}},\n}};\n"

    HEADER.write_text(
        "#pragma once\n\n"
        "// Automatisch erzeugt von scripts/generate_voices.py aus voice/voices.toml.\n"
        "// Nicht von Hand bearbeiten.\n\n"
        "struct VoiceEntry {\n  const char* key;  // kleingeschrieben\n  int track;\n};\n\n"
        f"constexpr int VOICE_FOLDER_REPOS = {FOLDER_REPOS};\n"
        f"constexpr int VOICE_FOLDER_PEOPLE = {FOLDER_PEOPLE};\n"
        f"constexpr int VOICE_FOLDER_FIXED = {FOLDER_FIXED};\n"
        "constexpr int VOICE_INTRO = 1;    // 03/001.mp3\n"
        "constexpr int VOICE_OUTRO = 2;    // 03/002.mp3\n"
        "constexpr int VOICE_GENERIC = 3;  // 03/003.mp3\n\n"
        + table("VOICE_REPOS", repo_map)
        + "\n"
        + table("VOICE_PEOPLE", people_map),
        encoding="utf-8",
    )
    print(f"geschrieben: {HEADER.relative_to(ROOT)}")


def load_env_file(path):
    """Liest KEY=VALUE aus .env (z. B. von `npx @elevenlabs/cli onboard init`).
    Bereits gesetzte Umgebungsvariablen haben Vorrang."""
    if not path.exists():
        return
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, value = line.split("=", 1)
        key = key.strip().removeprefix("export ").strip()
        value = value.strip().strip('"').strip("'")
        if key and value:
            os.environ.setdefault(key, value)


def tts(text, voice_id, model_id, api_key):
    request = urllib.request.Request(
        API_URL.format(voice_id=voice_id),
        data=json.dumps({"text": text, "model_id": model_id}).encode(),
        headers={"xi-api-key": api_key, "Content-Type": "application/json", "Accept": "audio/mpeg"},
        method="POST",
    )
    try:
        with urllib.request.urlopen(request, timeout=60) as response:
            return response.read()
    except urllib.error.HTTPError as err:
        sys.exit(f"ElevenLabs-Fehler {err.code}: {err.read().decode(errors='replace')}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--dry-run", action="store_true", help="nur voice_map.h schreiben, keine Clips")
    parser.add_argument("--force", action="store_true", help="alle Clips neu erzeugen")
    args = parser.parse_args()

    with CONFIG.open("rb") as f:
        cfg = tomllib.load(f)

    clips, repo_map, people_map = build_clips(cfg)
    write_header(repo_map, people_map)

    if args.dry_run:
        for folder, track, text in clips:
            print(f"  {folder:02d}/{track:03d}.mp3  {text}")
        return

    load_env_file(ROOT / ".env")
    api_key = os.environ.get("ELEVENLABS_API_KEY")
    voice_id = os.environ.get("ELEVENLABS_VOICE_ID") or cfg["elevenlabs"].get("voice_id")
    model_id = cfg["elevenlabs"].get("model_id", "eleven_multilingual_v2")
    if not api_key:
        sys.exit("ELEVENLABS_API_KEY fehlt.")
    if not voice_id:
        sys.exit("voice_id fehlt (voices.toml oder ELEVENLABS_VOICE_ID).")

    lock = json.loads(LOCK.read_text()) if LOCK.exists() else {}
    created = skipped = 0
    for folder, track, text in clips:
        path = SD_DIR / f"{folder:02d}" / f"{track:03d}.mp3"
        rel = str(path.relative_to(SD_DIR))
        fingerprint = f"{voice_id}|{model_id}|{text}"
        if path.exists() and lock.get(rel) == fingerprint and not args.force:
            skipped += 1
            continue
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(tts(text, voice_id, model_id, api_key))
        lock[rel] = fingerprint
        created += 1
        print(f"  erzeugt {rel}: {text}")

    LOCK.write_text(json.dumps(lock, indent=2, ensure_ascii=False))
    print(f"{created} Clips erzeugt, {skipped} unverändert.")
    print("Jetzt die Ordner 01, 02, 03 und mp3 aus sd-card/ auf die SD-Karte kopieren und neu flashen.")


if __name__ == "__main__":
    main()
