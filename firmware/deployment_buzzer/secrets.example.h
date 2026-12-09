#pragma once
// Kopieren nach secrets.h und ausfüllen. secrets.h wird nicht eingecheckt.
// Ohne secrets.h läuft der Buzzer nur mit dem Knopf (kein WLAN).

// WLAN (2,4 GHz, WPA2-Personal; WPA2-Enterprise wird nicht unterstützt)
#define WIFI_SSID      "dein-wlan"
#define WIFI_PASSWORD  "dein-passwort"

// ntfy: Server und geheimes Topic. Das Topic wirkt wie ein Passwort –
// wer es kennt, kann den Sound auslösen. Erzeugen z. B. mit:
//   echo "buzzer-$(openssl rand -hex 12)"
#define NTFY_HOST      "ntfy.sh"
#define NTFY_TOPIC     "buzzer-hier-zufaelligen-wert-eintragen"
