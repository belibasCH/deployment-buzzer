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
constexpr int VOICE_REPO_UNKNOWN = 1;    // 01/001.mp3
constexpr int VOICE_PERSON_UNKNOWN = 1;  // 02/001.mp3
constexpr int VOICE_INTRO = 1;           // 03/001.mp3
constexpr int VOICE_OUTRO = 2;           // 03/002.mp3

const VoiceEntry VOICE_REPOS[] = {
  {"deployment-buzzer", 2},
  {"webshop", 3},
  {nullptr, 0},
};

const VoiceEntry VOICE_PEOPLE[] = {
  {"anna muster", 2},
  {"{00000000-0000-0000-0000-000000000001}", 2},
  {"marco beispiel", 3},
  {"mbeispiel", 3},
  {nullptr, 0},
};
