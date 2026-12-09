# Sprachansage mit ElevenLabs

Startet eine Pipeline, sagt der Buzzer zuerst an, wo und von wem – dann kommt das Lied:

> „Neue Pipeline in Webshop. Angestossen von Anna.“ – dann das Lied.

Die Ansagen werden **einmal vorab** mit [ElevenLabs](https://elevenlabs.io) erzeugt und liegen
als MP3 auf der SD-Karte. Der Buzzer braucht dafür keine zusätzliche Hardware, und pro
Pipeline fallen keine Kosten an.

## Ablauf

```
Pipeline ─▶ "webshop|{uuid}|Anna Muster" ─▶ ntfy ─▶ ESP32
                                                      │ sucht in voice_map.h
                                                      ▼
                         01/003.mp3 ─▶ 02/001.mp3 ─▶ mp3/0001.mp3
                         "…in Webshop." "…von Anna."   Lied
```

- **Repo** wird über den Bitbucket-Slug erkannt (`BITBUCKET_REPO_SLUG`).
- **Person** wird zuerst über die Bitbucket-UUID (`BITBUCKET_STEP_TRIGGERER_UUID`) gesucht,
  danach über den Git-Autor des letzten Commits. Gross-/Kleinschreibung spielt keine Rolle.
- **Unbekanntes Repo:** Ansage „Neue Pipeline gestartet.“
- **Unbekannte Person:** keine Personen-Ansage, nur Repo und Lied.

## Einrichtung

### 1. Repos und Personen eintragen

In [`voice/voices.toml`](../voice/voices.toml) die Beispiele ersetzen:

```toml
[[repos]]
slug = "webshop"            # wie in Bitbucket
say  = "Webshop"            # so wird es ausgesprochen

[[people]]
say   = "Anna"
match = ["Anna Muster", "{1a2b3c4d-...}"]   # Git-Autor und/oder Bitbucket-UUID
```

**Woher kommt die UUID?** Am einfachsten: Pipeline einmal laufen lassen. Der ESP32 schreibt
unbekannte Personen in den seriellen Monitor (`Unbekannte Person: UUID '{…}', Autor '…'`).
Alternativ steht sie im Pipeline-Log unter „Build setup“. Der Git-Autor allein reicht meistens.

**Aussprache:** Klingt ein Name komisch, im `say`-Feld phonetisch schreiben
(z. B. `"Ä Pi Ai Gateway"` für `api-gateway`).

### 2. Stimme wählen

In der [ElevenLabs Voice Library](https://elevenlabs.io/app/voice-library) eine Stimme
aussuchen und ihre **Voice-ID** in `voices.toml` bei `voice_id` eintragen. Das Modell
`eleven_multilingual_v2` spricht Deutsch.

### 3. Clips erzeugen

```sh
ELEVENLABS_API_KEY=sk_... python3 scripts/generate_voices.py
```

Das Script (nur Python-Standardbibliothek, ab Python 3.11)

- erzeugt `sd-card/01/*.mp3` (Repos) und `sd-card/02/*.mp3` (Personen),
- erzeugt nur neue oder geänderte Texte – bestehende Clips kosten kein Guthaben,
- schreibt `firmware/deployment_buzzer/voice_map.h` (Zuordnung Name → Clip).

Ohne API-Key prüfen, was entstehen würde: `python3 scripts/generate_voices.py --dry-run`

### 4. SD-Karte und Firmware aktualisieren

1. Ordner `01`, `02` und `mp3` aus `sd-card/` auf die SD-Karte kopieren (Hauptverzeichnis).
2. Firmware neu flashen, damit die neue `voice_map.h` drin ist.
3. `voice_map.h` und `voices.toml` einchecken. Die MP3s selbst nicht (stehen in `.gitignore`).

### 5. Pipeline

Der Befehl in der Pipeline schickt Repo, UUID und Git-Autor mit – siehe
[pipeline/bitbucket-pipelines.example.yml](../pipeline/bitbucket-pipelines.example.yml).

Testen ohne Pipeline:

```sh
BUZZER_TOPIC=buzzer-... ./scripts/trigger.sh "webshop||Anna Muster"
```

## Ausschalten

`ANNOUNCE_PIPELINE = false` in `config.h` – dann spielt die Pipeline nur das Lied.

## Kosten

Jede Ansage ist ein kurzer Satz (rund 25–35 Zeichen). Zehn Repos und zehn Personen sind
zusammen etwa 600 Zeichen, das ist ein sehr kleiner Teil eines ElevenLabs-Kontingents.
Bezahlt wird nur beim Erzeugen, nicht beim Abspielen.
