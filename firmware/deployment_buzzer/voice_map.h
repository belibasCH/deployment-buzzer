#pragma once

// Automatisch erzeugt von scripts/generate_voices.py aus voice/voices.toml.
// Nicht von Hand bearbeiten.

struct VoiceEntry {
  const char* key;  // kleingeschrieben
  int track;
};

constexpr int VOICE_FOLDER_REPOS = 1;
constexpr int VOICE_FOLDER_PEOPLE = 2;
constexpr int VOICE_FOLDER_FIXED = 3;
constexpr int VOICE_INTRO = 1;    // 03/001.mp3
constexpr int VOICE_OUTRO = 2;    // 03/002.mp3
constexpr int VOICE_GENERIC = 3;  // 03/003.mp3

const VoiceEntry VOICE_REPOS[] = {
  {"deployment-buzzer", 1},
  {"webshop", 2},
  {nullptr, 0},
};

const VoiceEntry VOICE_PEOPLE[] = {
  {"anna muster", 1},
  {"{00000000-0000-0000-0000-000000000001}", 1},
  {"marco beispiel", 2},
  {"mbeispiel", 2},
  {nullptr, 0},
};
