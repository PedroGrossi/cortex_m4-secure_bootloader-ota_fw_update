# STM32F411RE Secure OTA Bootloader

A learning project: a secure dual-slot (A/B) firmware update system with OTA over WiFi
on an STM32 Nucleo-F411RE (Cortex-M4, 512 KB flash, 128 KB RAM).

## Goals

- Bare-metal **bootloader** that selects and validates the firmware to run.
- **A/B slots** in flash sectors (the F411 has no dual-bank flash), with automatic
  **rollback** when a new image fails to confirm a healthy boot.
- **Encrypted and authenticated** images (AES + SHA-256 + signature/HMAC).
- **OTA over WiFi** through an ESP8266/ESP32 on UART, with chunked transfer and per-chunk ACK.
- Simple **FreeRTOS app**: I2C sensor (BME280) shown on an I2C OLED (SSD1306).

## Repository layout

| Path          | Content                                               |
|---------------|-------------------------------------------------------|
| `bootloader/` | STM32CubeIDE project: bare-metal bootloader (HAL)     |
| `app/`        | STM32CubeIDE project: main firmware (FreeRTOS later)  |
| `tools/`      | PC-side Python tools (image packaging, OTA server)    |
| `docs/`       | Design decisions and learning notes                   |

## Architecture overview

_To be filled in as the design is decided (see [docs/decisions.md](docs/decisions.md))._

## Status

| Phase | Description                         | Status      |
|-------|-------------------------------------|-------------|
| 0     | Setup, repo, blink test             | In progress |
| 1     | Basic bootloader + jump to app      | Not started |
| 2     | A/B slots with rollback             | Not started |
| 3     | FreeRTOS app (sensor + OLED)        | Not started |
| 4     | Cryptography                        | Not started |
| 5     | WiFi OTA                            | Not started |
| 6     | Robustness tests                    | Not started |

## Build and flash

Toolchain: STM32CubeIDE 1.19 (GCC arm-none-eabi, ST-Link).

1. Import both projects into a CubeIDE workspace:
   *File → Import → General → Existing Projects into Workspace* → select the repo root.
   (The CubeIDE project for `app/` is named `App`.)
2. Build each project (hammer icon).
3. Flash with the debugger, or with STM32CubeProgrammer.

_Flashing order and addresses are defined in Phase 1._
