#include <Arduino.h>
#include <WiFi101.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <string.h>

#include "credentials.h"
#include "visuals.h"
#include "mqtt_ha.h"

namespace {
  const char* CLIENT_ID   = "feather-led-strip";
  const char* TOPIC_CFG   = "homeassistant/light/led_strip/config";
  const char* TOPIC_STATE = "led_strip/state";
  const char* TOPIC_CMD   = "led_strip/set";
  const char* TOPIC_AVAIL = "led_strip/availability";

  const unsigned long RECONNECT_INTERVAL = 5000;

  WiFiClient mqttWifiClient;
  PubSubClient mqttClient(mqttWifiClient);
  unsigned long lastReconnectAttempt = 0;

  // Tracked state for Home Assistant sync
  bool isOn = false;
  uint8_t currentBrightness = 255;
  uint8_t currentR = 255;
  uint8_t currentG = 244;
  uint8_t currentB = 224;
  const char* currentEffect = "Solid";

  uint32_t packColor(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  }

  void publishState() {
    if (!mqttClient.connected()) return;

    JsonDocument doc;
    doc["state"] = isOn ? "ON" : "OFF";
    doc["brightness"] = currentBrightness;
    doc["color_mode"] = "rgb";
    doc["effect"] = currentEffect;

    JsonObject color = doc["color"].to<JsonObject>();
    color["r"] = currentR;
    color["g"] = currentG;
    color["b"] = currentB;

    char payload[256];
    serializeJson(doc, payload, sizeof(payload));
    mqttClient.publish(TOPIC_STATE, payload, true);
  }

  void publishDiscovery() {
    JsonDocument doc;
    doc["name"] = "LED Strip";
    doc["unique_id"] = "feather_m0_led_strip";
    doc["schema"] = "json";
    doc["command_topic"] = TOPIC_CMD;
    doc["state_topic"] = TOPIC_STATE;
    doc["availability_topic"] = TOPIC_AVAIL;
    doc["payload_available"] = "online";
    doc["payload_not_available"] = "offline";
    doc["brightness"] = true;

    JsonArray modes = doc["supported_color_modes"].to<JsonArray>();
    modes.add("rgb");

    doc["effect"] = true;
    JsonArray effects = doc["effect_list"].to<JsonArray>();
    effects.add("Solid");
    effects.add("Flame");
    effects.add("Aurora");

    JsonObject device = doc["device"].to<JsonObject>();
    JsonArray ids = device["identifiers"].to<JsonArray>();
    ids.add("feather_m0_led_strip");
    device["name"] = "LED Strip Controller";
    device["manufacturer"] = "Adafruit";
    device["model"] = "Feather M0 WiFi";

    char payload[768];
    serializeJson(doc, payload, sizeof(payload));
    mqttClient.publish(TOPIC_CFG, payload, true);
  }

  void onMqttMessage(char* topic, byte* payload, unsigned int length) {
    Serial.print("MQTT [");
    Serial.print(topic);
    Serial.print("]: ");
    Serial.write(payload, length);
    Serial.println();

    if (strcmp(topic, TOPIC_CMD) != 0) return;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
      Serial.print("MQTT JSON parse error: ");
      Serial.println(err.c_str());
      return;
    }

    const char* state = doc["state"];
    if (state && strcmp(state, "OFF") == 0) {
      isOn = false;
      clearStrip();
      publishState();
      return;
    }

    bool wasOff = !isOn;
    isOn = true;

    bool hasBrightness = doc["brightness"].is<int>();
    if (hasBrightness) {
      currentBrightness = doc["brightness"];
    }

    if (doc["color"].is<JsonObject>()) {
      currentR = doc["color"]["r"] | currentR;
      currentG = doc["color"]["g"] | currentG;
      currentB = doc["color"]["b"] | currentB;
      currentEffect = "Solid";
      setStripBrightness(currentBrightness);
      setSolidColor(packColor(currentR, currentG, currentB));
    } else if (doc["effect"].is<const char*>()) {
      const char* eff = doc["effect"];
      if (strcmp(eff, "Flame") == 0) {
        currentEffect = "Flame";
        currentBrightness = 255;
        startFire(0x80, 0x80, 0xc0);
      } else if (strcmp(eff, "Aurora") == 0) {
        currentEffect = "Aurora";
        currentBrightness = 255;
        startAurora(0x40, 0x20, 0x00ff80, 0x0040ff);
      } else {
        currentEffect = "Solid";
        setStripBrightness(currentBrightness);
        setSolidColor(packColor(currentR, currentG, currentB));
      }
    } else if (wasOff || !hasBrightness) {
      // Restore last mode when turning ON
      if (strcmp(currentEffect, "Flame") == 0) {
        currentBrightness = 255;
        startFire(0x80, 0x80, 0xc0);
      } else if (strcmp(currentEffect, "Aurora") == 0) {
        currentBrightness = 255;
        startAurora(0x40, 0x20, 0x00ff80, 0x0040ff);
      } else {
        setStripBrightness(currentBrightness);
        setSolidColor(packColor(currentR, currentG, currentB));
      }
    } else if (hasBrightness) {
      setStripBrightness(currentBrightness);
    }

    publishState();
  }

  void reconnectMqtt() {
    if (WiFi.status() != WL_CONNECTED) return;

    Serial.print("Connecting to MQTT broker...");
    if (mqttClient.connect(CLIENT_ID, mqttUser, mqttPassword, TOPIC_AVAIL, 0, true, "offline")) {
      Serial.println("connected.");
      mqttClient.publish(TOPIC_AVAIL, "online", true);
      publishDiscovery();
      publishState();
      mqttClient.subscribe(TOPIC_CMD);
    } else {
      Serial.print("failed, rc=");
      Serial.println(mqttClient.state());
    }
  }
}

void initMqtt() {
  mqttClient.setServer(mqttBroker, mqttPort);
  mqttClient.setCallback(onMqttMessage);
  mqttClient.setBufferSize(1024); // Required for HA discovery JSON
  reconnectMqtt();
}

void handleMqtt() {
  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt >= RECONNECT_INTERVAL) {
      lastReconnectAttempt = now;
      reconnectMqtt();
    }
    return;
  }
  mqttClient.loop();
}

void mqttNotifyOff() {
  isOn = false;
  publishState();
}

void mqttNotifySolid(uint32_t color) {
  isOn = true;
  currentBrightness = 255;
  currentR = (color >> 16) & 0xFF;
  currentG = (color >> 8) & 0xFF;
  currentB = color & 0xFF;
  currentEffect = "Solid";
  publishState();
}

void mqttNotifyEffect(const char* effectName) {
  isOn = true;
  currentBrightness = 255;
  currentEffect = effectName;
  publishState();
}

void mqttNotifyBrightness(uint8_t brightness) {
  currentBrightness = brightness;
  publishState();
}

