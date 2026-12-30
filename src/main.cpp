// Mochi (NOVA OS) v2.2 — Runnable Virtual Prototype Firmware
// Framework: Arduino-ESP32 Core 3.x (uses modern ESP_I2S.h & ledcAttach)
// Note: In Wokwi, ILI9341, microSD, buttons, touch proxy, and battery pot are simulated.
// Physical INMP441 & MAX98357A acoustic behavior requires real hardware testing.

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <ESP_I2S.h>
#include <math.h>
#include "config.h"

Adafruit_ILI9341 tft(TFT_CS, TFT_DC, TFT_RST);

// Dual independent I2S instances (ESP32 Core 3.x ESP_I2S API)
I2SClass i2sMic;   // RX (INMP441)
I2SClass i2sSpk;   // TX (MAX98357A)

enum Mood { MOOD_IDLE, MOOD_HAPPY, MOOD_SLEEPY, MOOD_LISTENING, MOOD_TALKING };
enum Screen { SCR_FACE, SCR_STATS, SCR_SETTINGS, SCR_DIAG };

static Mood currentMood = MOOD_IDLE;
static Screen currentScreen = SCR_FACE;
static uint8_t brightness = 200; // 0..255
static bool sdOk = false;
static uint64_t sdSizeMB = 0;
static int hunger = 78;
static int happiness = 85;
static int energy = 90;
static bool lastBtnSel = HIGH;
static bool lastBtnBack = HIGH;
static bool lastTouch = LOW;
static unsigned long lastAnimMs = 0;
static unsigned long lastBlinkMs = 0;
static unsigned long lastMoodMs = 0;
static unsigned long lastBatMs = 0;
static bool blinkState = false;
static float cachedVbat = 3.90f;
static int cachedPct = 70;
static long micLevel = 0;

void setBacklight(uint8_t duty) {
  brightness = duty;
  uint8_t out = TFT_BL_INVERTED ? (uint8_t)(255 - duty) : duty;
  ledcWrite(TFT_BL, out);
}

// Calibrated battery read using ESP32 eFuse Vref (analogReadMilliVolts)
float readBatteryVoltage() {
#if WOKWI_SIMULATION
  return WOKWI_SIM_BAT_VOLT;
#else
  uint32_t sumMv = 0;
  for (int i = 0; i < BAT_SAMPLES; i++) {
    sumMv += analogReadMilliVolts(BAT_ADC_PIN);
  }
  float avgMv = sumMv / (float)BAT_SAMPLES;
  return (avgMv / 1000.0f) * BAT_DIV_RATIO;
#endif
}

int voltageToPercent(float v) {
  float pct = (v - BAT_VOLT_EMPTY) / (BAT_VOLT_FULL - BAT_VOLT_EMPTY) * 100.0f;
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  return (int)(pct + 0.5f);
}

void initAudio() {
#if WOKWI_SIMULATION
  Serial.println("[SIM] I2S Mic (INMP441) & Amp (MAX98357A) disabled in WOKWI_SIMULATION mode");
  return;
#else
  // Short timeouts prevent blocking setup()/loop() in simulators without I2S DMA
  i2sMic.setTimeout(20);
  i2sSpk.setTimeout(50);

  // INMP441 Microphone (I2S RX, 16 kHz, 32-bit slot, Mono)
  i2sMic.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  if (!i2sMic.begin(I2S_MODE_STD, AUDIO_SAMPLE_RATE, I2S_DATA_BIT_WIDTH_32BIT,
                    I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println("[WARN] I2S Mic init failed (expected in simulators without INMP441)");
  } else {
    Serial.println("[PASS] I2S Mic (INMP441) ready on GPIOs 26/25/33");
  }

  // MAX98357A Speaker (I2S TX, 16 kHz, 16-bit, Mono) — DIN on GPIO 17
  i2sSpk.setPins(SPK_BCLK, SPK_LRC, SPK_DIN, -1);
  if (!i2sSpk.begin(I2S_MODE_STD, AUDIO_SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                    I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println("[WARN] I2S Speaker init failed");
  } else {
    Serial.println("[PASS] I2S Amp (MAX98357A) ready on GPIOs 27/14/17");
  }
#endif
}

void playTone(float freqHz, int durationMs, float vol = 0.25f) {
#if WOKWI_SIMULATION
  (void)freqHz;
  (void)durationMs;
  (void)vol;
  return;
#else
  if (vol > AUDIO_VOLUME_CAP) vol = AUDIO_VOLUME_CAP;
  int totalSamples = (AUDIO_SAMPLE_RATE * durationMs) / 1000;
  int16_t buf[128];
  int idx = 0;
  for (int i = 0; i < totalSamples; i++) {
    float s = sinf(2.0f * (float)M_PI * freqHz * i / AUDIO_SAMPLE_RATE);
    buf[idx++] = (int16_t)(s * 32767.0f * vol);
    if (idx == 128) {
      i2sSpk.write((uint8_t*)buf, sizeof(buf));
      idx = 0;
    }
  }
  if (idx > 0) {
    i2sSpk.write((uint8_t*)buf, idx * sizeof(int16_t));
  }
#endif
}

long sampleMicLevel() {
#if WOKWI_SIMULATION
  return 0;
#else
  int32_t samples[32];
  size_t nBytes = i2sMic.readBytes((char*)samples, sizeof(samples));
  int count = nBytes / sizeof(int32_t);
  long peak = 0;
  for (int i = 0; i < count; i++) {
    long v = labs(samples[i] >> 14);
    if (v > peak) peak = v;
  }
  return peak;
#endif
}

void drawStatusBar() {
  tft.fillRect(0, 0, 320, 26, ILI9341_NAVY);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(8, 9);
  tft.print("NOVA OS v2.2");

  tft.setCursor(115, 9);
  tft.setTextColor(sdOk ? ILI9341_GREEN : ILI9341_ORANGE);
  tft.print(sdOk ? "SD:OK" : "SD:--");

  // Battery icon + percentage
  tft.setCursor(218, 9);
  tft.setTextColor(cachedPct > 20 ? ILI9341_WHITE : ILI9341_RED);
  tft.printf("%.2fV %d%%", cachedVbat, cachedPct);
  tft.drawRect(290, 7, 22, 12, ILI9341_WHITE);
  tft.fillRect(312, 10, 3, 6, ILI9341_WHITE);
  int fillW = (cachedPct * 18) / 100;
  uint16_t col = cachedPct > 40 ? ILI9341_GREEN : (cachedPct > 20 ? ILI9341_YELLOW : ILI9341_RED);
  if (fillW > 0) tft.fillRect(292, 9, fillW, 8, col);
}

void drawFace() {
  tft.fillRect(0, 26, 320, 214, ILI9341_BLACK);
  uint16_t eyeColor = ILI9341_CYAN;
  const char* label = "IDLE";

  switch (currentMood) {
    case MOOD_HAPPY:     eyeColor = ILI9341_GREEN;  label = "HAPPY ^_^"; break;
    case MOOD_SLEEPY:    eyeColor = ILI9341_BLUE;   label = "SLEEPY -_-"; break;
    case MOOD_LISTENING: eyeColor = ILI9341_YELLOW; label = "LISTENING..."; break;
    case MOOD_TALKING:   eyeColor = ILI9341_MAGENTA;label = "TALKING!"; break;
    default:             eyeColor = ILI9341_CYAN;   label = "IDLE"; break;
  }

  // Eyes
  int lx = 105, rx = 215, ey = 108;
  if (blinkState || currentMood == MOOD_SLEEPY) {
    tft.fillRoundRect(lx - 26, ey - 4, 52, 8, 4, eyeColor);
    tft.fillRoundRect(rx - 26, ey - 4, 52, 8, 4, eyeColor);
  } else if (currentMood == MOOD_HAPPY) {
    tft.fillCircle(lx, ey + 6, 22, eyeColor);
    tft.fillCircle(lx, ey + 14, 22, ILI9341_BLACK);
    tft.fillCircle(rx, ey + 6, 22, eyeColor);
    tft.fillCircle(rx, ey + 14, 22, ILI9341_BLACK);
  } else {
    tft.fillRoundRect(lx - 22, ey - 28, 44, 56, 16, eyeColor);
    tft.fillRoundRect(rx - 22, ey - 28, 44, 56, 16, eyeColor);
    tft.fillCircle(lx - 6, ey - 10, 7, ILI9341_WHITE);
    tft.fillCircle(rx - 6, ey - 10, 7, ILI9341_WHITE);
  }

  // Mouth
  if (currentMood == MOOD_TALKING) {
    tft.fillRoundRect(138, 158, 44, 18, 8, eyeColor);
  } else if (currentMood == MOOD_HAPPY) {
    tft.drawCircle(160, 156, 18, eyeColor);
    tft.fillRect(135, 134, 50, 24, ILI9341_BLACK);
  } else {
    tft.fillRoundRect(142, 162, 36, 5, 2, eyeColor);
  }

  // Mood badge + controls hint
  tft.setTextSize(2);
  tft.setTextColor(eyeColor);
  tft.setCursor(10, 200);
  tft.print(label);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_LIGHTGREY);
  tft.setCursor(10, 224);
  tft.print("[SEL] Next Screen  [BACK] Beep/Talk  [TOUCH] Pet");
}

void drawBar(int y, const char* name, int val, uint16_t color) {
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(16, y);
  tft.print(name);
  tft.drawRect(135, y, 165, 18, ILI9341_WHITE);
  int w = (val * 161) / 100;
  if (w > 0) tft.fillRect(137, y + 2, w, 14, color);
}

void drawStats() {
  tft.fillRect(0, 26, 320, 214, ILI9341_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(16, 40);
  tft.print("MOCHI STATS");
  drawBar(80,  "HUNGER", hunger,    ILI9341_ORANGE);
  drawBar(118, "HAPPY",  happiness, ILI9341_GREEN);
  drawBar(156, "ENERGY", energy,    ILI9341_CYAN);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_LIGHTGREY);
  tft.setCursor(16, 220);
  tft.print("[SEL] Settings   [BACK] Face");
}

void drawSettings() {
  tft.fillRect(0, 26, 320, 214, ILI9341_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(16, 40);
  tft.print("SETTINGS");
  int pct = (brightness * 100) / 255;
  drawBar(90, "BRIGHT", pct, ILI9341_YELLOW);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(16, 130);
  tft.printf("PWM GPIO 15: %d/255 (%d%%)", brightness, pct);
  tft.setCursor(16, 152);
  tft.printf("Audio Vol Cap: %d%% (safe battery peak)", (int)(AUDIO_VOLUME_CAP * 100));
  tft.setTextColor(ILI9341_LIGHTGREY);
  tft.setCursor(16, 220);
  tft.print("[SEL] Diag   [BACK] Adjust Brightness");
}

void drawDiag() {
  tft.fillRect(0, 26, 320, 214, ILI9341_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(16, 40);
  tft.print("DIAGNOSTICS");
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(16, 76);
  tft.printf("FW: NOVA OS %s (Core 3.x / ESP_I2S)", MOCHI_HW_REV);
  tft.setCursor(16, 98);
  tft.printf("Battery (ADC1 GPIO36): %.2f V (%d%%)", cachedVbat, cachedPct);
  tft.setCursor(16, 120);
  tft.printf("microSD (CS 13): %s (%llu MB)", sdOk ? "OK" : "FAIL/NOT PRESENT", sdSizeMB);
  tft.setCursor(16, 142);
  tft.printf("Mic Level (INMP441): %ld", micLevel);
  tft.drawRect(16, 158, 280, 14, ILI9341_WHITE);
  int mw = min(276L, micLevel / 4);
  if (mw > 0) tft.fillRect(18, 160, mw, 10, ILI9341_GREEN);
  tft.setCursor(16, 186);
  tft.printf("SPK Test: MAX98357A DIN=GPIO %d", SPK_DIN);
  tft.setTextColor(ILI9341_LIGHTGREY);
  tft.setCursor(16, 220);
  tft.print("[SEL] Face   [BACK] Play 440Hz Tone");
}

void redrawScreen() {
  drawStatusBar();
  switch (currentScreen) {
    case SCR_FACE:     drawFace(); break;
    case SCR_STATS:    drawStats(); break;
    case SCR_SETTINGS: drawSettings(); break;
    case SCR_DIAG:     drawDiag(); break;
  }
}

void bootAnimation() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(58, 78);
  tft.print("MOCHI");
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(58, 118);
  tft.print("NOVA OS v2.2");
  for (int i = 0; i <= 100; i += 10) {
    tft.drawRect(58, 158, 204, 14, ILI9341_CYAN);
    tft.fillRect(60, 160, i * 2, 10, ILI9341_GREEN);
    delay(60);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500); // Allow Wokwi Serial Monitor to attach before first log
  Serial.printf("\n=== MOCHI (NOVA OS %s) BOOT ===\n", MOCHI_HW_REV);
  Serial.flush();

  // PWM Backlight (Arduino-ESP32 Core 3.x/4.x API)
  Serial.println("[BOOT] Configuring PWM backlight...");
  ledcAttach(TFT_BL, TFT_BL_PWM_FREQ, TFT_BL_PWM_RES);
  setBacklight(brightness);

  pinMode(BTN_SELECT, INPUT_PULLUP);
  pinMode(BTN_BACK, INPUT_PULLUP);
#if WOKWI_SIMULATION
  pinMode(TOUCH_PIN, INPUT_PULLDOWN); // Keep touchProxy button cleanly LOW when released
#else
  pinMode(TOUCH_PIN, INPUT);
#endif

  // ADC1 calibration for battery monitor
  Serial.println("[BOOT] Reading battery ADC1 (GPIO 36)...");
  analogReadResolution(12);
  analogSetPinAttenuation(BAT_ADC_PIN, ADC_11db);
  cachedVbat = readBatteryVoltage();
  cachedPct = voltageToPercent(cachedVbat);
  Serial.printf("[BOOT] VBAT=%.2fV (%d%%)\n", cachedVbat, cachedPct);

  // Keep both SPI devices deselected before init
  pinMode(TFT_CS, OUTPUT); digitalWrite(TFT_CS, HIGH);
  pinMode(SD_CS, OUTPUT);  digitalWrite(SD_CS, HIGH);

  Serial.println("[BOOT] Initializing ILI9341 TFT...");
  tft.begin();
  tft.setRotation(1);
  bootAnimation();
  Serial.println("[PASS] TFT boot animation complete");

  Serial.println("[BOOT] Initializing microSD (CS 13)...");
  if (SD.begin(SD_CS)) {
    sdOk = true;
    sdSizeMB = SD.cardSize() / (1024 * 1024);
    Serial.printf("[PASS] microSD OK (%llu MB)\n", sdSizeMB);
  } else {
    Serial.println("[WARN] microSD init failed or card missing");
  }

  Serial.println("[BOOT] Initializing I2S audio...");
  initAudio();
  playTone(523.25f, 120, 0.20f); // Gentle C5 boot chime
  redrawScreen();
  Serial.println("[READY] Mochi NOVA OS running");
}

void loop() {
  unsigned long now = millis();

  // Read inputs
  bool btnSel = digitalRead(BTN_SELECT);
  bool btnBack = digitalRead(BTN_BACK);
  bool touch = digitalRead(TOUCH_PIN);

  if (lastBtnSel == HIGH && btnSel == LOW) {
    currentScreen = (Screen)(((int)currentScreen + 1) % 4);
    redrawScreen();
  }
  if (lastBtnBack == HIGH && btnBack == LOW) {
    if (currentScreen == SCR_SETTINGS) {
      uint8_t nextB = (brightness >= 240) ? 60 : (uint8_t)(brightness + 60);
      setBacklight(nextB);
      redrawScreen();
    } else if (currentScreen == SCR_DIAG) {
      playTone(440.0f, 250, 0.25f);
      Serial.println("[TEST] Played 440Hz tone on MAX98357A (GPIO 17)");
    } else {
      currentMood = MOOD_TALKING;
      lastMoodMs = now;
      playTone(660.0f, 120, 0.22f);
      if (currentScreen == SCR_FACE) drawFace();
    }
  }
  if (lastTouch == LOW && touch == HIGH) {
    currentMood = MOOD_HAPPY;
    happiness = min(100, happiness + 3);
    lastMoodMs = now;
    Serial.println("[EVENT] Petted via TTP223 (GPIO 32)");
    if (currentScreen == SCR_FACE) drawFace();
  }
  lastBtnSel = btnSel;
  lastBtnBack = btnBack;
  lastTouch = touch;

  // Periodic battery read
  if (now - lastBatMs >= 2000) {
    lastBatMs = now;
    cachedVbat = readBatteryVoltage();
    cachedPct = voltageToPercent(cachedVbat);
    drawStatusBar();
    Serial.printf("VBAT:%.2fV (%d%%) SCR:%d MOOD:%d MIC:%ld BL:%d\n",
                  cachedVbat, cachedPct, (int)currentScreen, (int)currentMood, micLevel, brightness);
  }

  // Mic sampling
  if (now - lastAnimMs >= 150) {
    lastAnimMs = now;
    micLevel = sampleMicLevel();
    if (currentScreen == SCR_DIAG) drawDiag();
  }

  // Auto-blink & mood return
  if (currentScreen == SCR_FACE && now - lastBlinkMs >= 3200) {
    lastBlinkMs = now;
    blinkState = true;
    drawFace();
    delay(90);
    blinkState = false;
    drawFace();
  }
  if (currentMood != MOOD_IDLE && now - lastMoodMs >= 3000) {
    currentMood = MOOD_IDLE;
    if (currentScreen == SCR_FACE) drawFace();
  }

  delay(20);
}
