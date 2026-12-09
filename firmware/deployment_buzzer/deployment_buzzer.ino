// ---------------------------------------------------------------
// Deployment-Buzzer
// Grosser roter Knopf drücken -> zufälliges Lied von der SD-Karte.
// Optional: Bitbucket-Pipeline löst den Sound über ntfy aus.
//
// Hardware: ESP32 + DFPlayer Mini + Arcade-Taster mit LED
// Bibliothek: DFRobotDFPlayerMini (Arduino Library Manager)
// ---------------------------------------------------------------

#include <DFRobotDFPlayerMini.h>
#include <WiFi.h>
#include "config.h"
#include "ntfy_listener.h"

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
// Erweiterungspunkt: wird bei jedem abgespielten Sound aufgerufen.
// Hier später z. B. Slack-Webhook oder Zähler einbauen.
// ---------------------------------------------------------------
void onSoundPlayed(Source source, int track) {
  Serial.printf("%s: Track %d\n", source == Source::Button ? "Knopf" : "Pipeline", track);
}

bool isPlaying() {
  return digitalRead(PIN_BUSY) == LOW;
}

int randomTrack() {
  return random(1, NUM_TRACKS + 1);
}

void playTrack(int track, Source source) {
  if (!playerReady) {
    Serial.println("DFPlayer nicht bereit – Sound ignoriert");
    return;
  }
  if (track <= 0) track = randomTrack();
  player.playMp3Folder(track);  // spielt /mp3/000X.mp3
  onSoundPlayed(source, track);
}

// ---------------------------------------------------------------
// Knopf
// ---------------------------------------------------------------
void handleButton() {
  bool pressed = digitalRead(PIN_BUTTON) == LOW;
  if (!pressed || millis() - lastPress < COOLDOWN_MS) return;
  lastPress = millis();

  if (SECOND_PRESS_STOPS && isPlaying()) {
    player.stop();
  } else {
    playTrack(randomTrack(), Source::Button);
  }
}

// ---------------------------------------------------------------
// Pipeline (Nachricht von ntfy)
// ---------------------------------------------------------------
void onPipelineMessage(const String& raw) {
  String msg = raw;
  msg.trim();
  msg.toLowerCase();
  Serial.println("Pipeline-Nachricht: " + msg);

  int track;
  if (msg == "success" || msg == "successful" || msg == "deployed") {
    track = PIPELINE_SUCCESS_TRACK;
  } else if (msg == "failure" || msg == "failed" || msg == "error") {
    track = PIPELINE_FAILURE_TRACK;
  } else if (msg.toInt() > 0) {
    track = msg.toInt();
  } else {
    track = 0;  // zufällig
  }
  playTrack(track, Source::Pipeline);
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
  } else if (isPlaying()) {
    digitalWrite(PIN_LED, (millis() / LED_BLINK_MS) % 2);
  } else {
    digitalWrite(PIN_LED, HIGH);  // bereit
  }
}

void setup() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUSY, INPUT_PULLUP);

  Serial.begin(115200);
  dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
  delay(1000);  // DFPlayer braucht kurz zum Starten

  playerReady = player.begin(dfSerial);
  if (playerReady) {
    player.volume(VOLUME);
    Serial.println("Deployment-Buzzer bereit");
  } else {
    Serial.println("DFPlayer nicht gefunden: SD-Karte und Kabel pruefen");
  }

  randomSeed(esp_random());
  setupPipeline();
}

void loop() {
  handleButton();
#if PIPELINE_ENABLED
  ntfy.loop();
#endif
  updateLed();
  delay(10);
}
