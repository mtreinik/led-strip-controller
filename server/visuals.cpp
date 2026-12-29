#include <Arduino.h>
#include <Adafruit_DotStar.h>
#include <string.h>

#include "config.h"
#include "color.h"
#include "visuals.h"

namespace {
  Adafruit_DotStar strip(NUMPIXELS, DATAPIN, CLOCKPIN, DOTSTAR_BGR);

  enum VisualMode { MODE_STATIC, MODE_SPRITE, MODE_FIRE, MODE_AURORA };
  VisualMode currentMode = MODE_STATIC;
  unsigned long millisBefore = 0;

  // Sprite state
  const int SUBPIXEL_SHIFT = 12;
  const int SUBPIXEL_MASK = 0xfff;
  uint32_t sprite[NUMPIXELS];
  int spriteSize = 0;
  uint32_t spriteBackground = 0x000000;
  uint32_t spritePosition = 0;
  int spriteSpeed = 0;

  // Fire state
  const int FIRE_FUEL_AMOUNT_MULTIPLIER = 32;
  const int FIRE_FUEL_PROBABILITY_DIVISOR = 32;
  const uint32_t BLACK = 0x000000;
  const uint32_t FIRE_COLD = 0x400000;
  const uint32_t FIRE_HOT = 0xff5000;
  int fireFuelAmount = 0;
  int fireFuelProbability = 0;
  int fireDampingAmount = 0;
  uint32_t fuel[NUMPIXELS] = { 0 };
  uint32_t nextFuel[NUMPIXELS] = { 0 };
  uint32_t fire[NUMPIXELS] = { 0 };
  uint32_t nextFire[NUMPIXELS] = { 0 };

  // Aurora state
  const int32_t AURORA_POSITION_DIVISOR = 2048;
  const uint32_t AURORA_COLOR_ALMOST_OFF = 0x000100;
  int32_t auroraSpeed = 0;
  int32_t auroraCentering = 0;
  int32_t auroraColorHot = 0;
  int32_t auroraColorCold = 0;
  int32_t auroraPosition = 0;
  int32_t auroraLeft = 0;
  int32_t auroraRight = 0;

  void drawGradient(int startPos, int endPos, uint32_t startColor, uint32_t endColor) {
    int gradientLength = endPos - startPos + 1;
    if (gradientLength <= 1) return;
    for (int i = 0; i < gradientLength; i++) {
      int endWeight = i * 255 / (gradientLength - 1);
      int startWeight = 255 - endWeight;
      uint32_t color = mixColors(startColor, endColor, startWeight, endWeight, 8);
      strip.setPixelColor((startPos + i) % NUMPIXELS, color);
    }
  }

  void updateFire(unsigned long deltaTime) {
    for (int i = 1; i < NUMPIXELS - 1; i++) {
      nextFuel[i] = (fuel[i - 1] + fuel[i] * 2 + fuel[i + 1]) / 4;
    }
    nextFuel[0] = (fuel[NUMPIXELS - 1] + fuel[0] * 2 + fuel[1]) / 4;
    nextFuel[NUMPIXELS - 1] = (fuel[NUMPIXELS - 2] + fuel[NUMPIXELS - 1] * 2 + fuel[0]) / 4;
    memcpy(fuel, nextFuel, NUMPIXELS * sizeof(uint32_t));

    if ((rand() % 256) < (int)(fireFuelProbability * deltaTime / FIRE_FUEL_PROBABILITY_DIVISOR)) {
      uint32_t fuelToAdd = FIRE_FUEL_AMOUNT_MULTIPLIER * fireFuelAmount * deltaTime;
      int position = rand();
      fuel[position % NUMPIXELS] += fuelToAdd / 2;
      fuel[(position + 1) % NUMPIXELS] += fuelToAdd;
      fuel[(position + 2) % NUMPIXELS] += fuelToAdd;
      fuel[(position + 3) % NUMPIXELS] += fuelToAdd / 2;
    }

    for (int i = 0; i < NUMPIXELS; i++) {
      if (fuel[i] > 0) {
        int maxFuel = min((uint32_t)255, fuel[i]);
        int useFuel = maxFuel > 0 ? (rand() % maxFuel) : 0;

        if (i == 0) {
          nextFire[i] = ((fire[i] + fire[i + 1]) * fireDampingAmount / 2 + useFuel * (255 - fireDampingAmount)) / 255;
        } else if (i == NUMPIXELS - 1) {
          nextFire[i] = ((fire[i - 1] + fire[i]) * fireDampingAmount / 2 + useFuel * (255 - fireDampingAmount)) / 255;
        } else {
          nextFire[i] = ((fire[i - 1] + fire[i] + fire[i + 1]) * fireDampingAmount / 3 + useFuel * (255 - fireDampingAmount)) / 255;
        }

        int flame = max(0, min(255, (int)nextFire[i]));
        uint32_t color = flame < 128
          ? mixColors(BLACK, FIRE_COLD, 127 - flame, flame, 8)
          : mixColors(FIRE_COLD, FIRE_HOT, 255 - flame, flame - 128, 8);
        strip.setPixelColor(i, color);
        fuel[i] -= useFuel;
      } else {
        strip.setPixelColor(i, BLACK);
      }
    }
    memcpy(fire, nextFire, NUMPIXELS * sizeof(uint32_t));
    strip.show();
  }

  

  void updateSprite(unsigned long deltaTime) {
    for (int i = 0; i < NUMPIXELS; i++) {
      strip.setPixelColor(i, spriteBackground);
    }
    int pixelPos = spritePosition >> SUBPIXEL_SHIFT;
    int subPos = spritePosition & SUBPIXEL_MASK;
    int subRest = SUBPIXEL_MASK - subPos;

    strip.setPixelColor(pixelPos % NUMPIXELS,
      mixColors(spriteBackground, sprite[0], subPos, subRest, SUBPIXEL_SHIFT));

    for (int i = 1; i < spriteSize; i++) {
      strip.setPixelColor((pixelPos + i) % NUMPIXELS,
        mixColors(sprite[i - 1], sprite[i], subPos, subRest, SUBPIXEL_SHIFT));
    }

    strip.setPixelColor((pixelPos + spriteSize) % NUMPIXELS,
      mixColors(sprite[spriteSize - 1], spriteBackground, subPos, subRest, SUBPIXEL_SHIFT));

    strip.show();
    spritePosition += spriteSpeed * deltaTime;
  }

  void updateAurora(unsigned long deltaTime) {
    int speedFactor = auroraSpeed * deltaTime;
    if (speedFactor > 0) {
      auroraPosition += (int32_t)(rand() % (speedFactor * 2) - speedFactor);
      auroraLeft += (int32_t)(rand() % (speedFactor * 2) - speedFactor);
      auroraRight += (int32_t)(rand() % (speedFactor * 2) - speedFactor);

      int auroraCenter = (auroraLeft + auroraRight) / AURORA_POSITION_DIVISOR;
      if (auroraCenter < -NUMPIXELS / 6) {
        auroraLeft += speedFactor * auroraCentering;
        auroraRight += speedFactor * auroraCentering;
      } else if (auroraCenter > NUMPIXELS / 6) {
        auroraLeft -= speedFactor * auroraCentering;
        auroraRight -= speedFactor * auroraCentering;
      }
    }

    if (auroraLeft > auroraRight) {
      int32_t temp = auroraLeft;
      auroraLeft = auroraRight;
      auroraRight = temp;
    }

    int32_t posMin = (auroraLeft * 3 + auroraRight) / 4;
    int32_t posMax = (auroraLeft + auroraRight * 3) / 4;
    auroraPosition = max(posMin, min(posMax, auroraPosition));

    int left = max(0, min(255, (int)(auroraLeft / AURORA_POSITION_DIVISOR + NUMPIXELS / 2 - 2)));
    int right = max(0, min(255, (int)(auroraRight / AURORA_POSITION_DIVISOR + NUMPIXELS / 2 + 2)));
    int pos = max(0, min(255, (int)(auroraPosition / AURORA_POSITION_DIVISOR + NUMPIXELS / 2)));
    int leftMid = (left + pos) / 2;
    int rightMid = (pos + right) / 2;

    for (int i = 0; i < left; i++) strip.setPixelColor(i, BLACK);
    drawGradient(left, leftMid, AURORA_COLOR_ALMOST_OFF, auroraColorCold);
    drawGradient(leftMid + 1, pos - 1, auroraColorCold, auroraColorHot);
    drawGradient(pos, rightMid - 1, auroraColorHot, auroraColorCold);
    drawGradient(rightMid, right, auroraColorCold, AURORA_COLOR_ALMOST_OFF);
    for (int i = right + 1; i < NUMPIXELS; i++) strip.setPixelColor(i, BLACK);

    strip.show();
  }
}

void initVisuals() {
  Serial.println("Initializing visuals");
  strip.begin();
  strip.show();
  millisBefore = millis();
  Serial.println("Visuals initialized");
}

void updateVisuals() {
  unsigned long millisNow = millis();
  unsigned long deltaTime = millisNow - millisBefore;
  millisBefore = millisNow;

  switch (currentMode) {
    case MODE_FIRE:   updateFire(deltaTime);   break;
    case MODE_SPRITE: updateSprite(deltaTime); break;
    case MODE_AURORA: updateAurora(deltaTime); break;
    case MODE_STATIC: break;
  }
}

void clearStrip() {
  currentMode = MODE_STATIC;
  strip.clear();
  strip.show();
}

void setSolidColor(uint32_t color) {
  currentMode = MODE_STATIC;
  for (int i = 0; i < NUMPIXELS; i++) strip.setPixelColor(i, color);
  strip.show();
}

void setSinglePixel(int position, uint32_t color) {
  currentMode = MODE_STATIC;
  strip.setPixelColor(position, color);
  strip.show();
}

void setPixelArray(const uint32_t* colors, int count) {
  currentMode = MODE_STATIC;
  int limit = min(count, NUMPIXELS);
  for (int i = 0; i < limit; i++) strip.setPixelColor(i, colors[i]);
  for (int i = limit; i < NUMPIXELS; i++) strip.setPixelColor(i, BLACK);
  strip.show();
}

void showGradient(int startPos, int endPos, uint32_t startColor, uint32_t endColor) {
  currentMode = MODE_STATIC;
  drawGradient(startPos, endPos, startColor, endColor);
  strip.show();
}

void startSprite(uint32_t background, int size, uint8_t startPos, int speed, const uint32_t* pixels) {
  strip.setBrightness(255);
  spriteBackground = background;
  spriteSize = min(size, NUMPIXELS);
  spritePosition = (uint32_t)startPos << SUBPIXEL_SHIFT;
  spriteSpeed = speed;
  memcpy(sprite, pixels, spriteSize * sizeof(uint32_t));
  currentMode = MODE_SPRITE;
}

void startFire(int fuelAmount, int fuelProbability, int dampingAmount) {
  strip.setBrightness(255);
  fireFuelAmount = fuelAmount;
  fireFuelProbability = fuelProbability;
  fireDampingAmount = dampingAmount;
  memset(fire, 0, sizeof(fire));
  memset(fuel, 0, sizeof(fuel));
  currentMode = MODE_FIRE;
}

void startAurora(int32_t speed, int32_t centering, int32_t colorHot, int32_t colorCold) {
  strip.setBrightness(255);
  auroraSpeed = speed;
  auroraCentering = centering;
  auroraColorHot = colorHot;
  auroraColorCold = colorCold;
  auroraPosition = 0;
  auroraLeft = 0;
  auroraRight = 0;
  currentMode = MODE_AURORA;
}

void setStripBrightness(uint8_t brightness) {
  strip.setBrightness(brightness);
  strip.show();
}