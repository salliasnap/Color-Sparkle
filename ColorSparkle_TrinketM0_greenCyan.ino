#include <Adafruit_NeoPixel.h>
// to speak to the idiot tha coded this:
//https://chatgpt.com/share/687b31b8-3e0c-8010-a5e4-e26039a3cd46//
// ===== USER CONFIGURABLE VARIABLES =====
const int NUM_LEDS = 60;
const int DATA_PIN = 4;

const uint8_t MIN_BRIGHTNESS = 0;
const uint8_t MAX_BRIGHTNESS = 100;

const float START_HUE = 50.0;
const float END_HUE = 240.0;

const float START_SAT = 0.7;
const float END_SAT = 1.0;

const int FRAME_DELAY = 10;      // ms per loop frame
const int MIN_BLINK_TIME = 100; // ms
const int MAX_BLINK_TIME = 1000; // ms
const int OFF_DELAY = 2000;      // ms delay after fading off

Adafruit_NeoPixel strip(NUM_LEDS, DATA_PIN, NEO_GRB + NEO_KHZ800);

struct PixelFade {
  float brightness;
  float direction;
  float hue;
  float saturation;
  float speed;       // Brightness per frame
  bool isWaiting;    // Is in pause state
  unsigned long waitStart;  // millis() timestamp
};

PixelFade pixels[NUM_LEDS];

void setup() {
  strip.begin();
  strip.show();

  for (int i = 0; i < NUM_LEDS; i++) {
    float position = (float)i / (NUM_LEDS - 1);
    pixels[i].hue = START_HUE + position * (END_HUE - START_HUE);
    pixels[i].saturation = START_SAT + position * (END_SAT - START_SAT);
    pixels[i].brightness = random(MIN_BRIGHTNESS, MAX_BRIGHTNESS);
    pixels[i].direction = random(2) == 0 ? -1 : 1;
    pixels[i].isWaiting = false;
    pixels[i].waitStart = 0;

    int blinkTime = random(MIN_BLINK_TIME, MAX_BLINK_TIME + 1);
    int steps = blinkTime / FRAME_DELAY;
    pixels[i].speed = (MAX_BRIGHTNESS - MIN_BRIGHTNESS) / (float)steps;
  }
}

void loop() {
  unsigned long now = millis();

  for (int i = 0; i < NUM_LEDS; i++) {
    PixelFade &p = pixels[i];

    // If waiting, check if delay time passed
    if (p.isWaiting) {
      if (now - p.waitStart >= OFF_DELAY) {
        p.isWaiting = false;
        p.direction = 1; // Start fading in again
      } else {
        // Stay off
        strip.setPixelColor(i, 0);
        continue;
      }
    }

    p.brightness += p.direction * p.speed;

    // Hit limits
    if (p.brightness >= MAX_BRIGHTNESS) {
      p.direction = -1;
    } else if (p.brightness <= MIN_BRIGHTNESS) {
      p.brightness = MIN_BRIGHTNESS;
      p.isWaiting = true;
      p.waitStart = now;
      continue;
    }

    p.brightness = constrain(p.brightness, MIN_BRIGHTNESS, MAX_BRIGHTNESS);
    uint32_t color = HSVtoRGB(p.hue, p.saturation, p.brightness / 255.0);
    strip.setPixelColor(i, color);
  }

  strip.show();
  delay(FRAME_DELAY);
}

// ===== HSV TO RGB =====
uint32_t HSVtoRGB(float h, float s, float v) {
  float c = v * s;
  float x = c * (1 - abs(fmod(h / 60.0, 2) - 1));
  float m = v - c;
  float r, g, b;

  if (h < 60)      { r = c; g = x; b = 0; }
  else if (h < 120){ r = x; g = c; b = 0; }
  else if (h < 180){ r = 0; g = c; b = x; }
  else if (h < 240){ r = 0; g = x; b = c; }
  else if (h < 300){ r = x; g = 0; b = c; }
  else             { r = c; g = 0; b = x; }

  return strip.Color((r + m) * 255, (g + m) * 255, (b + m) * 255);
}
