#!/usr/bin/env sh
# Buzzer von Hand auslösen, z. B. zum Testen.
#   BUZZER_TOPIC=buzzer-abc123 ./scripts/trigger.sh
#   BUZZER_TOPIC=buzzer-abc123 ./scripts/trigger.sh "webshop||Anna Muster"   (repo|uuid|autor)
set -eu

: "${BUZZER_TOPIC:?BUZZER_TOPIC setzen}"
HOST="${NTFY_HOST:-ntfy.sh}"
MESSAGE="${1:-Test}"

curl -s -m 10 -d "$MESSAGE" "https://$HOST/$BUZZER_TOPIC" > /dev/null
echo "Gesendet: $MESSAGE"
