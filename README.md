# ESP32 LoRa Zero

**ESP32-S3 + SX1262 development board in the Raspberry Pi Zero form factor (65 × 30 mm).**
Wi-Fi / BLE / ESP-NOW and sub-GHz LoRa on one board, powered from USB-C. External antennas on U.FL for both radios.

Designed by **ELECTGPL** in KiCad, fully discrete (no radio modules), and released as open hardware.

<p align="center">
  <img src="docs/img/hero.jpg" width="80%" alt="ESP32 LoRa Zero">
</p>

## Gallery

| Top | Bottom |
|---|---|
| <img src="docs/img/board_top.jpg" alt="Assembled board, top"> | <img src="docs/img/board_bottom.jpg" alt="Assembled board, bottom"> |
| **With shields fitted** | **Size comparison with Raspberry Pi Zero** |
| <img src="docs/img/board_shields.jpg" alt="Board with RF shields"> | <img src="docs/img/board_vs_pizero.jpg" alt="Next to a Raspberry Pi Zero"> |

### PCB layers

<p align="center">
  <img src="docs/img/pcb_layers.png" width="95%" alt="Copper layers: F.Cu, In1.Cu (GND), In2.Cu (3V3), B.Cu">
</p>

---

## Features

- **MCU:** Espressif ESP32-S3 (QFN56), dual-core Xtensa LX7 @ 240 MHz, Wi-Fi 2.4 GHz + Bluetooth LE 5
- **Flash:** external 128 Mbit (16 MB) QSPI NOR, GD25Q128E
- **LoRa:** Semtech SX1262, 862–928 MHz, up to +22 dBm, 32 MHz TCXO
- **LoRa RF front-end:** Johanson integrated passive device (balun + match + low-pass filter) and Infineon BGS12WN6 SPDT RF switch
- **Wi-Fi RF:** L-network matched to the ESP32-S3 RF pin (35 + j10 Ω), with a footprint to expand it to a π-network
- **Antennas:** two U.FL connectors (J3 Wi-Fi, J2 LoRa)
- **USB:** USB-C (USB 2.0 Full-Speed) using the ESP32-S3 native USB-Serial-JTAG, so no USB-UART bridge is needed
- **Power:**
  - 5 V from USB-C or from the 2×20 header, through an ideal-diode power mux
  - TPS631000 buck-boost to 3.3 V, 2 MHz, forced PWM
- **Protection:** PPTC fuse on VBUS and ESD diodes on D+/D−
- **Header:** Raspberry Pi-compatible 2×20 footprint (I²C, UART, SPI with two CEs, 5 V, 3V3)
- **Buttons:** BOOT (GPIO0) and RESET (CHIP_PU)
- **PCB:** 4 layers, 1.6 mm, continuous GND reference under all top-side routing
- **Mechanics:** RPi Zero outline, mounting holes and USB placement, so existing Pi Zero cases and accessories can be reused

## Block diagram

```
USB-C VBUS ──► PPTC ──► 5V_USB ─┐
                                ├──► Power mux (ideal diode) ──► TPS631000 ──► +3.3 V
Header 5V (pins 2/4) ───────────┘                               buck-boost      │
                                                                                ├── ESP32-S3 + 16 MB QSPI flash ── U.FL (Wi-Fi)
                                                                                └── SX1262 ── IPD ── SPDT ── π tuning ── U.FL (LoRa)
```

## Repository structure

```
hardware/
  ESP32_LoRa_Zero.kicad_pro      KiCad project
  ESP32_LoRa_Zero.kicad_sch      Root sheet (hierarchical)
  EPS.kicad_sch                  Power: USB-C input, power mux, buck-boost
  CONN.kicad_sch                 USB-C connector and 2x20 header
  WLAN.kicad_sch                 ESP32-S3, flash, crystal, Wi-Fi RF
  LORA.kicad_sch                 SX1262, TCXO, RF front-end
  ESP32_LoRa_Zero.kicad_pcb      PCB layout
  bom/                           BOM (NextPCB format)
firmware/
  examples/LoRaBasic/            Basic LoRa TX/RX example (Arduino + RadioLib)
docs/
  ESP32_LoRa_Zero.pdf            Schematic PDF
  img/                           Photos, layer plots and measurement captures
```

> The design files require **KiCad 10** or newer.

## Schematic overview

The schematic is hierarchical, with four sub-sheets:

| Sheet | Content |
|---|---|
| **EPS** | 5 V input selection (ideal-diode OR-ing), TPS631000 buck-boost, 3V3 LED |
| **CONN** | USB-C receptacle (sink, 5.1 kΩ Rd on each CC), PPTC, ESD, Raspberry Pi 2×20 header |
| **WLAN** | ESP32-S3, QSPI flash, 40 MHz crystal, strapping, buttons, Wi-Fi matching network |
| **LORA** | SX1262, TCXO, internal DC-DC, IPD, RF switch, antenna tuning π |

## Pinout

### ESP32-S3 ↔ SX1262

| ESP32-S3 | SX1262 | Function |
|---|---|---|
| GPIO8  | NSS    | SPI chip select (10 kΩ pull-up) |
| GPIO9  | SCK    | SPI clock |
| GPIO10 | MOSI   | SPI data to radio |
| GPIO11 | MISO   | SPI data from radio |
| GPIO12 | NRESET | Reset (10 kΩ pull-up) |
| GPIO13 | BUSY   | Busy handshake |
| GPIO14 | DIO1   | IRQ |
| —      | DIO2   | RF switch control (high = TX) |
| —      | DIO3   | TCXO supply |

The LoRa connections follow the **Heltec Wireless Tracker** pinout. That keeps the radio side compatible with the existing firmware targets.

### Raspberry Pi header (J6)

| J6 pin | RPi name | ESP32-S3 |
|---|---|---|
| 3  | GPIO2 / SDA   | GPIO4 (1.8 kΩ pull-up) |
| 5  | GPIO3 / SCL   | GPIO5 (1.8 kΩ pull-up) |
| 8  | GPIO14 / TXD  | GPIO43 (U0TXD) |
| 10 | GPIO15 / RXD  | GPIO44 (U0RXD) |
| 19 | GPIO10 / MOSI | GPIO6 |
| 21 | GPIO9 / MISO  | GPIO7 |
| 23 | GPIO11 / SCLK | GPIO15 |
| 24 | GPIO8 / CE0   | GPIO16 |
| 26 | GPIO7 / CE1   | GPIO17 |
| 2, 4 | 5V | Power mux input 2 |
| 1, 17 | 3V3 | TPS631000 output |
| 6, 9, 14, 20, 25, 30, 34, 39 | GND | GND |

All other header pins are not connected. The header is DNP by default.

> ⚠️ **Do not plug the board onto a Raspberry Pi as a HAT** without isolating pins 1 and 17. They connect the TPS631000 output directly to the Pi's 3V3 rail, which puts two regulators in parallel. The 5 V pins are safe: the ideal-diode mux blocks reverse current.

### Other ESP32-S3 signals

| Signal | GPIO |
|---|---|
| BOOT button | GPIO0 (10 kΩ pull-up) |
| USB D− / D+ | GPIO19 / GPIO20 |
| Reset button | CHIP_PU (10 kΩ / 10 µF RC) |

## Power

- **Input selection:** the ideal-diode mux passes the higher of USB 5 V and header 5 V, and blocks reverse current in both directions. Neither source can back-feed the other: the header never drives the PC's VBUS.
- **3.3 V rail:** the TPS631000 buck-boost, set by R11/R12 = 511 k / 91 k to V<sub>OUT</sub> = 0.5 V · (1 + 511/91) ≈ **3.31 V**.
  - Forced PWM keeps output ripple low with both radios on board.
  - The buck-boost topology also allows a future single-cell Li-ion input (3.0–4.2 V).
- **Power budget, worst case** (Wi-Fi TX at 340 mA + LoRa TX at +22 dBm, 118 mA, at the same time):
  - ≈ 470 mA at 3.3 V
  - ≈ 0.35 A from the 5 V input at η ≈ 85–90 %, within a USB 2.0 port's 500 mA

## RF design notes

- **Stackup:**

  | Layer | Use | Thickness |
  |---|---|---|
  | F.Cu | Components, RF | 35 µm |
  | Prepreg | FR-4 | 0.1 mm |
  | In1.Cu | GND | 35 µm |
  | Core | FR-4 | 1.24 mm |
  | In2.Cu | 3V3 | 35 µm |
  | Prepreg | FR-4 | 0.1 mm |
  | B.Cu | Signals | 35 µm |

- **RF traces:** 0.2 mm wide over the 0.1 mm prepreg.
  - As grounded coplanar (CPWG) with a 0.2 mm gap: ≈ 49 Ω.
  - As plain microstrip: ≈ 45 Ω.
  - The runs are a few mm long, much shorter than λ<sub>g</sub> (≈ 68 mm at 2.44 GHz, ≈ 183 mm at 915 MHz).
- **Wi-Fi matching:** C13 (0.85 pF shunt) + L4 (0.84 nH series) present ≈ 35 − j10 Ω to the ESP32-S3 RF pin, the conjugate of its 35 + j10 Ω. C16 (DNP) turns the L-network into a π-network for tuning.
- **LoRa front-end:**
  - The Johanson 0900FM15K0039 IPD replaces the discrete balun, match and filter of the Semtech reference design.
  - Typical insertion loss is 1.1 dB in TX, with ≥ 20 dB / 40 dB attenuation of the 2nd / 3rd harmonic.
  - The BGS12WN6 switch is driven by DIO2.
  - C10 (DC block), L3 (0 Ω) and C11/C12 (DNP) form a π-network for antenna tuning with a VNA.
- **Expected conducted output:** ≈ +20 to +21 dBm at J2 with the PA set to +22 dBm, after IPD and switch losses. Measured: 21.17 dBm (see [Validation](#validation-rev-10)).

## Thermal analysis

Steady-state 2D thermal simulation of the PCB (custom Python solver), from the KiCad copper geometry.

**Conditions:**
- 1.23 W total dissipation: ESP32-S3 0.8 W, SX1262 0.23 W, TPS631000 0.11 W, rest < 0.1 W
- 25 °C ambient, board horizontal
- Natural convection, h ≈ 10 W/m²K top and 5 W/m²K bottom, plus 6 W/m²K radiation
- Both radios assumed to transmit continuously, which is a worst case

<p align="center">
  <img src="docs/img/thermal_map.png" width="85%" alt="PCB thermal map, F.Cu and B.Cu">
</p>

| Ref | Part | P [W] | T pads [°C] | Limit [°C] | Margin [°C] | Max ambient ≈ [°C] |
|---|---|---|---|---|---|---|
| U4 | GD25Q128EWIGY | 0.015 | 53 | 85 | 32 | **57** |
| F1 | nSMD150 | 0.01 | 50 | 85 | 35 | 60 |
| U3 | ESP32-S3 | 0.8 | 65 | 105 | 40 | 65 |
| U1 | SX1262IMLTRT | 0.23 | 50 | 105 | 55 | 80 |
| FL1 | IPD 915 MHz | 0.02 | 46 | 105 | 59 | 84 |
| U2 | BGS12WN6E6327 | 0.01 | 46 | 105 | 59 | 84 |
| PFB1 | 330 Ω ferrite bead | 0.01 | 54 | 125 | 71 | 96 |
| U6 | TPS631000 | 0.11 | 52 | 125 | 73 | 98 |
| L5 | 1 µH | 0.02 | 52 | 125 | 73 | 98 |
| U5 | LM66200 | 0.005 | 50 | 125 | 75 | 100 |

**Result:** all parts within their ratings.
- The hottest spot is the ESP32-S3 at 65 °C.
- The limiting part is the QSPI flash (U4). It dissipates almost nothing but sits next to the ESP32-S3 and is rated to 85 °C.
- That allows up to ≈ 57 °C ambient in free air.
- In a closed enclosure the effective h drops and this margin shrinks.

## Firmware notes

The board is programmed directly over USB-C (native USB-Serial-JTAG).

**Arduino IDE** (ESP32 core):
- Board: *ESP32S3 Dev Module*
- USB CDC On Boot: *Enabled*
- Flash Size: *16MB (128Mb)*
- PSRAM: set it to match the ESP32-S3 variant actually fitted. With an octal-PSRAM variant (R8), GPIO33–GPIO37 are reserved.

**Entering bootloader manually:** hold BOOT, press RESET, release BOOT.

**Example sketch:** [`firmware/examples/LoRaBasic`](firmware/examples/LoRaBasic/LoRaBasic.ino), which uses [RadioLib](https://github.com/jgromes/RadioLib).
- Prints board info over USB: chip, flash size, PSRAM detected.
- Sends a LoRa packet every 10 s, and when BOOT is pressed.
- Listens between transmissions and prints the received packets with RSSI, SNR and frequency error.
- Flash it on two boards (change `NODE_NAME`) for a quick link test.

All radio parameters are in the configuration block at the top of the sketch. The SX1262-specific settings for this board are:

```cpp
radio.begin(freq, bw, sf, cr, syncWord, power, preamble,
            1.8,     // TCXO voltage on DIO3: check the Y1 datasheet
            false);  // use the internal DC-DC (L1 fitted)
radio.setDio2AsRfSwitch(true);   // DIO2 drives the BGS12WN6 (high = TX)
```

Use the frequency and output power allowed in your region (e.g. US915, EU868).

## Validation (rev 1.0)

| Test | Result |
|---|---|
| PCBA (NextPCB) | ✅ Assembled |
| USB-C enumeration, programming from Arduino IDE | ✅ OK |
| SX1262 conducted TX power at 915 MHz | ✅ 21.17 dBm channel power (+22 dBm configured) |
| Antenna port S11 tuning (J2 / J3) with VNA | ⏳ Pending |
| Thermal simulation (1.23 W, 25 °C ambient) | ✅ Max 65 °C (U3), limiting part U4, ≈ 57 °C max ambient |
| Meshtastic / custom firmware | ⏳ Pending |

### LoRa conducted output power

Unmodulated carrier from the SX1262, measured at the LoRa U.FL connector (J2) with a Rigol DSA815-TG spectrum analyzer.

<p align="center">
  <img src="docs/img/rf_tx_915mhz_dsa815.jpg" width="70%" alt="SX1262 TX carrier at 915 MHz on a Rigol DSA815-TG">
</p>

| Parameter | Value |
|---|---|
| SX1262 configured power | +22 dBm |
| Centre frequency / span | 915.00 MHz / 500 kHz |
| RBW / VBW | 10 kHz / 10 kHz |
| Marker (peak) | 20.67 dBm @ 915.00 MHz |
| Channel power (100 kHz integration BW) | **21.17 dBm** (≈ 131 mW) |

<!-- Describe the setup: U.FL-to-SMA pigtail, external attenuator and the reference level offset used to compensate it. -->

That is about 0.8 dB below the +22 dBm PA setting. The figure includes the IPD and RF switch losses and the pigtail. The DSA815 level uncertainty (< 1.5 dB) is larger than that difference, so the result is consistent with the expected front-end loss.

## Known issues / notes for next revision

- J6 pins 1 and 17 tie the board's 3V3 to the header. Add a jumper or 0 Ω (DNP) before any use as a Pi HAT.
- The power mux status output is unused. Routing it to a GPIO would let firmware know the active power source.
- The TPS631000 output capacitance is 2 × 22 µF in 0603. Check the effective capacitance under DC bias against TI's 10.4 µF minimum; TI recommends 47 µF.
- R11 and R12 share the same LCSC / NextPCB part numbers in the BOM, a copy-paste error. The MPN is correct.

## Video

Design walkthrough and test on the **ELECTGPL** YouTube channel (Spanish):
<!-- add link -->
https://www.youtube.com/@Electgpl

## License

<!-- choose one and add the LICENSE file -->
Hardware design files are released under the **CERN Open Hardware Licence Version 2 – Strongly Reciprocal (CERN-OHL-S-2.0)**.

## Author

**Sebastián Caccavallo – ELECTGPL**
Buenos Aires, Argentina
