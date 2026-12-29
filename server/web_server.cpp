#include <Arduino.h>
#include <WiFi101.h>
#include <string.h>

#include "config.h"
#include "hex.h"
#include "visuals.h"
#include "web_server.h"
#include "web_ui.h"
#include "icon.h"
#include "mqtt_ha.h"

namespace {
  WiFiServer server(SERVER_PORT);
  uint8_t currentLine[MAX_LINE_LENGTH + 1];
  char buf[MAX_LINE_LENGTH + 1] = {};
  uint32_t colorScratch[NUMPIXELS];
  String ledStatus = "OK";

  void sendPng(WiFiClient& client, const uint8_t* data, size_t len) {
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: image/png");
    client.print("Content-Length: ");
    client.println(len);
    client.println("Cache-Control: public, max-age=86400");
    client.println("Connection: close");
    client.println();

    const size_t chunkSize = 512;
    for (size_t offset = 0; offset < len; offset += chunkSize) {
      size_t toSend = min(chunkSize, len - offset);
      client.write(data + offset, toSend);
    }
  }

  void sendHtml(WiFiClient& client, const char* html) {
    size_t len = strlen(html);

    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html; charset=utf-8");
    client.print("Content-Length: ");
    client.println(len);
    client.println("Connection: close");
    client.println();

    const size_t chunkSize = 512;
    for (size_t offset = 0; offset < len; offset += chunkSize) {
      size_t toSend = min(chunkSize, len - offset);
      client.write(reinterpret_cast<const uint8_t*>(html + offset), toSend);
    }
  }

  void processLedCommand(uint8_t line[]) {
if (line[5] != '?') return;

    int pos = 6;
    uint8_t command = line[pos++];
    uint32_t solidColor;

    if (command != 'd') {
      setStripBrightness(255);
    }

    switch (command) {
      case 'd': {
        ledStatus = "OK: command d";
        uint8_t brightness = getHexByte(pos, line);
        setStripBrightness(brightness);
        mqttNotifyBrightness(brightness);
        break;
      }
      case 'c':
        ledStatus = "OK: command c";
        clearStrip();
        mqttNotifyOff();
        break;
      case 's':
        ledStatus = "OK: command s";
        solidColor = getHexColor(pos, line);
        setSolidColor(solidColor);
        mqttNotifySolid(solidColor);
        break;
      case 'p': {
        ledStatus = "OK: command p";
        int pixelPosition = getHexByte(pos, line);
        uint32_t color = getHexColor(pos, line);
        setSinglePixel(pixelPosition, color);
        break;
      }
      case 'a': {
        ledStatus = "OK: command a";
        uint8_t arraySize = getHexByte(pos, line);
        int limit = min((int)arraySize, NUMPIXELS);
        for (int i = 0; i < limit; i++) {
          colorScratch[i] = getHexColor(pos, line);
        }
        setPixelArray(colorScratch, limit);
        break;
      }
      case 'm': {
        ledStatus = "OK: command m";
        uint32_t bg = getHexColor(pos, line);
        int size = min((int)getHexByte(pos, line), NUMPIXELS);
        uint8_t startPos = getHexByte(pos, line);
        int speed = getHexByte(pos, line) - 128;
        for (int i = 0; i < size; i++) {
          colorScratch[i] = getHexColor(pos, line);
        }
        startSprite(bg, size, startPos, speed, colorScratch);
        break;
      }
      case 'g': {
        ledStatus = "OK: command g";
        int startPos = getHexByte(pos, line);
        int endPos = getHexByte(pos, line);
        uint32_t startColor = getHexColor(pos, line);
        uint32_t endColor = getHexColor(pos, line);
        showGradient(startPos, endPos, startColor, endColor);
        break;
      }
      case 'f': {
        ledStatus = "OK: command f";
        int fuelAmount = getHexByte(pos, line);
        int fuelProb = getHexByte(pos, line);
        int damping = getHexByte(pos, line);
        startFire(fuelAmount, fuelProb, damping);
        mqttNotifyEffect("Flame");
        break;
      }
      case 'b': {
        ledStatus = "OK: command b";
        int32_t speed = getHexByte(pos, line);
        int32_t centering = getHexByte(pos, line);
        int32_t hot = getHexColor(pos, line);
        int32_t cold = getHexColor(pos, line);
        startAurora(speed, centering, hot, cold);
        mqttNotifyEffect("Aurora");
        break;
      }
      default:
        ledStatus = "Unknown command";
        Serial.println("Unknown command");
        Serial.println(command);
    }
  }
}

void initWebServer() {
  server.begin();
}

void handleWebServer() {
  WiFiClient client = server.available();
  if (!client || !client.connected()) return;

  Serial.println("new client");
  int bytesRead = 0;
  unsigned long timeoutMillis = millis() + HTTP_TIMEOUT;
  bool foundNewline = false;
  bool timeout = false;

  while (client.connected() && bytesRead < MAX_LINE_LENGTH && !foundNewline && !timeout) {
    if (millis() > timeoutMillis) {
      timeout = true;
    } else if (client.available()) {
      char c = client.read();
      if (c == '\n') {
        foundNewline = true;
        break;
      }
      currentLine[bytesRead++] = c;
    }
  }

  if (timeout) {
    client.stop();
    Serial.println("client disconnected due to timeout");
    return;
  }

  client.flush();
  currentLine[bytesRead++] = '\0';

  memcpy(buf, currentLine, bytesRead);
  String printableLine = String(buf);
  Serial.print("processing line: ");
  Serial.println(printableLine);

  if (printableLine.startsWith("GET /apple-touch-icon")) {
    sendPng(client, apple_touch_icon_png, apple_touch_icon_png_len);
  } else if (printableLine.startsWith("GET /favicon.ico")) {
    client.println("HTTP/1.1 204 No Content");
    client.println("Connection: close");
    client.println();
  } else if (printableLine.startsWith("GET / ")) {
    sendHtml(client, INDEX_HTML);
  } else {
    processLedCommand(currentLine);

    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/plain");
    client.println("Access-Control-Allow-Origin: *");
    client.println("Connection: close");
    client.println();
    client.println(ledStatus);
  }

  client.stop();
  Serial.println("client disconnected");
}