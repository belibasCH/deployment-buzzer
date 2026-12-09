#!/usr/bin/env sh
# Buzzer von Hand auslösen, z. B. zum Testen.
#   BUZZER_TOPIC=buzzer-abc123 ./scripts/trigger.sh            -> success
#   BUZZER_TOPIC=buzzer-abc123 ./scripts/trigger.sh failure    -> Fehler-Sound
#   BUZZER_TOPIC=buzzer-abc123 ./scripts/trigger.sh 2          -> Lied 0002.mp3
set -eu

: "${BUZZER_TOPIC:?BUZZER_TOPIC setzen}"
HOST="${NTFY_HOST:-ntfy.sh}"
MESSAGE="${1:-success}"

curl -s -m 10 -d "$MESSAGE" "https://$HOST/$BUZZER_TOPIC" > /dev/null
echo "Gesendet: $MESSAGE"
