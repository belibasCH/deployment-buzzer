# Deployment-Buzzer

Ein grosser roter Knopf fürs Büro: drücken, und ein Deploy-Jingle läuft.
Holzwürfel (160 mm), ESP32, DFPlayer Mini, 5 V aus einem USB-Netzteil.

## Funktion

- Taster drücken → zufälliges MP3 von der SD-Karte wird abgespielt
- Taster-LED leuchtet bei Bereitschaft, blinkt während der Musik
- Schnelles Blinken = Fehler (SD-Karte oder Verkabelung prüfen)
- 3 Sekunden Sperre gegen Dauerdrücken
- Optional: Bitbucket-Pipeline löst den Sound aus (Erfolg und Fehlschlag mit eigenem Sound) – siehe [docs/pipeline.md](docs/pipeline.md)

## Repo-Struktur

```
firmware/
  deployment_buzzer/
    deployment_buzzer.ino   Hauptprogramm
    config.h                Pins, Lautstärke, Anzahl Lieder, Pipeline-Sounds
    ntfy_listener.*         Empfang der Pipeline-Nachrichten (ntfy)
    secrets.example.h       Vorlage für WLAN und ntfy-Topic
  platformio.ini            optional: Build mit PlatformIO
sd-card/mp3/                Vorlage für die SD-Karte
docs/
  wiring.md                 Verdrahtung und Pin-Tabelle
  parts.md                  Teileliste und Gehäuse (Würfel 160 mm)
  pipeline.md               Sound aus der Bitbucket-Pipeline auslösen
pipeline/
  bitbucket-pipelines.example.yml
scripts/
  trigger.sh                Buzzer von Hand auslösen (Test)
```

## Schnellstart

### 1. Firmware flashen (Arduino IDE)

1. Boardverwalter: **esp32 by Espressif** installieren, Board **ESP32 Dev Module** wählen.
2. Bibliotheksverwalter: **DFRobotDFPlayerMini** installieren.
3. `firmware/deployment_buzzer/deployment_buzzer.ino` öffnen.
4. In `config.h` die Anzahl Lieder (`NUM_TRACKS`) und die Lautstärke anpassen.
5. Hochladen. Zum Flashen das externe Netzteil abziehen und nur USB vom Laptop verwenden.

Alternativ mit PlatformIO: `cd firmware && pio run -t upload`

### 2. SD-Karte vorbereiten

- microSD (max. 32 GB) als **FAT32** formatieren
- Ordner `mp3` anlegen, Lieder als `0001.mp3`, `0002.mp3`, … hineinkopieren
- Für den Pipeline-Fehler-Sound zusätzlich `0004.mp3` (einstellbar in `config.h`)
- Tipp: Lieder auf 10–20 s kürzen, Bass unter ca. 150 Hz abschneiden und normalisieren (z. B. Audacity) – klingt auf dem kleinen Lautsprecher lauter und klarer
- macOS legt versteckte `._`-Dateien an, die der DFPlayer als Lieder zählt – vor dem Auswerfen `dot_clean /Volumes/<KARTE>` ausführen

### 3. Verdrahten

Siehe [docs/wiring.md](docs/wiring.md).

## Erweiterungen (Ideen)

Der Erweiterungspunkt ist `onSoundPlayed()` in der `.ino`-Datei.

- [x] Bitbucket-Pipeline löst Sound aus (ntfy)
- [x] Unterschiedliche Lieder für Erfolg und Fehlschlag
- [ ] Slack-/Teams-Nachricht per Webhook beim Drücken
- [ ] Echtes Deployment auslösen (mit Schutzklappe oder Schlüsselschalter!)
- [ ] Lautstärkeregler per Potentiometer
- [ ] Ruhezeiten ausserhalb der Bürozeiten (NTP)
- [ ] Deploy-Zähler auf OLED-Display

WLAN-Zugangsdaten und ntfy-Topic gehören in `secrets.h` (steht in `.gitignore`),
Vorlage: `secrets.example.h`. Ohne `secrets.h` läuft der Buzzer nur mit dem Knopf.

## Lizenz

MIT
