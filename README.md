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
subscription: the Raspberry Pi Pico W connects to your Wi-Fi network or provides
its own access point for setup.

## Current Features

- 33-button, responsive web remote
- Ten preconfigured LG TV NEC commands
- Preconfigured Yamaha RX-SL80 NEC commands
- Six preconfigured TDC set-top box commands
- Device-specific button colors: blue for TV, green for set-top box, and yellow for Yamaha
- Custom button labels and IR codes
- Browser-local persistent button configuration
- NEC, NEC2, Samsung, Sony SIRC, RC5, RC6, Panasonic Kaseikyo, JVC, LG, and
  TDC protocol selection
- Physical power-button support on GPIO 17
- Serial control by pressing `P`
- Captive-portal-style redirect to the remote UI
- Wi-Fi provisioning with credentials stored in LittleFS
- Automatic connection and retry with SoftAP fallback
- mDNS access at `http://ir-remote.local/` when connected to Wi-Fi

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

At startup, the Pico W connects to the saved Wi-Fi network if credentials are
available. If there are no saved credentials or the connection fails, it starts
this Wi-Fi access point:

- SSID: `PicoW-IR-Remote`
- Password: `12345678`

Connect to the access point and open:

<http://192.168.4.1/>

In **Settings**, enter your Wi-Fi network name and password and select
**Connect & Save**. Credentials are saved only after a successful connection.
If the connection fails, the access point is restored and previously saved
credentials are preserved. Because the Pico W cannot operate as an access point
and Wi-Fi client simultaneously, the access point stops during the connection
attempt.

Once connected to your Wi-Fi network, open <http://ir-remote.local/> or use the
Pico W's IP address shown in the serial console. If Wi-Fi is lost, the device
retries the saved network every 60 seconds without starting the access point.

The English-language web interface is titled **Universal IR Remote** and
includes ten LG TV NEC commands, six Cisco ISB2201 TDC commands, and 17 Yamaha
RX-SL80 NEC commands, in that device order. TV buttons are blue, set-top box
buttons are green, and Yamaha buttons are yellow.
Open **Settings** to change a button label, protocol, HEX code, and bit
length. The configuration is stored in browser `localStorage`, so it remains
available after a reload but is not shared between browsers or devices.
Button-order updates preserve existing saved button configurations.

For HEX codes, enter the complete frame in transmission order, most significant
bit first, without `0x`. The web interface enforces each protocol's supported
bit length. Firmware validation also rejects values that do not fit in the
selected frame.

### LG TV commands

The TV buttons use NEC protocol with 32-bit frames:

| Button | Frame |
|---|---:|
| TV_POWER | `0x20DF10EF` |
| TV_VOL+ | `0x20DF40BF` |
| TV_MUTE | `0x20DF906F` |
| TV_VOL- | `0x20DFC03F` |
| HDMI1 | `0x20DF738C` |
| HDMI2 | `0x20DF33CC` |
| HDMI3 | `0x20DF9768` |
| HDMI4 | `0x20DF5BA4` |
| NETFLIX | `0x20DF6A95` |
| 1-YOUTUBE | `0x20DF8877` |

Tapping `1-YOUTUBE` simulates holding the TV's number 1 button for two
seconds, sending the initial NEC frame followed by standard NEC repeat frames
at approximately 110 ms intervals. The duration is configurable with the
`YOUTUBE_HOLD_DURATION_MS` firmware constant.

### TDC set-top box commands

The preconfigured buttons are `STB_CH+`, `STB_CH−`, `STB_OK`, `STB_GUIDE`,
`STB_MUTE`, and `STB_INFO`. Their defaults come from the
[Cisco ISB 2201 JP1 upgrade](https://cdn.jsdelivr.net/gh/hifiremote/deviceupgrades@main/DVR_PVR/Cisco%20ISB%202201.rmdu).
That upgrade identifies protocol PID `01 EE` as TDC, with
`ProtocolParms=0 6 10` (TDC-38, device 6, subdevice 10). Its `Function.hex`
values are 7-bit function fields, not complete IR frames; the `FixedData`
bytes are also not transmitted as a standalone frame. The full frame is built
as a fixed start bit, the 5-bit device, the 5-bit subdevice, and the 7-bit
function, MSB first: `0x20000 | (6 << 12) | (10 << 7) | function`.

| Button | Function field | Full 18-bit frame |
|---|---:|---:|
| STB_CH− | `0x2D` | `0x2652D` |
| STB_CH+ | `0x29` | `0x26529` |
| STB_OK | `0x1E` | `0x2651E` |
| STB_GUIDE | `0x3E` | `0x2653E` |
| STB_MUTE | `0x52` | `0x26552` |
| STB_INFO | `0x2E` | `0x2652E` |

The TDC-38 reference specifies a 38 kHz carrier, 315 µs timing units, a
fixed `1,-1` start bit, and data bits encoded as mark/space for 1 and
space/mark for 0. Its repeat sequence retransmits the whole frame after an
89 ms space. The JP1 PID `01 EE` entry is specifically the no-repeat executor;
the interface sends one complete TDC frame per button tap and does not
implement hold-to-repeat for the set-top box commands. See the
[JP1 TDC executor definition](https://github.com/nandub/RemoteMaster/blob/master/km/protocols.ini)
and the
[TDC-38 IRP definition](https://github.com/bengtmartensson/IrpTransmogrifier/blob/master/src/main/resources/IrpProtocols.xml).

**Cisco ISB2201MAG compatibility is awaiting hardware testing.** The command
defaults are derived from the cited upgrade; successful operation on a
physical set-top box has not been verified.

The serial console at 115200 baud reports Wi-Fi connection status, SSID, IP
address, and IR transmissions; it never prints the Wi-Fi password. Sending
`P` or `p` over serial also transmits the configured power NEC frame.

## Roadmap

### User Interface
- [ ] Support continuous transmission while holding a button.
- [ ] Allow users to add, remove and rearrange buttons.
- [ ] Support multiple remote control profiles.
- [ ] Implement programmable command sequences (macros).
- [ ] Add configuration import and export in JSON format.

### Connectivity
- [x] Implement captive portal-based Wi-Fi provisioning.
- [x] Store Wi-Fi credentials in LittleFS after a successful connection.
- [x] Automatically connect to the saved Wi-Fi network on startup.
- [x] Start a SoftAP if no credentials are stored or the saved network is unavailable at startup.
- [x] Automatically retry connecting every 60 seconds if the Wi-Fi connection is lost during operation.
- [x] Support mDNS for hostname-based access (ir-remote.local).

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
- [ ] Add a blue LED for Wi-Fi status indication.
  - Fast blinking (5 Hz): Disconnected / reconnecting.
  - Slow blinking (1 Hz): SoftAP mode.
  - Solid blue: Connected to a Wi-Fi network.

### Documentation and Distribution
- [ ] Add a complete wiring diagram.
- [ ] Document supported and tested IR protocols.
- [ ] Add screenshots of the web interface.
- [ ] Provide a combined UF2 image for single-step installation.
- [ ] Create a database of verified device-specific IR codes.

---

Ideas, suggestions and contributions are always welcome.

