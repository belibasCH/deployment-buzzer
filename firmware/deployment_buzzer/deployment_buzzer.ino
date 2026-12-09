// ---------------------------------------------------------------
// Deployment-Buzzer
// Grosser roter Knopf drücken -> zufälliges Lied von der SD-Karte.
//
// Hardware: ESP32 + DFPlayer Mini + Arcade-Taster mit LED
// Bibliothek: DFRobotDFPlayerMini (Arduino Library Manager)
// ---------------------------------------------------------------

#include <DFRobotDFPlayerMini.h>
#include "config.h"

HardwareSerial dfSerial(2);
DFRobotDFPlayerMini player;

unsigned long lastPress = 0;
bool playerReady = false;

// ---------------------------------------------------------------
// Erweiterungspunkt: wird bei jedem gültigen Tastendruck aufgerufen.
// Hier später z. B. Slack-Webhook, CI-Trigger oder Zähler einbauen.
// ---------------------------------------------------------------
void onDeployPressed(int track) {
  Serial.printf("Deploy! Track %d\n", track);
}

bool isPlaying() {
  return digitalRead(PIN_BUSY) == LOW;
}

void playRandomTrack() {
  int track = random(1, NUM_TRACKS + 1);
  player.playMp3Folder(track);  // spielt /mp3/000X.mp3
  onDeployPressed(track);
}

void handleButton() {
  bool pressed = digitalRead(PIN_BUTTON) == LOW;
  if (!pressed || millis() - lastPress < COOLDOWN_MS) return;
  lastPress = millis();

  if (!playerReady) {
    Serial.println("DFPlayer nicht bereit – Tastendruck ignoriert");
    return;
  }

  if (SECOND_PRESS_STOPS && isPlaying()) {
    player.stop();
  } else {
    playRandomTrack();
  }
}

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
}

void loop() {
  handleButton();
  updateLed();
  delay(10);
}
