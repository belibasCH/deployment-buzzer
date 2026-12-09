# Sprachansage mit ElevenLabs

Startet eine Pipeline, macht der Buzzer zuerst eine Durchsage – dann kommt das Lied:

> „Ich bitte um eure Aufmerksamkeit. Anna Muster hat ein Deployment im Repository Webshop
> gestartet. Wir wünschen viel Erfolg.“

Die Durchsage besteht aus vier Bausteinen, die nacheinander abgespielt werden:

| Baustein | Beispiel | Ordner auf der SD-Karte |
| --- | --- | --- |
| Intro | „Ich bitte um eure Aufmerksamkeit.“ | `03/001.mp3` |
| Person | „Anna Muster hat ein Deployment“ | `02/001.mp3` … |
| Repo | „im Repository Webshop gestartet.“ | `01/001.mp3` … |
| Outro | „Wir wünschen viel Erfolg.“ | `03/002.mp3` |

**Kurze Ansage:** Ist die Person oder das Repo nicht in `voices.toml` eingetragen, und wenn jemand
den Knopf drückt, kommt nur „Ein Deployment wurde gestartet. Wir wünschen viel Erfolg.“
(`03/003.mp3` und `03/002.mp3`), dann das Lied.

Zwischen den Bausteinen entsteht eine kurze Pause (ca. eine halbe Sekunde) – klingt wie eine
Lautsprecherdurchsage. Alle Texte lassen sich in `voices.toml` unter `[texts]` ändern.

Die Ansagen werden **einmal vorab** mit [ElevenLabs](https://elevenlabs.io) erzeugt und liegen
als MP3 auf der SD-Karte. Der Buzzer braucht dafür keine zusätzliche Hardware, und pro
Pipeline fallen keine Kosten an.

## Ablauf

```
Pipeline ─▶ "webshop|{uuid}|Anna Muster" ─▶ ntfy ─▶ ESP32 (sucht in voice_map.h)
                                                      │
   03/001 ─▶ 02/001 ─▶ 01/002 ─▶ 03/002 ─▶ mp3/0001  ◀─┘
   Intro     Person    Repo      Outro     Lied
```

- **Repo** wird über den Bitbucket-Slug erkannt (`BITBUCKET_REPO_SLUG`).
- **Person** wird zuerst über die Bitbucket-UUID (`BITBUCKET_STEP_TRIGGERER_UUID`) gesucht,
  danach über den Git-Autor des letzten Commits. Gross-/Kleinschreibung spielt keine Rolle.
- **Person oder Repo unbekannt:** kurze Ansage „Ein Deployment wurde gestartet. Wir wünschen viel Erfolg.“

## Einrichtung

### 1. Repos und Personen eintragen

In [`voice/voices.toml`](../voice/voices.toml) die Beispiele ersetzen:

```toml
[[repos]]
slug = "webshop"            # wie in Bitbucket
say  = "Webshop"            # so wird es ausgesprochen

[[people]]
say   = "Anna Muster"                  # Vorname Nachname, so wird angesagt
match = ["amuster", "{1a2b3c4d-...}"]  # zusätzlich: Git-Autor und/oder Bitbucket-UUID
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

API-Key einrichten, am einfachsten mit `npx -y @elevenlabs/cli@latest onboard init` im Repo-Ordner:
das legt ihn in `.env` ab (steht in `.gitignore`), und das Script liest ihn von dort.
Alternativ als Umgebungsvariable `ELEVENLABS_API_KEY`.

```sh
ELEVENLABS_API_KEY=sk_... python3 scripts/generate_voices.py
```

Das Script (Python 3.11+, oder ältere Versionen mit `python3 -m pip install --user tomli`)

- erzeugt `sd-card/01/*.mp3` (Repos), `sd-card/02/*.mp3` (Personen) und `sd-card/03/*.mp3` (Intro, Outro),
- erzeugt nur neue oder geänderte Texte – bestehende Clips kosten kein Guthaben,
- schreibt `firmware/deployment_buzzer/voice_map.h` (Zuordnung Name → Clip).

Ohne API-Key prüfen, was entstehen würde: `python3 scripts/generate_voices.py --dry-run`

### 4. SD-Karte und Firmware aktualisieren

1. Ordner `01`, `02`, `03` und `mp3` aus `sd-card/` auf die SD-Karte kopieren (Hauptverzeichnis).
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
`ANNOUNCE_BUTTON = false` – dann spielt der Knopf nur das Lied.

## Sauberere Übergänge

Wer die Pause zwischen Person und Repo nicht mag, kann pro Kombination aus Person und Repo
einen ganzen Satz erzeugen. Das klingt flüssiger, braucht aber Personen × Repos Clips
(10 × 10 = 100) und entsprechend mehr ElevenLabs-Guthaben. Lässt sich bei Bedarf nachrüsten.

## Kosten

Jeder Baustein ist kurz (rund 25–45 Zeichen). Zehn Repos und zehn Personen sind
zusammen etwa 800 Zeichen, das ist ein sehr kleiner Teil eines ElevenLabs-Kontingents.
Bezahlt wird nur beim Erzeugen, nicht beim Abspielen.
