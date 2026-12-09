# Deployment-Buzzer

Ein grosser roter Knopf fürs Büro: drücken, und ein Deploy-Jingle läuft.
Holzwürfel (160 mm), ESP32, DFPlayer Mini, 5 V aus einem USB-Netzteil.

## Funktion

- Taster drücken → „Ein Deployment wurde gestartet. Wir wünschen viel Erfolg.“, dann das Lied (`0001.mp3`)
- Taster-LED leuchtet bei Bereitschaft, blinkt während der Musik
- Schnelles Blinken = Fehler (SD-Karte oder Verkabelung prüfen)
- 3 Sekunden Sperre gegen Dauerdrücken
- Optional: Jede Bitbucket-Pipeline löst beim Start eine Durchsage aus („Ich bitte um eure Aufmerksamkeit. Anna Muster hat ein Deployment im Repository Webshop gestartet. Wir wünschen viel Erfolg.“), danach das Lied – siehe [docs/pipeline.md](docs/pipeline.md) und [docs/voice.md](docs/voice.md)

## Repo-Struktur

```
firmware/
  deployment_buzzer/
    deployment_buzzer.ino   Hauptprogramm
    config.h                Pins, Lautstärke, Verhalten
    ntfy_listener.*         Empfang der Pipeline-Nachrichten (ntfy)
    voice_map.h             Zuordnung Repo/Person → Ansage (generiert)
    secrets.example.h       Vorlage für WLAN und ntfy-Topic
  platformio.ini            optional: Build mit PlatformIO
sd-card/                    Inhalt der SD-Karte (mp3/, 01/, 02/, 03/)
voice/voices.toml           Repos, Personen und Texte für die Ansagen
docs/
  wiring.md                 Verdrahtung und Pin-Tabelle
  parts.md                  Teileliste und Gehäuse (Würfel 160 mm)
  pipeline.md               Ansage und Lied aus der Bitbucket-Pipeline
  voice.md                  Sprachansagen mit ElevenLabs einrichten
pipeline/
  bitbucket-pipelines.example.yml
scripts/
  trigger.sh                Buzzer von Hand auslösen (Test)
  generate_voices.py        Ansagen mit ElevenLabs erzeugen
```

## Schnellstart

### 1. Firmware flashen (Arduino IDE)

1. Boardverwalter: **esp32 by Espressif** installieren, Board **ESP32 Dev Module** wählen.
2. Bibliotheksverwalter: **DFRobotDFPlayerMini** installieren.
3. `firmware/deployment_buzzer/deployment_buzzer.ino` öffnen.
4. In `config.h` bei Bedarf die Lautstärke anpassen.
5. Hochladen. Zum Flashen das externe Netzteil abziehen und nur USB vom Laptop verwenden.

Alternativ mit PlatformIO: `cd firmware && pio run -t upload`

### 2. SD-Karte vorbereiten

- microSD (max. 32 GB) als **FAT32** formatieren
- Ordner `mp3` anlegen, das Lied als `0001.mp3` hineinkopieren
- Tipp: Lied auf 10–20 s kürzen, Bass unter ca. 150 Hz abschneiden und normalisieren (z. B. Audacity) – klingt auf dem kleinen Lautsprecher lauter und klarer
- macOS legt versteckte `._`-Dateien an, die der DFPlayer als Lieder zählt – vor dem Auswerfen `dot_clean /Volumes/<KARTE>` ausführen

### 3. Verdrahten

Siehe [docs/wiring.md](docs/wiring.md).

## Erweiterungen (Ideen)

Der Erweiterungspunkt ist `onSoundPlayed()` in der `.ino`-Datei.

- [x] Bitbucket-Pipeline spielt das Lied beim Start (ntfy)
- [x] Sprachansage: Repo und Person (ElevenLabs)
- [ ] Eigener Sound für fehlgeschlagene Pipelines
- [ ] Slack-/Teams-Nachricht per Webhook beim Drücken
- [ ] Echtes Deployment auslösen (mit Schutzklappe oder Schlüsselschalter!)
- [ ] Lautstärkeregler per Potentiometer
- [ ] Ruhezeiten ausserhalb der Bürozeiten (NTP)
- [ ] Deploy-Zähler auf OLED-Display

WLAN-Zugangsdaten und ntfy-Topic gehören in `secrets.h` (steht in `.gitignore`),
Vorlage: `secrets.example.h`. Ohne `secrets.h` läuft der Buzzer nur mit dem Knopf.

## Lizenz

MIT
