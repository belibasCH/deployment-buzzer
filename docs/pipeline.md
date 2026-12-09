# Sound aus der Bitbucket-Pipeline auslösen

Die Pipeline läuft in der Cloud und kann den ESP32 im Büronetz nicht direkt erreichen.
Darum läuft die Nachricht über [ntfy](https://ntfy.sh), einen einfachen Push-Dienst:

```
Bitbucket Pipeline ──curl──▶ ntfy.sh/<geheimes-topic> ◀──hält Verbindung offen── ESP32 ──▶ Sound
```

Kein Konto, keine Portfreigabe, kein eigener Server. Der ESP32 baut die Verbindung
selbst nach aussen auf (HTTPS, Port 443) und verbindet sich bei Abbruch automatisch neu.

## Einrichtung

### 1. Geheimes Topic erzeugen

```sh
echo "buzzer-$(openssl rand -hex 12)"
```

Das Topic wirkt wie ein Passwort: Wer es kennt, kann den Sound auslösen.
Nicht ins Repo einchecken.

### 2. ESP32 konfigurieren

`firmware/deployment_buzzer/secrets.example.h` nach `secrets.h` kopieren und
WLAN-Daten sowie das Topic eintragen. Neu flashen. Im seriellen Monitor (115200 Baud)
erscheint nach dem Start `ntfy: verbunden, warte auf Pipeline`.

### 3. Bitbucket-Variable anlegen

Unter **Repository settings → Repository variables** (oder als Workspace-Variable für alle Repos):

| Name | Wert | Secured |
| --- | --- | --- |
| `BUZZER_TOPIC` | das Topic aus Schritt 1 | ja |

### 4. Pipeline erweitern

Im Deploy-Step einen `after-script`-Block ergänzen
(vollständiges Beispiel: [pipeline/bitbucket-pipelines.example.yml](../pipeline/bitbucket-pipelines.example.yml)):

```yaml
after-script:
  - |
    if [ "$BITBUCKET_EXIT_CODE" -eq 0 ]; then STATUS=success; else STATUS=failure; fi
    curl -s -m 10 -d "$STATUS" "https://ntfy.sh/$BUZZER_TOPIC" > /dev/null || true
```

### 5. Testen

```sh
BUZZER_TOPIC=buzzer-... ./scripts/trigger.sh          # Erfolg
BUZZER_TOPIC=buzzer-... ./scripts/trigger.sh failure  # Fehlschlag
```

## Nachrichten

| Nachricht | Sound |
| --- | --- |
| `success`, `successful`, `deployed` | `PIPELINE_SUCCESS_TRACK` (Standard: zufälliges Knopf-Lied) |
| `failure`, `failed`, `error` | `PIPELINE_FAILURE_TRACK` (Standard: `0004.mp3`) |
| eine Zahl, z. B. `2` | genau dieses Lied (`0002.mp3`) |
| alles andere | zufälliges Knopf-Lied |

Die Zuordnung steht in `config.h`. Für den Fehler-Sound `0004.mp3` auf die SD-Karte legen,
z. B. eine „Sad Trombone“.

## Gut zu wissen

- **WLAN:** Der ESP32 kann nur 2,4 GHz und WPA2-Personal. Firmen-WLAN mit Benutzername
  und Passwort (WPA2-Enterprise) geht nicht – dann ein Gäste- oder IoT-WLAN nehmen.
- **Firewall:** ausgehend HTTPS (443) zu `ntfy.sh` muss erlaubt sein.
- **Öffentlicher Server:** ntfy.sh ist öffentlich und gratis, Topics sind nur durch ihren
  Namen geschützt. Wer mehr Kontrolle will, betreibt ntfy selbst (ein Docker-Container)
  und trägt den eigenen Host als `NTFY_HOST` ein.
- **Verpasste Nachrichten:** Ist der Buzzer gerade offline, wird ein Deployment in dieser
  Zeit nicht nachgespielt. Gewollt – niemand will morgens zehn Jingles hintereinander.
- **Ohne `secrets.h`** läuft der Buzzer weiter nur mit dem Knopf.
