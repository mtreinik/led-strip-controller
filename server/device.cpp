#include <Arduino.h>
#include <SPI.h>
#include <WiFi101.h>

#include "config.h"
#include "credentials.h"
#include "device.h"

namespace {
  const unsigned long WIFI_CHECK_INTERVAL = 30000; // 30 seconds
  unsigned long lastWiFiCheck = 0;
}

void initDevice() {
  WiFi.setPins(WIFI_CS_PIN, WIFI_IRQ_PIN, WIFI_RST_PIN, WIFI_EN_PIN);

  Serial.begin(9600);
  pinMode(LED_STATUS_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);

  if (WiFi.status() == WL_NO_SHIELD) {
    Serial.println("WiFi shield not present");
    while (true);
  }

  int status = WL_IDLE_STATUS;
  while (status != WL_CONNECTED) {
    Serial.print("Attempting to connect to Network named: ");
    Serial.println(wifiSSID);
    status = WiFi.begin(wifiSSID, wifiPassword);
    delay(10000);
  }

  printWiFiStatus();
  lastWiFiCheck = millis();
}

bool checkWiFiConnection() {
  unsigned long now = millis();
  if (now - lastWiFiCheck < WIFI_CHECK_INTERVAL) {
    return false;
  }
  lastWiFiCheck = now;

  if (WiFi.status() == WL_CONNECTED) {
    return false;
  }

  Serial.println("WiFi connection lost. Attempting to reconnect...");
  WiFi.end();
  int status = WiFi.begin(wifiSSID, wifiPassword);

  if (status == WL_CONNECTED) {
    Serial.println("WiFi reconnected.");
    printWiFiStatus();
    return true;
  }

  Serial.println("WiFi reconnect failed; will retry in 30s.");
  return false;
}

void printWiFiStatus() {
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  Serial.print("Signal strength (RSSI): ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
}