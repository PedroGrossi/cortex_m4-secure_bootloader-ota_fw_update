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

Flash layout (details and rationale in [docs/decisions.md](docs/decisions.md)):

| Region                    | Sectors | Start address | Size   |
|---------------------------|---------|---------------|--------|
| Bootloader                | 0–2     | `0x0800_0000` | 48 KB  |
| Metadata                  | 3       | `0x0800_C000` | 16 KB  |
| Persistent data           | 4       | `0x0801_0000` | 64 KB  |
| Staging (reserved)        | 5       | `0x0802_0000` | 128 KB |
| Slot A                    | 6       | `0x0804_0000` | 128 KB |
| Slot B                    | 7       | `0x0806_0000` | 128 KB |

Each release of the app is built twice, once linked for slot A and once for slot B.
The bootloader boots the active slot and falls back to the other one on failure.

## Status

| Phase | Description                         | Status      |
|-------|-------------------------------------|-------------|
| 0     | Setup, repo, blink test, memory map | Done        |
| 1     | Basic bootloader + jump to app      | In progress (1.1–1.5 done; 1.6 write protection next) |
| 2     | A/B slots with rollback             | Not started |
| 3     | FreeRTOS app (sensor + OLED)        | Not started |
| 4     | Cryptography                        | Not started |
| 5     | WiFi OTA                            | Not started |
| 6     | Robustness tests                    | Not started |

## Build and flash

Toolchain: STM32CubeIDE 1.19 (GCC arm-none-eabi, ST-Link).

1. Import both projects into a CubeIDE workspace:
   *File → Import → General → Existing Projects into Workspace* → select the repo root.
   (CubeIDE names the projects after their folders: `bootloader` and `app`; build
   outputs are `<project>/Debug/<project>.elf`.)
2. Build each project (hammer icon).
3. Flash with the debugger, or with STM32CubeProgrammer.

Flash both images with STM32CubeProgrammer (CLI shown; the `.elf` carries the address,
and only the sectors each image covers are erased):

```
STM32_Programmer_CLI -c port=SWD -w bootloader/Debug/bootloader.elf -v -rst   # sectors 0-2
STM32_Programmer_CLI -c port=SWD -w app/Debug/app.elf -v -rst                 # slot A, sector 6
```

Serial log: USART2 via the ST-Link virtual COM port, 115200 8N1
(`minicom -D /dev/ttyACM0 -b 115200`).
