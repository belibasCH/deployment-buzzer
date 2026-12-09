# Ansage und Lied beim Start der Bitbucket-Pipeline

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

Als **ersten Befehl im ersten Step** einfügen – dann läuft das Lied, sobald die Pipeline startet
(vollständiges Beispiel: [pipeline/bitbucket-pipelines.example.yml](../pipeline/bitbucket-pipelines.example.yml)):

```yaml
script:
  - curl -s -m 10 -d "$BITBUCKET_REPO_SLUG|$BITBUCKET_STEP_TRIGGERER_UUID|$(git log -1 --format=%an 2>/dev/null)" "https://ntfy.sh/$BUZZER_TOPIC" > /dev/null || true
  - ./build.sh
```

Hat die `bitbucket-pipelines.yml` mehrere Pipelines (default, branches, pull-requests),
den Befehl einmal mit `&buzzer` definieren und in den anderen mit `*buzzer` wiederverwenden
(siehe Beispiel).

Die Nachricht hat das Format `repo|bitbucket-uuid|git-autor`. Daraus macht der Buzzer die
Durchsage („Ich bitte um eure Aufmerksamkeit. … hat ein Deployment im Repository … gestartet.
Wir wünschen viel Erfolg.“) und spielt danach das Lied – Einrichtung: [voice.md](voice.md).
Ist Person oder Repo unbekannt, kommt die kurze Ansage „Ein Deployment wurde gestartet.
Wir wünschen viel Erfolg.“

### 5. Testen

```sh
BUZZER_TOPIC=buzzer-... ./scripts/trigger.sh                          # allgemeine Ansage
BUZZER_TOPIC=buzzer-... ./scripts/trigger.sh "webshop||Anna Muster"   # mit Repo und Person
```

## Gut zu wissen

- **WLAN:** Der ESP32 kann nur 2,4 GHz und WPA2-Personal. Firmen-WLAN mit Benutzername
  und Passwort (WPA2-Enterprise) geht nicht – dann ein Gäste- oder IoT-WLAN nehmen.
- **Firewall:** ausgehend HTTPS (443) zu `ntfy.sh` muss erlaubt sein.
- **Öffentlicher Server:** ntfy.sh ist öffentlich und gratis, Topics sind nur durch ihren
  Namen geschützt. Wer mehr Kontrolle will, betreibt ntfy selbst (ein Docker-Container)
  und trägt den eigenen Host als `NTFY_HOST` ein.
- **Verpasste Nachrichten:** Ist der Buzzer gerade offline, wird eine Pipeline in dieser
  Zeit nicht nachgespielt. Gewollt – niemand will morgens zehn Jingles hintereinander.
- **Viele Pipelines:** Starten mehrere Pipelines kurz hintereinander, beginnt das Lied jeweils neu.
- **Ohne `secrets.h`** läuft der Buzzer weiter nur mit dem Knopf.
