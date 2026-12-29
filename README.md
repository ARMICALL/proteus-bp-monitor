# Blood Pressure Monitor Simulation (Proteus 8 + Arduino)

An academic embedded-systems simulation project implementing a simulated blood pressure monitor using **Arduino UNO**, an **MPX4115** pressure sensor model, a **16x2 LCD (`LM016L`)**, and three status LEDs (**Yellow**, **Green**, **Red**) in **Proteus 8 ISIS**.

> **Disclaimer:** This repository is strictly an educational simulation and signal-processing exercise. It is **not** calibrated, validated, or intended for medical diagnosis or clinical use.

## Key Features
- **Software Signal Conditioning:** 7-sample median filtering (`readMedianAdc()`) combined with an Exponential Moving Average (EMA) to suppress transient spikes.
- **State Machine with Hysteresis:** Prevents LED/state chattering near classification boundaries (`LOW`, `NORMAL`, `HIGH`, `CRISIS!`).
- **Non-Blocking Timing:** Uses `millis()` for sampling, LED blinking during `CRISIS!`, LCD view rotation, and CSV serial logging.
- **Basic Fault Detection:** Flags out-of-range ADC readings (`<= 1` or `>= 1022`) as `ERR_SNS` with alternating warning LEDs.
- **Multi-View LCD Rotation:** Cycles every 3 seconds between status, `MAP` / `kPa`, and session `Min` / `Max`.

## Block Flow
`MPX4115 (A0)` -> `Median + EMA Filter` -> `Hysteresis State Machine` -> `LM016L LCD + LEDs + CSV Serial (9600 baud)`

## Pinout Summary
| Component | Pin / Signal | Connected To |
| :--- | :--- | :--- |
| `MPX4115` | `1 (Vout)`, `2 (GND)`, `3 (Vcc)` | `A0`, `GND`, `+5V` |
| `LM016L` | `RS`, `E`, `D4`, `D5`, `D6`, `D7` | `12`, `11`, `5`, `4`, `3`, `2` |
| `LM016L` | `VSS`, `RW`, `VEE`, `VDD` | `GND`, `GND`, `GND/Contrast`, `+5V` |
| `LED-GREEN` | Anode (via `220Ω` to `GND` on cathode) | `8` |
| `LED-RED` | Anode (via `220Ω` to `GND` on cathode) | `9` |
| `LED-YELLOW` | Anode (via `220Ω` to `GND` on cathode) | `10` |

## How to Run
1. Open `firmware/bp_monitor_sw_plus.ino` in Arduino IDE and export the compiled binary (`.hex`).
2. Open `proteus/blood.pdsprj` in Proteus 8, assign the generated `.hex` file to `ARD1`, and verify power rails (`+5V` / `GND`).
3. Start the simulation and adjust `MPX4115` pressure to observe state transitions and `9600` baud CSV output.

## Repository Layout
- `firmware/` — Arduino sketch (`bp_monitor_sw_plus.ino`)
- `proteus/` — Proteus 8 schematic (`blood.pdsprj`)
- `docs/` — Simulation screenshots and sample serial logs
