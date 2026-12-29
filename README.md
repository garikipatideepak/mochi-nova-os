# Mochi NOVA OS

**Status:** Paused — awaiting physical ESP32 hardware components  
**Hardware Revision:** `v2.2` (Option B power architecture)  
**Target Board:** DOIT ESP32 DevKit V1 (30-pin, CP2102, `ESP32-WROOM-32`)

**Mochi NOVA OS** is an ESP32-based AI companion and virtual pet workspace preserved in its pre-purchase prototype state. The baseline uses an `MCP73871` power-path charger, a `TPS61088`-class 5V synchronous boost converter, and an isolated external 3.3V synchronous buck sequenced via `EN`.

---

## Hardware Components

See [docs/BOM.csv](docs/BOM.csv) for full quantities, ratings, and India INR estimates.

| Component | Qty | Model / Spec | Supply / Rating | Notes |
|---|---|---|---|---|
| MCU Board | 1 | ESP32 DevKit V1 (`ESP32-WROOM-32`, 30-pin, CP2102) | 5V VIN / 3.3V logic | Onboard `AMS1117-3.3` powers ESP32 only |
| Display | 1 | 2.4" `ILI9341` SPI TFT (non-touch red PCB) | 3.3V logic, 50–100 mA BL | Inspect back for onboard `Q1` before adding BL FET |
| Microphone | 1 | `INMP441` I2S MEMS breakout | 3.3V only (3.6V max), 1.4 mA | Tie `L/R` to `GND` |
| Amplifier | 1 | `MAX98357A` I2S Class-D breakout | 5V VIN (3.3V logic), ~0.75A peak | BTL output — never ground `SPK+` or `SPK−` |
| Speaker | 1 | 4 Ω 3W compact enclosed | BTL, 3W | Connect only to `SPK+`/`SPK−` |
| Storage | 1 | 16GB Class 10 microSD + 3.3V-native module | 3.3V, 100–150 mA write | Avoid modules with onboard `AMS1117` |
| Touch Sensor | 1 | `TTP223` 1-channel capacitive touch | 3.3V, <0.05 mA | Active HIGH output to `GPIO 32` |
| Push Buttons | 2 | Momentary tactile switches | 3.3V logic | `GPIO 21` (`SELECT`), `GPIO 22` (`BACK`) |
| Charger | 1 | Microchip `MCP73871` power-path breakout | 5V USB IN, 1.0A BAT / 1.8A OUT | Verify `R_PROG1`/`SEL`/`PROG2` on arrival |
| Battery | 1 | 3.7V 2000 mAh protected Li-Po pouch | 3.0–4.2V, ≥ 2.8A trip | Prefer JST-XH 2.5 (3A) or 22 AWG silicone wire |
| 5V Boost | 1 | ≥ 2.5–3A sync boost (e.g., `TPS61088`) | 3.2–4.2V → 5.0V | Do **not** use `MT3608` |
| Ext. 3.3V Buck | 1 | ≥ 1A sync buck with `EN` pin | 5.0V → 3.3V | `EN` tied to ESP32 `3V3` (+100 kΩ pull-down) |
| Power Switch | 1 | SPST slide switch | 3.0–4.2V, ≥ 3A DC | In series on `MCP73871` `OUT+` |
| Passives | 1 set | Bulk/ceramic caps + 1/4W resistors | 10V+ caps | 2× 470 µF, 100 µF, 6× 0.1 µF; 100k/10k/330R/1k |
| Joystick (Opt.) | 0 | `KY-023` (deferred) | 3.3V | Excluded from `v2.2` baseline |

---

## Implemented Features

Based on [src/main.cpp](src/main.cpp) and [include/config.h](include/config.h):

- **Arduino-ESP32 Core 3.x firmware** using `ESP_I2S.h`, `ledcAttach()`, and calibrated `analogReadMilliVolts()`.
- **4-screen UI** on `ILI9341` (320×240, rotation 1) with a persistent status bar (`NOVA OS v2.2`, SD status, battery voltage/percentage & icon):
  - **Face screen:** Animated eyes, mouth, auto-blink, and mood states (`IDLE`, `HAPPY`, `SLEEPY`, `LISTENING`, `TALKING`).
  - **Stats screen:** Progress bars for Hunger, Happiness, and Energy.
  - **Settings screen:** `GPIO 15` PWM backlight brightness control (`60`–`240`, cycling on `BACK`) and volume cap display (`75%`).
  - **Diagnostics screen:** Firmware revision, `ADC1` battery voltage/percentage, microSD detection & size in MB, live `INMP441` mic peak level bar, and `MAX98357A` 440 Hz tone test.
- **Boot animation & chime:** Progress bar boot screen followed by a C5 tone (`523.25 Hz`).
- **Dual independent I2S buses:**
  - `I2S_NUM_0` RX for `INMP441` (16 kHz, 32-bit slot, mono left).
  - `I2S_NUM_1` TX for `MAX98357A` (16 kHz, 16-bit, mono left) with `AUDIO_VOLUME_CAP = 0.75`.
- **microSD initialization** on shared `VSPI` with both `TFT_CS` and `SD_CS` held high prior to bus init.
- **Calibrated battery monitoring** on `GPIO 36` (`ADC1_CH0`, 16-sample average, 2:1 divider ratio, `3.20V`–`4.20V` linear percentage mapping).
- **Input handling:** `SELECT` cycles screens, `BACK` triggers tone/brightness/diag test depending on screen, and `TTP223` touch pets Mochi (`MOOD_HAPPY`, increases happiness).
- **Serial telemetry** at `115200` baud logging boot diagnostics, touch events, and periodic `VBAT`, screen, mood, mic level, and backlight values.
- **Power/thermal modeling & schematics:** Python analytical model ([simulation/mochi_power_model.py](simulation/mochi_power_model.py)), ngspice netlist ([simulation/mochi_power.cir](simulation/mochi_power.cir)), CSV power budget, SVG charts, and KiCad 8 schematic + SVG preview.

---

## Planned Features

- Physical bring-up, acoustic verification, and power/thermal bench testing once components arrive.
- Active voice assistant / AI companion pipeline (wake/listening flow, STT/TTS, network integration).
- Full virtual pet gameplay loop (persistent stats, hunger/energy decay, sleep cycles, SD-backed state/assets).
- Expanded `MOOD_LISTENING` and `MOOD_SLEEPY` triggers tied to live mic input and idle timers.
- Optional `KY-023` joystick support (`ENABLE_JOYSTICK` flag already reserved on `GPIO 34/35/16`).
- Backlight transistor decision (`TFT_BL_INVERTED`) after inspecting the physical `ILI9341` PCB for `Q1`.
- Optional Wi-Fi features with brownout testing under simultaneous TX + audio + SD load.

---

## GPIO Pin Mapping

Full strapping and wiring audit: [docs/GPIO_TABLE.md](docs/GPIO_TABLE.md)

| Component | Signal | GPIO | Silkscreen | Direction | Bus / Notes |
|---|---|---|---|---|---|
| ILI9341 TFT | `SCK` | `18` | `D18` | Output | `VSPI` (shared with microSD) |
| ILI9341 TFT | `MOSI` | `23` | `D23` | Output | `VSPI` (shared with microSD) |
| ILI9341 TFT | `MISO` | `NC` | — | — | Disconnected to avoid SD contention |
| ILI9341 TFT | `CS` | `5` | `D5` | Output | `VSPI`, `10 kΩ` pull-up to `EXT_3V3` |
| ILI9341 TFT | `DC / RS` | `2` | `D2` | Output | Strapping pin (blue LED on DevKit) |
| ILI9341 TFT | `RST` | `4` | `D4` | Output | Optional `10 kΩ` pull-up to `EXT_3V3` |
| ILI9341 TFT | `LED / BL` | `15` | `D15` | Output | 5 kHz PWM (`MTDO`); check onboard `Q1` |
| microSD (3.3V) | `SCK` | `18` | `D18` | Output | `VSPI` (shared with TFT) |
| microSD (3.3V) | `MOSI` | `23` | `D23` | Output | `VSPI` (shared with TFT) |
| microSD (3.3V) | `MISO` | `19` | `D19` | Input | `VSPI`, `330 Ω` + `10 kΩ` pull-up |
| microSD (3.3V) | `CS` | `13` | `D13` | Output | `VSPI`, `10 kΩ` pull-up to `EXT_3V3` |
| INMP441 Mic | `SCK` | `26` | `D26` | Output | `I2S_NUM_0` RX; `L/R` tied to `GND` |
| INMP441 Mic | `WS` | `25` | `D25` | Output | `I2S_NUM_0` RX |
| INMP441 Mic | `SD` | `33` | `D33` | Input | `I2S_NUM_0` RX, `330 Ω` protection |
| MAX98357A Amp | `BCLK` | `27` | `D27` | Output | `I2S_NUM_1` TX (3.3V → 5V) |
| MAX98357A Amp | `LRC` | `14` | `D14` | Output | `I2S_NUM_1` TX (brief reset pulse possible) |
| MAX98357A Amp | `DIN` | `17` | `TX2` | Output | `I2S_NUM_1` TX (replaces `GPIO 12`) |
| TTP223 Touch | `OUT` | `32` | `D32` | Input | Active HIGH, `330 Ω` protection |
| Button 1 | `SELECT` | `21` | `D21` | Input | `INPUT_PULLUP`, active LOW to `GND` |
| Button 2 | `BACK` | `22` | `D22` | Input | `INPUT_PULLUP`, active LOW to `GND` |
| Battery Mon. | `VBAT_SENSE` | `36` | `VP` | Analog In | `ADC1_CH0`, `100k/100k` divider + `0.1 µF` |
| Joystick (Opt.) | `VRX/VRY/SW` | `34/35/16` | `D34/D35/RX2` | Deferred | Disabled (`ENABLE_JOYSTICK 0`) |
| Unused Strap | — | `0, 12` | `BOOT, D12` | Protected | Leave `GPIO 12` floating (3.3V flash) |

---

## Firmware Build Instructions

Requires **PlatformIO CLI** or the **PlatformIO VS Code extension** (configured in [platformio.ini](platformio.ini) to use `pioarduino/platform-espressif32` stable for Arduino-ESP32 Core 3.x).

1. **Build firmware:**
   ```bash
   pio run
   ```
   Output artifacts are generated in `.pio/build/esp32dev/firmware.bin` and `.pio/build/esp32dev/firmware.elf`.
2. **Flash & monitor on physical ESP32 (once hardware arrives):**
   ```bash
   pio run -t upload
   pio device monitor -b 115200
   ```
3. **Run Python power/thermal model:**
   ```bash
   python simulation/mochi_power_model.py
   ```
4. **Run SPICE netlist (requires `ngspice`):**
   ```bash
   ngspice -b simulation/mochi_power.cir
   ```
5. **View/edit schematic:** Open [hardware/mochi_v2_2.kicad_sch](hardware/mochi_v2_2.kicad_sch) in KiCad 8+, or preview [hardware/mochi_v2_2_schematic.svg](hardware/mochi_v2_2_schematic.svg) in a browser.

---

## Current Hardware Verification Status

See [docs/VALIDATION_REPORT.md](docs/VALIDATION_REPORT.md) for the complete breakdown.

- **Firmware compilation:** **Pending local compile** (`pio` was not installed on the original generation host; verify locally with `pio run`).
- **Wokwi digital simulation:** **Ready to run** (after `pio run` builds `.pio/build/esp32dev/firmware.bin`).
- **Electrical & thermal modeling:** **Python analytical model executed** (`simulation/power_budget.csv` and `simulation/battery_discharge_and_thermal.svg` generated). The `ngspice` netlist (`simulation/mochi_power.cir`) is **ready but not yet executed**.
- **Physical hardware tests:** **Not started (0/6 completed)** — awaiting components:
  1. `ILI9341` red PCB `Q1` backlight transistor inspection
  2. `MCP73871` breakout `R_PROG1` / `SEL` / `PROG2` resistor and charge-termination check
  3. Li-Po protection PCB trip limit check (≥ 2.8–3.0 A)
  4. `EXT_3V3` buck `EN` sequencing check (ESP32 `3V3` rises first)
  5. USB flashing check with `GPIO 2` wired to TFT `DC`
  6. Acoustic boot-click check (`GPIO 14`) and brownout test under Wi-Fi TX + 75% volume + SD write

---

## Known Wokwi Simulation Details & Limitations

Configured via [wokwi.toml](wokwi.toml) and [diagram.json](diagram.json) (launch in VS Code after `pio run`: `F1` → **Wokwi: Start Simulator**).

- **Simulated parts:** `board-esp32-devkit-c-v4` (proxy for 30-pin DevKit V1), `wokwi-ili9341` TFT, `wokwi-microsd-card`, two push buttons (`SELECT`, `BACK`), a push-button proxy for `TTP223` (`GPIO 32`), and a potentiometer proxy for the `VBAT` divider (`GPIO 36`/`VP`).
- **Not simulated / limitations:**
  - Physical `INMP441` MEMS microphone audio capture (`I2S_NUM_0` RX) is not emulated; mic init warnings in serial output are expected.
  - Physical `MAX98357A` Class-D amplifier and 4 Ω speaker acoustic/power behavior (`I2S_NUM_1` TX) are not emulated.
  - Power-path behavior (`MCP73871`), 5V boost transients (`TPS61088`), external 3.3V buck sequencing, and `AMS1117` thermals are not modeled in Wokwi.
  - Wokwi uses `board-esp32-devkit-c-v4` rather than the exact 30-pin DOIT DevKit V1 footprint, and `GPIO 15` backlight PWM wiring is not connected in `diagram.json`.

---

## Folder Structure

- `platformio.ini`, `include/config.h`, `src/main.cpp` — Arduino-ESP32 Core 3.x firmware
- `wokwi.toml`, `diagram.json` — Wokwi VS Code virtual simulation config
- `hardware/mochi_v2_2.kicad_sch`, `hardware/mochi_v2_2_schematic.svg` — KiCad 8 schematic & SVG preview
- `simulation/mochi_power_model.py`, `simulation/mochi_power.cir`, `simulation/power_budget.csv`, `simulation/battery_discharge_and_thermal.svg` — Power, thermal & discharge modeling
- `docs/BOM.csv`, `docs/GPIO_TABLE.md`, `docs/VALIDATION_REPORT.md` — BOM, GPIO audit & verification status

## Safety Reminders

- **NEVER** tie the external `3.3V` buck output to the ESP32 `3V3` pin.
- **NEVER** connect `MAX98357A` `SPK+` or `SPK−` to `GND`.
- **NEVER** connect `INMP441` `VDD` to `5V` (3.6 V absolute maximum).
- Inspect your physical 2.4" `ILI9341` red PCB for onboard transistor `Q1` before adding any external backlight MOSFET/transistor.
