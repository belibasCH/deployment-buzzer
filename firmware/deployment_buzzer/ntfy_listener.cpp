#include "ntfy_listener.h"

// ntfy schickt alle 45 s ein keepalive. Kommt länger nichts, neu verbinden.
static constexpr unsigned long READ_TIMEOUT_MS = 120000;
static constexpr unsigned long MIN_BACKOFF_MS  = 2000;
static constexpr unsigned long MAX_BACKOFF_MS  = 60000;
static constexpr size_t        MAX_LINE        = 1024;

void NtfyListener::begin(const char* host, const char* topic, Handler handler) {
  host_ = host;
  topic_ = topic;
  handler_ = handler;
  // TLS ohne Zertifikatsprüfung: Ein Angreifer im Netz könnte höchstens
  // einen Sound auslösen. Für strengere Umgebungen client_.setCACert(...)
  // mit dem Root-Zertifikat des ntfy-Servers verwenden.
  client_.setInsecure();
}

void NtfyListener::connect() {
  if ((long)(millis() - nextAttempt_) < 0) return;

  Serial.printf("ntfy: verbinde mit https://%s/%s\n", host_, topic_);
  if (!client_.connect(host_, 443)) {
    scheduleReconnect("Verbindung fehlgeschlagen");
    return;
  }

  client_.printf(
      "GET /%s/json HTTP/1.1\r\n"
      "Host: %s\r\n"
      "User-Agent: deployment-buzzer\r\n"
      "Accept: application/x-ndjson\r\n"
      "Connection: keep-alive\r\n\r\n",
      topic_, host_);

  state_ = State::Streaming;
  buffer_ = "";
  lastData_ = millis();
}

void NtfyListener::scheduleReconnect(const char* reason) {
  Serial.printf("ntfy: %s, neuer Versuch in %lu s\n", reason, backoff_ / 1000);
  client_.stop();
  state_ = State::Idle;
  nextAttempt_ = millis() + backoff_;
  backoff_ = min(backoff_ * 2, MAX_BACKOFF_MS);
}

void NtfyListener::loop() {
  if (!handler_) return;

  if (WiFi.status() != WL_CONNECTED) {
    if (state_ == State::Streaming) {
      client_.stop();
      state_ = State::Idle;
    }
    return;
  }

  if (state_ == State::Idle) {
    connect();
    return;
  }

  if (!client_.connected()) {
    scheduleReconnect("Verbindung getrennt");
    return;
  }

  while (client_.available()) {
    char c = client_.read();
    lastData_ = millis();
    if (c == '\n') {
      buffer_.trim();
      if (buffer_.length()) handleLine(buffer_);
      buffer_ = "";
      if (state_ != State::Streaming) return;
    } else if (buffer_.length() < MAX_LINE) {
      buffer_ += c;
    }
  }

  if (millis() - lastData_ > READ_TIMEOUT_MS) {
    scheduleReconnect("keine Daten (Timeout)");
  }
}

void NtfyListener::handleLine(const String& line) {
  // Statuszeile prüfen
  if (line.startsWith("HTTP/")) {
    if (line.indexOf(" 200") < 0) {
      Serial.println("ntfy: " + line);
      scheduleReconnect("HTTP-Fehler");
    }
    return;
  }

  // Header und Chunk-Längen ignorieren, nur JSON-Zeilen auswerten
  if (!line.startsWith("{")) return;

  String event = extractField(line, "event");
  if (event == "open") {
    Serial.println("ntfy: verbunden, warte auf Pipeline");
    backoff_ = MIN_BACKOFF_MS;
    return;
  }
  if (event != "message") return;  // keepalive usw.

  handler_(extractField(line, "message"));
}

String NtfyListener::extractField(const String& json, const char* key) {
  String pattern = String("\"") + key + "\":\"";
  int start = json.indexOf(pattern);
  if (start < 0) return "";
  start += pattern.length();

  String out;
  for (int i = start; i < (int)json.length(); i++) {
    char c = json[i];
    if (c == '\\' && i + 1 < (int)json.length()) {
      out += json[++i];
      continue;
    }
    if (c == '"') break;
    out += c;
  }
  return out;
}
