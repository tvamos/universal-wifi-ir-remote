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

*Working prototype built around the Raspberry Pi Pico W.*

## Give your old remote-controlled devices a second life.

This project started with a simple idea: controlling an old Yamaha AV receiver
from a smartphone, using a microcontroller, an infrared LED, a resistor,
and just three solder joints.

The result is a configurable infrared remote control accessible from any
device with a web browser. It requires no application, cloud service, or
subscription: the Raspberry Pi Pico W creates its own Wi-Fi access point.

## Current Features

- 17-button, responsive web remote
- Preconfigured Yamaha RX-SL80 NEC commands
- Custom button labels and IR codes
- Browser-local persistent button configuration
- NEC, NEC2, Samsung, Sony SIRC, RC5, RC6, Panasonic Kaseikyo, JVC, and LG
  protocol selection
- Physical power-button support on GPIO 17
- Serial control by pressing `P`
- Captive-portal-style redirect to the remote UI

## Hardware

- Raspberry Pi Pico W
- 940 nm infrared LED
- Resistor or transistor IR LED driver
- Optional momentary push button

For a typical 940 nm IR LED, use a suitable resistor or transistor driver.
Do not connect a high-current LED directly to a GPIO.

| Function | Pico W GPIO |
|---|---:|
| IR LED output | 22, active LOW |
| Physical button | 17, active LOW |

Connect the physical button between GPIO 17 and GND. The pin has its internal
pull-up enabled.

## Project Structure

```text
PicoW-Uni-IR-Remote/
  platformio.ini           PlatformIO build configuration
  data/index.html          Web interface stored in LittleFS
  src/main.cpp             Wi-Fi, HTTP, IR, and button logic
PicoW-Blink/               Simple Pico W blink example
docs/images/               Project photographs
```

## Build and Flash

The firmware is built with PlatformIO. The configuration in
`PicoW-Uni-IR-Remote/platformio.ini` targets the Earle Philhower Raspberry Pi
Pico Arduino core and uses the IRremote library.

The repository ZIP includes prebuilt `firmware.uf2` and `littlefs.uf2` files at
its top level. Version releases also provide these files and the raw
`littlefs.bin` for use with picotool. GitHub provides source archives for each
release on the
[Releases](https://github.com/tvamos/universal-wifi-ir-remote/releases) page.

### Flash a release without VS Code

Download the repository ZIP or `firmware.uf2` and `littlefs.uf2` from the same
release. No extra flashing software is needed.

1. Hold the Pico W's **BOOTSEL** button while connecting it to your computer
   over USB, then release the button.
2. Open the `RPI-RP2` drive and copy `firmware.uf2` onto it. The Pico W will
   reboot when the copy finishes.
3. Unplug the Pico W. Hold **BOOTSEL** while reconnecting it to enter BOOTSEL
   mode again. Copy `littlefs.uf2` to the `RPI-RP2` drive; the Pico W will
   reboot when the copy finishes.

The `littlefs.uf2` image is placed at the filesystem address for this project's
current Pico W flash layout. Flashing only `firmware.uf2` does not install the
web interface.

### Build and flash from source

Open the repository in VS Code with the PlatformIO extension, select the
`PicoW-Uni-IR-Remote` folder, and run:

```bash
cd PicoW-Uni-IR-Remote
pio run
pio run -t upload
pio run -t uploadfs
```

Use BOOTSEL mode if the board is not detected by the normal upload process.
Upload the firmware and LittleFS filesystem before connecting to the remote.
The upload order can be firmware, then filesystem, or filesystem, then
firmware.

## Use

After startup, the Pico W exposes this Wi-Fi access point:

- SSID: `PicoW-IR-Remote`
- Password: `12345678`

Connect to it and open:

<http://192.168.4.1/>

The default UI is in English and includes Yamaha RX-SL80 codes.
Open **Settings** to change a button label, protocol, HEX code, and bit
length. The configuration is stored in browser `localStorage`, so it remains
available after a reload but is not shared between browsers or devices.

For HEX codes, enter the complete frame in transmission order, most significant
bit first, without `0x`. The web interface enforces each protocol's supported
bit length. Firmware validation also rejects values that do not fit in the
selected frame.

The serial console at 115200 baud reports the access-point address and IR
transmissions. Sending `P` or `p` over serial also transmits the configured
power NEC frame.

## Roadmap

### User Interface
- [ ] Support continuous transmission while holding a button.
- [ ] Allow users to add, remove and rearrange buttons.
- [ ] Support multiple remote control profiles.
- [ ] Implement programmable command sequences (macros).
- [ ] Add configuration import and export in JSON format.

### Connectivity
- [ ] Support connection to an existing Wi-Fi network.
- [ ] Add browser-based Wi-Fi configuration.
- [ ] Implement automatic fallback to Access Point mode.
- [ ] Add mDNS support for easier access.

### Firmware
- [ ] Store remote control configurations on the device.
- [ ] Allow configuration of physical button functions.
- [ ] Add support for additional IR protocols.
- [ ] Implement IR command learning using an optional IR receiver.
- [ ] Support over-the-air (OTA) firmware updates.

### Hardware
- [ ] Add support for ESP32.
- [ ] Design an optional high-current IR LED driver.
- [ ] Design a dedicated PCB in KiCad.
- [ ] Design a 3D-printable enclosure.
- [ ] Evaluate battery-powered operation.

### Documentation and Distribution
- [ ] Add a complete wiring diagram.
- [ ] Document supported and tested IR protocols.
- [ ] Add screenshots of the web interface.
- [ ] Provide a combined UF2 image for single-step installation.
- [ ] Create a database of verified device-specific IR codes.

---

Ideas, suggestions and contributions are always welcome.

