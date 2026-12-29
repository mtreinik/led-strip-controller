#pragma once
#include <stdint.h>

void initVisuals();
void updateVisuals();

// Static commands
void clearStrip();
void setSolidColor(uint32_t color);
void setSinglePixel(int position, uint32_t color);
void setPixelArray(const uint32_t* colors, int count);
void showGradient(int startPos, int endPos, uint32_t startColor, uint32_t endColor);

// Animated modes
void startSprite(uint32_t background, int size, uint8_t startPos, int speed, const uint32_t* pixels);
void startFire(int fuelAmount, int fuelProbability, int dampingAmount);
void startAurora(int32_t speed, int32_t centering, int32_t colorHot, int32_t colorCold);
void setStripBrightness(uint8_t brightness);
