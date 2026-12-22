// ---------------------------------------------------------------
// Deployment-Buzzer
// Knopf drücken -> "Ein Deployment wurde gestartet. Wir wünschen viel
// Erfolg." und danach das Lied.
// Pipeline startet -> Ansage "Ich bitte um eure Aufmerksamkeit.
// <Person> hat ein Deployment im Repository <Repo> gestartet. Wir
// wünschen viel Erfolg." und danach das Lied (über ntfy, optional).
//
// Hardware: ESP32 + DFPlayer Mini + Arcade-Taster mit LED
// Bibliothek: DFRobotDFPlayerMini (Arduino Library Manager)
// ---------------------------------------------------------------

#include <DFRobotDFPlayerMini.h>
#include <WiFi.h>
#include "config.h"
#include "ntfy_listener.h"
#include "voice_map.h"

// WLAN und Pipeline sind nur aktiv, wenn secrets.h existiert
// (Vorlage: secrets.example.h). Ohne secrets.h läuft nur der Knopf.
#if __has_include("secrets.h")
#include "secrets.h"
#define PIPELINE_ENABLED 1
#else
#define PIPELINE_ENABLED 0
#endif

HardwareSerial dfSerial(2);
DFRobotDFPlayerMini player;
NtfyListener ntfy;

unsigned long lastPress = 0;
bool playerReady = false;

enum class Source { Button, Pipeline };

// ---------------------------------------------------------------
// Erweiterungspunkt: wird bei jedem Auslösen aufgerufen.
// Hier später z. B. Slack-Webhook oder Zähler einbauen.
// ---------------------------------------------------------------
void onTriggered(Source source, const String& repo, const String& person) {
  if (source == Source::Button) {
    Serial.println("Knopf gedrückt");
  } else {
    Serial.printf("Pipeline: Repo '%s', Person '%s'\n", repo.c_str(), person.c_str());
  }
}

bool isPlaying() {
  return digitalRead(PIN_BUSY) == LOW;
}

// ---------------------------------------------------------------
// Wiedergabe-Warteschlange: mehrere Clips nacheinander abspielen,
// ohne loop() zu blockieren.
// ---------------------------------------------------------------
struct Clip {
  int folder;  // 0 = Ordner /mp3, sonst /01, /02 ...
  int track;
};

constexpr int QUEUE_SIZE = 6;
constexpr unsigned long CLIP_START_GRACE_MS = 500;  // bis BUSY reagiert

Clip queue[QUEUE_SIZE];
int queueLength = 0;
int queuePos = 0;
bool clipActive = false;
unsigned long clipStarted = 0;
Clip currentClip = {0, 0};
bool clipRetried = false;

// spielt currentClip ab
void startCurrentClip() {
  const Clip& clip = currentClip;
  Serial.printf("Spiele Ordner %d, Datei %d\n", clip.folder, clip.track);
  if (clip.folder == 0) {
    player.playMp3Folder(clip.track);            // /mp3/0001.mp3
  } else {
    player.playFolder(clip.folder, clip.track);  // /01/002.mp3
  }
  clipActive = true;
  clipStarted = millis();
}

void clearQueue() {
  queueLength = 0;
  queuePos = 0;
  clipActive = false;
}

void enqueue(int folder, int track) {
  if (queueLength < QUEUE_SIZE) queue[queueLength++] = {folder, track};
}

bool queueBusy() {
  return clipActive || queuePos < queueLength;
}

void updateQueue() {
  if (clipActive) {
    if (millis() - clipStarted < CLIP_START_GRACE_MS) return;
    if (isPlaying()) return;
    clipActive = false;  // Clip fertig (oder Datei fehlte)
  }
  if (queuePos >= queueLength) return;

  currentClip = queue[queuePos++];
  clipRetried = false;
  startCurrentClip();
}

// Meldungen des DFPlayers auswerten. Der Klon (HW-247A) lehnt nach dem
// Einschalten den ersten Abspielbefehl manchmal mit einem Fehler ab.
// Dann den Clip einmal wiederholen.
void handlePlayerMessages() {
  if (!player.available()) return;
  uint8_t type = player.readType();
  int value = player.read();
  if (type == TimeOut) return;
  Serial.printf("DFPlayer meldet: Typ %d, Wert %d\n", type, value);
  if (type == DFPlayerError && clipActive && !clipRetried) {
    clipRetried = true;
    Serial.println("Fehler beim Abspielen – Clip wird wiederholt");
    startCurrentClip();
  }
}

// "Ein Deployment wurde gestartet. Wir wünschen viel Erfolg."
void enqueueGenericAnnouncement() {
  enqueue(VOICE_FOLDER_FIXED, VOICE_GENERIC);
  enqueue(VOICE_FOLDER_FIXED, VOICE_OUTRO);
}

// ---------------------------------------------------------------
// Knopf
// ---------------------------------------------------------------
void handleButton() {
  bool pressed = digitalRead(PIN_BUTTON) == LOW;
  if (!pressed || millis() - lastPress < COOLDOWN_MS) return;
  lastPress = millis();

  if (!playerReady) {
    Serial.println("DFPlayer nicht bereit – Tastendruck ignoriert");
    return;
  }

  if (SECOND_PRESS_STOPS && (isPlaying() || queueBusy())) {
    clearQueue();
    player.stop();
    return;
  }

  clearQueue();
  if (ANNOUNCE_BUTTON) enqueueGenericAnnouncement();
  enqueue(0, TRACK);
  onTriggered(Source::Button, "", "");
}

// ---------------------------------------------------------------
// Pipeline (Nachricht von ntfy): "repo|uuid|git-autor"
// ---------------------------------------------------------------
int lookupVoice(const VoiceEntry* table, String key) {
  key.trim();
  key.toLowerCase();
  if (!key.length()) return 0;
  for (const VoiceEntry* e = table; e->key; e++) {
    if (key == e->key) return e->track;
  }
  return 0;
}

String field(const String& message, int index) {
  int start = 0;
  for (int i = 0; i < index; i++) {
    start = message.indexOf('|', start);
    if (start < 0) return "";
    start++;
  }
  int end = message.indexOf('|', start);
  return end < 0 ? message.substring(start) : message.substring(start, end);
}

void onPipelineMessage(const String& message) {
  if (!playerReady) return;

  String repo = field(message, 0);
  String uuid = field(message, 1);
  String author = field(message, 2);

  clearQueue();

  if (ANNOUNCE_PIPELINE) {
    int personTrack = lookupVoice(VOICE_PEOPLE, uuid);
    if (!personTrack) personTrack = lookupVoice(VOICE_PEOPLE, author);
    if (!personTrack) {
      Serial.printf("Unbekannte Person: UUID '%s', Autor '%s' (in voices.toml ergänzen)\n",
                    uuid.c_str(), author.c_str());
    }

    int repoTrack = lookupVoice(VOICE_REPOS, repo);
    if (!repoTrack) {
      Serial.printf("Unbekanntes Repo: '%s' (in voices.toml ergänzen)\n", repo.c_str());
    }

    if (personTrack && repoTrack) {
      // "Ich bitte um eure Aufmerksamkeit. <Person> hat ein Deployment
      //  im Repository <Repo> gestartet. Wir wünschen viel Erfolg."
      enqueue(VOICE_FOLDER_FIXED, VOICE_INTRO);
      enqueue(VOICE_FOLDER_PEOPLE, personTrack);
      enqueue(VOICE_FOLDER_REPOS, repoTrack);
      enqueue(VOICE_FOLDER_FIXED, VOICE_OUTRO);
    } else {
      enqueueGenericAnnouncement();
    }
  }

  enqueue(0, TRACK);
  onTriggered(Source::Pipeline, repo, author);
}

void setupPipeline() {
#if PIPELINE_ENABLED
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("WLAN: verbinde mit %s\n", WIFI_SSID);
  ntfy.begin(NTFY_HOST, NTFY_TOPIC, onPipelineMessage);
#else
  Serial.println("Keine secrets.h – Pipeline-Trigger deaktiviert, nur Knopf aktiv");
#endif
}

// ---------------------------------------------------------------
// LED
// ---------------------------------------------------------------
void updateLed() {
  if (!playerReady) {
    // schnelles Blinken = Fehler (SD-Karte / Verkabelung prüfen)
    digitalWrite(PIN_LED, (millis() / 80) % 2);
  } else if (isPlaying() || queueBusy()) {
    digitalWrite(PIN_LED, (millis() / LED_BLINK_MS) % 2);
  } else {
    digitalWrite(PIN_LED, LOW);  // bereit: LED aus
  }
}

void setup() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUSY, INPUT_PULLUP);

  Serial.begin(115200);
  dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
  delay(1000);  // DFPlayer braucht kurz zum Starten

  // Nach dem Einstecken liest der DFPlayer zuerst die SD-Karte ein und
  // antwortet erst nach ein paar Sekunden. Darum mehrmals versuchen.
  for (int attempt = 1; attempt <= 5 && !playerReady; attempt++) {
    playerReady = player.begin(dfSerial);
    if (!playerReady) {
      Serial.printf("DFPlayer antwortet noch nicht (Versuch %d/5)\n", attempt);
      delay(1000);
    }
  }
  if (playerReady) {
    // Warten, bis der DFPlayer die SD-Karte fertig eingelesen hat
    // („Karte online“). Vorher gehen Befehle verloren. LED blinkt schnell.
    unsigned long waitStart = millis();
    bool cardOnline = false;
    while (!cardOnline && millis() - waitStart < 5000) {
      if (player.available()) {
        uint8_t type = player.readType();
        player.read();
        cardOnline = type == DFPlayerCardOnline || type == DFPlayerCardInserted;
      }
      digitalWrite(PIN_LED, (millis() / 80) % 2);
      delay(10);
    }
    Serial.printf("SD-Karte %s nach %lu ms\n", cardOnline ? "bereit" : "ohne Meldung",
                  millis() - waitStart);
    player.volume(VOLUME);
    Serial.println("Deployment-Buzzer bereit");
  } else {
    Serial.println("DFPlayer nicht gefunden: SD-Karte und Kabel pruefen");
  }

  setupPipeline();
}

void loop() {
  handleButton();
#if PIPELINE_ENABLED
  ntfy.loop();
#endif
  updateQueue();
  updateLed();
  handlePlayerMessages();
  delay(10);
}
