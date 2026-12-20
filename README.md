# Universal Wi-Fi IR Remote

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

Copyright © 2026 Tamás Vámos

This project is licensed under the GNU General Public License v3.0.

If you incorporate this project into a commercial product, please publicly
acknowledge the original project and its author, and let me know through GitHub.

I would love to know where and how my work is being used.

---

![Universal Wi-Fi IR Remote](docs/images/IMG_6017.JPEG)
![Universal Wi-Fi IR Remote](docs/images/IMG_6018.JPEG)

*Concept illustration of the Raspberry Pi Pico W implementation.*

## Give your old remote-controlled devices a second life.

This project started with a simple idea: controlling an old Yamaha AV receiver
from a smartphone, using a microcontroller, an infrared LED, a resistor,
and just three solder joints.

The idea soon grew into something more universal.

A fully configurable infrared remote control, accessible from any device
with a web browser. No dedicated application, no cloud services,
no subscriptions. Just your local Wi-Fi network.

## Planned Features

- Browser-based remote control with a responsive user interface
- Customizable buttons, labels and infrared commands
- Individually selectable IR protocols
- Persistent configuration storage
- Physical button support
- Support for multiple microcontroller platforms

## Target Hardware

- Raspberry Pi Pico W
- ESP32-C3 Super Mini

## Project Philosophy

Keep the hardware simple, the software flexible, and the documentation useful.

## Project Status

Early development. Contributions, suggestions and ideas are welcome.

## Project Structure

```text
include/                    Shared public headers
src/common/                 IR, configuration, and web UI code
src/platform/pico_w/        Raspberry Pi Pico W implementation
src/platform/esp32_c3/      ESP32-C3 implementation
pico_w/                     Pico SDK CMake project
esp32_c3/                   ESP-IDF CMake project
docs/                       Documentation and assets
```

## Hardware Connections

| Function | Pico W | ESP32-C3 Super Mini |
|---|---:|---:|
| IR LED output | GPIO 15 | GPIO 8 |
| Physical button | GPIO 14, active low | GPIO 9, active low |

Use a suitable IR LED resistor or transistor driver; do not drive a high-current IR LED directly from a GPIO.

## Build for Raspberry Pi Pico W

Install the Pico SDK and set `PICO_SDK_PATH`.

```powershell
cmake -S pico_w -B build/pico_w -DPICO_BOARD=pico_w
cmake --build build/pico_w --parallel
```

Flash `build/pico_w/universal_ir_remote.uf2` by mounting the Pico in BOOTSEL mode.

## Build for ESP32-C3 Super Mini

Install ESP-IDF 5.x, open an ESP-IDF terminal, and run:

```powershell
idf.py -C esp32_c3 set-target esp32c3
idf.py -C esp32_c3 -p COMx flash monitor
```

## Configuration

On first boot or after Wi-Fi configuration fails, the device starts an access point:

- SSID: `Universal-IR-Remote`
- Password: `irremote123`

Open `http://192.168.4.1` (Pico W) or the ESP32-C3 access-point address in a browser. Use the web interface to configure buttons and Wi-Fi credentials. Reboot after changing Wi-Fi credentials.

The ESP32-C3 stores configuration in NVS. The Pico W stores configuration in the final flash sector. NEC commands and raw timings are supported; the web UI currently exposes NEC code values and stores them as a 16-bit command plus address `0x04`.

## Platform Branches

Platform-specific source and build instructions are maintained separately:

- `pico-w` — Raspberry Pi Pico W implementation using the Pico SDK
- `esp32-c3` — ESP32-C3 Super Mini implementation using ESP-IDF

The shared project goals and licensing information remain on `main`. Select a platform branch for source code and flashing instructions.



