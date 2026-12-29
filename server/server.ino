/*
 * Web Server for controlling a color LED strip
 *
 * Circuit:
 * - WiFi shield attached
 * - LED data at pin 5 and clock at pin 6
 * 
 * Author: Mikko Reinikainen <mikko.reinikainen@iki.fi> 
 */

 
#include "device.h"
#include "visuals.h"
#include "web_server.h"

void setup() {
  initVisuals();
  initDevice();
  initWebServer();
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
  updateVisuals();
}