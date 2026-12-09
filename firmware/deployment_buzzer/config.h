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

// Audio: genau ein Lied, /mp3/0001.mp3 auf der SD-Karte
constexpr int TRACK        = 1;
constexpr int VOLUME       = 22;  // 0..30

// Sprachansage vor dem Lied, wenn die Pipeline auslöst
// (Clips aus voice/voices.toml, erzeugt mit scripts/generate_voices.py)
constexpr bool ANNOUNCE_PIPELINE = true;
// Kurze Ansage "Ein Deployment wurde gestartet. Wir wünschen viel Erfolg."
// vor dem Lied, wenn jemand den Knopf drückt
constexpr bool ANNOUNCE_BUTTON = true;

// Verhalten
constexpr unsigned long COOLDOWN_MS        = 3000;  // Sperre gegen Dauerdrücken
constexpr bool          SECOND_PRESS_STOPS = false; // true: erneuter Druck stoppt die Musik
constexpr unsigned long LED_BLINK_MS       = 150;   // Blinktakt während der Musik
