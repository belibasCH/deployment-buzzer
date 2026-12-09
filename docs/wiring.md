# Verdrahtung

Alles läuft mit 5 V aus einem USB-Netzteil (USB-A, mind. 1 A, besser 2 A).
Ein USB-A-Kabel wird abgeschnitten und direkt eingeführt: **rot = +5 V, schwarz = GND**,
Datenleitungen (grün/weiss) isolieren. Polung vor dem Anlöten prüfen.

```
USB-Netzteil 5 V ──┬── ESP32 5V/VIN
                   ├── DFPlayer VCC ──┬── Elko 470 µF (+)
                   └── Taster-LED (+) │
GND ───────────────┴── alle GND ──────┴── Elko (−)

ESP32 GPIO17 (TX2) ── 1 kΩ ── DFPlayer RX
ESP32 GPIO16 (RX2) ────────── DFPlayer TX
ESP32 GPIO27 ──────────────── DFPlayer BUSY
DFPlayer SPK1 / SPK2 ──────── Lautsprecher (nie mit GND verbinden)

ESP32 GPIO13 ─── Taster (COM / NO) ─── GND

ESP32 GPIO25 ── 1 kΩ ── 2N2222A Basis
                        2N2222A Kollektor ── Taster-LED (−)
                        2N2222A Emitter ──── GND
```

## Pin-Tabelle

| Von | Nach | Hinweis |
| --- | --- | --- |
| USB +5 V (rot) | ESP32 5V, DFPlayer VCC, LED + | gemeinsame 5-V-Schiene |
| USB GND (schwarz) | ESP32 GND, DFPlayer GND, Transistor Emitter | gemeinsame Masse |
| ESP32 GPIO 17 (TX2) | DFPlayer RX | über 1 kΩ |
| ESP32 GPIO 16 (RX2) | DFPlayer TX | direkt |
| ESP32 GPIO 27 | DFPlayer BUSY | LOW, solange ein Lied läuft |
| DFPlayer SPK1 / SPK2 | Lautsprecher | Brückenverstärker, nicht an GND |
| Taster COM / NO | GPIO 13 / GND | interner Pull-up |
| ESP32 GPIO 25 | 2N2222A Basis | über 1 kΩ |
| 2N2222A Kollektor | LED − des Tasters | |
| Elko 470 µF | DFPlayer VCC / GND | Polung beachten, nah am Modul |

**2N2222A (TO-92):** Pinbelegung E-B-C (flache Seite vorne, Beine unten) –
vor dem Löten im Datenblatt prüfen.

**Taster-LED:** Die LED der BerryBase-Arcade-Taster ist für 12 V ausgelegt und leuchtet an 5 V gedimmt.

**Pins anpassen:** alle Pins stehen in `firmware/deployment_buzzer/config.h`.
Bei einem ESP32 mit WROVER-Modul (PSRAM) sind GPIO 16/17 belegt – dann z. B. 26 und 33 nehmen.
