# Mochi (NOVA OS) v2.2 — Honest Validation Report

> [!IMPORTANT]
> This project is **NOT** labeled "FULL PASS" because `pio` (PlatformIO) and `ngspice` are not installed on this host machine, and no physical hardware has been tested yet. Each category is separated transparently below.

## 1. Firmware Compilation Status — **PENDING LOCAL COMPILE**
- PlatformIO project generated using Arduino-ESP32 Core 3.x (`pioarduino/platform-espressif32`), modern `ESP_I2S.h`, `ledcAttach()`, and calibrated `analogReadMilliVolts()`.
- **Not yet compiled** on this machine because `pio` is not installed. Run `pio run` locally to record exact RAM, Flash, warnings, and errors.

## 2. Digital Behavior Simulation (Wokwi) — **READY TO RUN**
- `wokwi.toml` and `diagram.json` are generated for **ILI9341 TFT**, **microSD**, **2× push buttons**, a **push-button proxy for TTP223**, and a **potentiometer proxy for the `VBAT` divider on `GPIO 36`**.
- **Limitation:** Wokwi does *not* acoustically emulate physical `INMP441` MEMS audio capture or `MAX98357A` + 4Ω speaker Class-D power draw.

## 3. Electrical & Thermal Simulation — **PYTHON ANALYTICAL MODEL RUN / NGSPICE NETLIST READY**
- **Executed:** `simulation/mochi_power_model.py` (Python 3.12 stdlib) generated `simulation/power_budget.csv` and `simulation/battery_discharge_and_thermal.svg`.
- **Not executed:** `simulation/mochi_power.cir` requires `ngspice` (`ngspice -b simulation/mochi_power.cir`).
- Remember: Analytical models are estimates based on datasheet parameters (`θJA = 120 °C/W`, `R_int = 120 mΩ`, 90% ext. buck eff., 82–88% boost eff.) — **not** physical measurements.

## 4. Physical Hardware Tests Still Required
1. **TFT `Q1` Backlight Inspection:** Verify whether your exact 2.4" ILI9341 red PCB includes an onboard SOT-23 transistor (`Q1`) before deciding on direct `GPIO 15` PWM vs. an external high-side PNP/P-MOSFET.
2. **`MCP73871` Breakout Verification:** Confirm `R_PROG1`, `SEL`, and `PROG2` resistor values on the board you receive, and verify charge termination with the switch OFF vs. ON.
3. **Li-Po Protection PCB Trip Limit:** Confirm the 2000 mAh cell's protection PCB tolerates **≥ 2.8–3.0 A** short peaks without tripping.
4. **Rail Sequencing Check:** Verify with a multimeter/oscilloscope that `EXT_3V3` stays OFF until ESP32 `3V3` rises via the buck `EN` pin.
5. **USB + Battery Safety Check:** Verify flashing over USB works cleanly with `GPIO 2` connected to TFT `DC`.
6. **Acoustic & EMI Test:** Listen for faint boot clicks on `MAX98357A` (`GPIO 14`) and verify zero brownouts during simultaneous Wi-Fi TX + 75% volume playback + SD card write.
