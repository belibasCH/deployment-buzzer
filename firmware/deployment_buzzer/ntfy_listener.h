#pragma once

// ---------------------------------------------------------------
// NtfyListener: hält eine Streaming-Verbindung zu einem ntfy-Topic
// offen und ruft bei jeder Nachricht einen Handler auf.
// Blockiert loop() nicht (ausser kurz beim Verbindungsaufbau).
// ---------------------------------------------------------------

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

class NtfyListener {
 public:
  using Handler = void (*)(const String& message);

  void begin(const char* host, const char* topic, Handler handler);
  void loop();
  bool isStreaming() const { return state_ == State::Streaming; }

 private:
  enum class State { Idle, Streaming };

  void connect();
  void scheduleReconnect(const char* reason);
  void handleLine(const String& line);
  static String extractField(const String& json, const char* key);

  WiFiClientSecure client_;
  const char* host_ = nullptr;
  const char* topic_ = nullptr;
  Handler handler_ = nullptr;
  State state_ = State::Idle;
  String buffer_;
  unsigned long lastData_ = 0;
  unsigned long nextAttempt_ = 0;
  unsigned long backoff_ = 2000;
};
