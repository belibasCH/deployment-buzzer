#pragma once

// ---------------------------------------------------------------
// Deployment-Buzzer – Konfiguration
// Alles, was man anpassen möchte, steht hier.
// ---------------------------------------------------------------

// Pins (ESP32 NodeMCU / DevKitC, WROOM-32)
constexpr int PIN_BUTTON   = 13;  // Taster gegen GND (interner Pull-up)
constexpr int PIN_LED      = 25;  // über 1 kΩ an Basis des 2N2222A
constexpr int PIN_BUSY     = 27;  // DFPlayer BUSY (LOW = spielt)
constexpr int PIN_DF_RX    = 16;  // ESP32 RX2  <- DFPlayer TX
constexpr int PIN_DF_TX    = 17;  // ESP32 TX2  -> 1 kΩ -> DFPlayer RX

// Audio
constexpr int NUM_TRACKS   = 3;   // Anzahl MP3s im Ordner /mp3 (0001.mp3 ...)
constexpr int VOLUME       = 22;  // 0..30

// Pipeline-Trigger (ntfy). Zugangsdaten und Topic stehen in secrets.h.
// Nachricht "success" -> PIPELINE_SUCCESS_TRACK, "failure" -> PIPELINE_FAILURE_TRACK,
// eine Zahl -> genau dieses Lied, alles andere -> zufälliges Knopf-Lied.
// 0 = zufälliges Lied aus 1..NUM_TRACKS
constexpr int PIPELINE_SUCCESS_TRACK = 0;
constexpr int PIPELINE_FAILURE_TRACK = 4;  // /mp3/0004.mp3, z. B. "Sad Trombone"

// Verhalten
constexpr unsigned long COOLDOWN_MS      = 3000; // Sperre gegen Dauerdrücken
constexpr bool          SECOND_PRESS_STOPS = false; // true: erneuter Druck stoppt die Musik
constexpr unsigned long LED_BLINK_MS     = 150;  // Blinktakt während der Musik
