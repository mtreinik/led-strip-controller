#pragma once
#include <stdint.h>

void initMqtt();
void handleMqtt();

// Call these from web_server.cpp so HTTP UI changes sync to Home Assistant
void mqttNotifyOff();
void mqttNotifySolid(uint32_t color);
void mqttNotifyEffect(const char* effectName);
void mqttNotifyBrightness(uint8_t brightness);
