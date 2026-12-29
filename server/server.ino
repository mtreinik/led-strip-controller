#include "device.h"
#include "mqtt_ha.h"
#include "visuals.h"
#include "web_server.h"

void setup() {
  initVisuals();
  initDevice();
  initWebServer();
  initMqtt();
}

void loop() {
  static unsigned long lastBlink = 0;
  if (millis() - lastBlink >= 1000) {
    lastBlink = millis();
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }

  if (checkWiFiConnection()) {
    initWebServer();
  }

  handleWebServer();
  handleMqtt();
  updateVisuals();
}