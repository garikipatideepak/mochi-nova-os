#pragma once
// Mochi (NOVA OS) — Locked v2.2 Hardware Configuration
// Target: DOIT ESP32 DevKit V1 (30-pin, CP2102, ESP32-WROOM-32)

// === DISPLAY: 2.4" ILI9341 SPI TFT (VSPI, MISO intentionally NC) ===
#define TFT_SCK     18
#define TFT_MOSI    23
#define TFT_CS      5
#define TFT_DC      2    // Strapping pin (high-Z CMOS input; blue LED on DevKit)
#define TFT_RST     4
#define TFT_BL      15   // Strapping pin (MTDO); inspect TFT Q1 before direct wiring!

// Set to true if using a high-side PNP/P-MOSFET (active-LOW PWM) on Variant 2 TFTs
#define TFT_BL_INVERTED  false
#define TFT_BL_PWM_FREQ  5000
#define TFT_BL_PWM_RES   8

// === STORAGE: 3.3V-native microSD (Shared VSPI) ===
#define SD_MISO     19   // 330 ohm secondary protection resistor in series
#define SD_CS       13

// === AUDIO INPUT: INMP441 I2S MEMS Mic (I2S_NUM_0 RX, 3.3V ONLY) ===
#define MIC_SCK     26
#define MIC_WS      25
#define MIC_SD      33   // L/R tied to GND (Left channel)

// === AUDIO OUTPUT: MAX98357A Class-D Amp (I2S_NUM_1 TX, 5V supply) ===
#define SPK_BCLK    27
#define SPK_LRC     14
#define SPK_DIN     17   // Fixed from GPIO 12 (GPIO 12 is now NC!)

// === USER CONTROLS (Joystick deferred as optional) ===
#define TOUCH_PIN   32   // TTP223 capacitive touch (active HIGH)
#define BTN_SELECT  21   // Momentary button, INPUT_PULLUP (active LOW)
#define BTN_BACK    22   // Momentary button, INPUT_PULLUP (active LOW)

// Optional joystick (disabled by default in v2.2 baseline)
#define ENABLE_JOYSTICK 0
#if ENABLE_JOYSTICK
  #define JOY_VRX   34   // ADC1_CH6 (input-only)
  #define JOY_VRY   35   // ADC1_CH7 (input-only)
  #define JOY_SW    16   // INPUT_PULLUP
#endif

// === BATTERY MONITOR (MCP73871 VBAT -> 100k/100k divider + 0.1uF -> GPIO 36) ===
#define BAT_ADC_PIN      36     // ADC1_CH0 (VP), input-only, Wi-Fi safe
#define BAT_DIV_RATIO    2.0f   // (100k + 100k) / 100k
#define BAT_SAMPLES      16
#define BAT_VOLT_FULL    4.20f
#define BAT_VOLT_EMPTY   3.20f

// === AUDIO SAFETY ===
#define AUDIO_SAMPLE_RATE  16000
#define AUDIO_VOLUME_CAP   0.75f  // 75% cap keeps low-battery boost spike < 2.2A

// === SIMULATION MODE (set -DWOKWI_SIMULATION=1 in platformio.ini for Wokwi) ===
#ifndef WOKWI_SIMULATION
#define WOKWI_SIMULATION   0
#endif
#define WOKWI_SIM_BAT_VOLT 3.85f  // Simulated Li-Po voltage (~65%) in Wokwi
