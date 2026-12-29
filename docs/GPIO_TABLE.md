# Mochi (NOVA OS) — Final v2.2 GPIO Allocation Table

Board: **DOIT ESP32 DevKit V1 (30-pin, CP2102, ESP32-WROOM-32)**

| Component | Signal | GPIO | Silkscreen | Voltage | Direction | Boot-Strapping Risk | ADC Compat. | Shared Bus | Special Wiring Requirements |
|---|---|---|---|---|---|---|---|---|---|
| ILI9341 TFT | `SCK` | `18` | `D18` | 3.3V | Output | None | — | `VSPI` | Shared with microSD |
| ILI9341 TFT | `MOSI` | `23` | `D23` | 3.3V | Output | None | — | `VSPI` | Shared with microSD |
| ILI9341 TFT | `MISO` | `NC` | — | — | — | None | — | — | Leave disconnected (prevents SD contention) |
| ILI9341 TFT | `CS` | `5` | `D5` | 3.3V | Output | Low (SDIO timing, internal pull-up) | — | `VSPI` | `10 kΩ` pull-up to `EXT_3V3` |
| ILI9341 TFT | `DC / RS` | `2` | `D2` | 3.3V | Output | Medium (internal pull-down; blue LED) | ADC2 (unused) | — | High-Z CMOS input; check flash upload |
| ILI9341 TFT | `RST` | `4` | `D4` | 3.3V | Output | None | ADC2 (unused) | — | Optional `10 kΩ` pull-up to `EXT_3V3` |
| ILI9341 TFT | `LED / BL` | **`15`** | `D15` | 3.3V PWM | Output | Low (`MTDO`, internal pull-up) | ADC2 (unused) | — | Inspect TFT for onboard `Q1` before adding FET |
| microSD (3.3V) | `SCK` | `18` | `D18` | 3.3V | Output | None | — | `VSPI` | Shared with TFT |
| microSD (3.3V) | `MOSI` | `23` | `D23` | 3.3V | Output | None | — | `VSPI` | Shared with TFT |
| microSD (3.3V) | `MISO` | `19` | `D19` | 3.3V | Input | None | — | `VSPI` | `330 Ω` secondary protection + `10 kΩ` pull-up |
| microSD (3.3V) | `CS` | `13` | `D13` | 3.3V | Output | None (JTAG unused) | ADC2 (unused) | `VSPI` | `10 kΩ` pull-up to `EXT_3V3` |
| INMP441 Mic | `SCK` | `26` | `D26` | 3.3V | Output | None | ADC2 (unused) | `I2S_NUM_0` | Dedicated RX bus; `L/R` tied to `GND` |
| INMP441 Mic | `WS` | `25` | `D25` | 3.3V | Output | None | ADC2 (unused) | `I2S_NUM_0` | Dedicated RX bus |
| INMP441 Mic | `SD` | `33` | `D33` | 3.3V | Input | None | ADC1 (unused) | `I2S_NUM_0` | `330 Ω` secondary protection |
| MAX98357A | `BCLK` | `27` | `D27` | 3.3V→5V | Output | None | ADC2 (unused) | `I2S_NUM_1` | Dedicated TX bus (`VIH` min = 1.3 V) |
| MAX98357A | `LRC` | `14` | `D14` | 3.3V→5V | Output | Low (brief reset pulse) | ADC2 (unused) | `I2S_NUM_1` | Faint click at reset possible |
| MAX98357A | `DIN` | **`17`** | `TX2` | 3.3V→5V | Output | **None** | — | `I2S_NUM_1` | Replaces `GPIO 12` (now `NC`) |
| TTP223 Touch | `OUT` | `32` | `D32` | 3.3V | Input | None | ADC1 (unused) | — | `330 Ω` secondary protection |
| Button 1 | `SELECT` | `21` | `D21` | 3.3V | Input | None | — | — | `INPUT_PULLUP`, active LOW to `GND` |
| Button 2 | `BACK` | `22` | `D22` | 3.3V | Input | None | — | — | `INPUT_PULLUP`, active LOW to `GND` |
| Battery Mon. | `VBAT_SENSE` | `36` | `VP` | 1.5–2.1V | Analog In | None (input-only) | **`ADC1_CH0`** | — | `100k/100k` on `VBAT` + `0.1 µF` to `GND` |
| Joystick (Opt.) | `VRX/VRY/SW` | `34/35/16` | `D34/D35/RX2` | 3.3V | Deferred | None | `ADC1_CH6/7` | — | Excluded from v2.2 baseline |
| Unused Strap | — | `0, 12` | `BOOT, D12` | — | Protected | Leave `12` floating | — | — | Keeps flash voltage at 3.3V |
