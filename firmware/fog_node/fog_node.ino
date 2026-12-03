// DMX fog and haze node for ESP32 DevKit (Arduino core). No extra libraries.
#include <WiFi.h>
#include <WebServer.h>
#include "fog.h"
#include "link.h"
#include "page.h"
#include "secrets.h"

static_assert(sizeof(AP_PASSWORD) > 8, "Wi-Fi password needs at least 8 characters");
static_assert(__builtin_strcmp(AP_PASSWORD, "change-me") != 0, "Change the example password in secrets.h");

constexpr int DMX_TX = 17;       // to the DI pin of an isolated RS-485 module
constexpr int ARM_PIN = 27;      // switch to GND: closed = armed, broken wire = safe
constexpr int FOG_CHANNEL = 1;   // match your machine's DMX address
constexpr int FAN_CHANNEL = 2;

WebServer server(80);
Link control;
Fog fog;
uint8_t frame[513];

bool switchOn() { return digitalRead(ARM_PIN) == LOW; }

void safeState() {
  control.stop();
  fog.stop(millis());
}

void update() {
  const uint32_t now = millis();
  control.tick(switchOn(), now);
  if (!control.armed) fog.stop(now);
  fog.tick(now);
}

void sendDmx() {
  buildFrame(frame, control.armed, fog, FOG_CHANNEL, FAN_CHANNEL);
  Serial1.flush();
  Serial1.updateBaudRate(90000);   // a zero byte at this speed makes the DMX break
  Serial1.write((uint8_t)0);
  Serial1.flush();
  Serial1.updateBaudRate(250000);
  Serial1.write(frame, sizeof(frame));
}

void reply(int code = 200, uint32_t token = 0) {
  char json[200];
  snprintf(json, sizeof(json),
           "{\"switch\":%s,\"armed\":%s,\"bursting\":%s,\"running\":%s,\"fan\":%u,\"token\":%lu}",
           switchOn() ? "true" : "false", control.armed ? "true" : "false",
           fog.bursting ? "true" : "false", fog.running ? "true" : "false",
           fog.fan, (unsigned long)token);
  server.send(code, "application/json", json);
}

// A custom header cannot be sent by another website without permission.
bool fromPage() {
  if (server.header("X-FX") == "1") return true;
  server.send(403, "text/plain", "Forbidden");
  return false;
}
uint32_t token() { return strtoul(server.arg("token").c_str(), nullptr, 10); }
long number(const char *name) { return server.hasArg(name) ? server.arg(name).toInt() : -1; }

void setup() {
  pinMode(ARM_PIN, INPUT_PULLUP);
  Serial1.begin(250000, SERIAL_8N2, -1, DMX_TX);
  WiFi.softAP(AP_NAME, AP_PASSWORD);

  server.on("/", HTTP_GET, [] { server.send(200, "text/html", PAGE); });
  server.on("/api/state", HTTP_GET, [] { reply(); });
  server.on("/api/arm", HTTP_POST, [] {
    if (!fromPage()) return;
    const uint32_t fresh = esp_random() | 1;
    update();
    if (control.arm(switchOn(), millis(), fresh)) reply(200, fresh);
    else reply(409);
  });
  server.on("/api/stop", HTTP_POST, [] {   // anyone on the network may stop
    if (!fromPage()) return;
    safeState();
    reply();
  });
  server.on("/api/beat", HTTP_POST, [] {
    if (!fromPage()) return;
    update();
    reply(control.beat(token(), millis()) ? 200 : 409);
  });
  server.on("/api/burst", HTTP_POST, [] {
    if (!fromPage()) return;
    update();
    const long length = number("length"), every = number("every"), level = number("level");
    const bool ok = control.owns(token()) && length > 0 && every >= 0 && level >= 0 && level <= 100 &&
                    fog.start(millis(), length, every, level);
    reply(ok ? 200 : 409);
  });
  server.on("/api/fan", HTTP_POST, [] {
    if (!fromPage()) return;
    update();
    const long level = number("level");
    const bool ok = control.owns(token()) && level >= 0 && level <= 100;
    if (ok) fog.fan = level;
    reply(ok ? 200 : 409);
  });
  server.on("/api/end", HTTP_POST, [] {    // end bursts, stay armed
    if (!fromPage()) return;
    const bool ok = control.owns(token());
    if (ok) { const uint8_t fan = fog.fan; fog.stop(millis()); fog.fan = fan; }
    reply(ok ? 200 : 409);
  });
  const char *headers[] = {"X-FX"};
  server.collectHeaders(headers, 1);
  server.begin();
  enableLoopWDT();                  // reboot into the safe state if the loop hangs
}

void loop() {
  server.handleClient();
  update();
  static uint32_t last = 0;
  if (millis() - last >= 30) {      // about 33 DMX frames a second
    last = millis();
    sendDmx();
  }
}
