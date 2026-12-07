# ESP32 Companion Satellite

### An affordable 32-key touchscreen control surface for Bitfocus Companion

**32 virtual keys. One touchscreen. A fraction of the cost.**

ESP32 Companion Satellite is a low-cost, network-connected touchscreen control surface for [Bitfocus Companion](https://bitfocus.io/companion). Built around an ESP32-P4 development board with a 7-inch capacitive touchscreen, it provides 32 full-colour virtual keys in an 8 × 4 layout inspired by the Elgato Stream Deck XL.

<p align="center">
  <img src="https://github.com/user-attachments/assets/bf9ce96c-43c3-467b-8fba-91be22164c12" width="48%" alt="ATEM Mini Pro control surface">
  <img src="https://github.com/user-attachments/assets/72971d7c-98c7-4154-827b-b2c6d773db38" width="48%" alt="PTZ camera control surface">
</p>

> [!IMPORTANT]
> This is **not a standalone Bitfocus Companion system**. Bitfocus Companion must be running on a separate Windows PC, Mac, Linux computer or Raspberry Pi. The ESP32-P4 acts solely as a network-connected control surface.

## Quick Installation

Install ESP32 Companion Satellite directly from your web browser.

[![Web Installer](https://img.shields.io/badge/Web%20Installer-Install%20Firmware-blue?style=for-the-badge)](https://huishanwong.github.io/ESP32-Companion-Satellite/)

> [!IMPORTANT]
> Use USB-C Port 7 (Full-Speed) when installing
> the firmware via the Web Installer.

**Current firmware: v0.13.2 (Preview)**

No Arduino IDE or programming knowledge is required. Please check the supported hardware and read the installation warnings before proceeding.

> [!WARNING]
> Different LCD revisions have been reported for this development board. The precompiled firmware has been tested on the developer's hardware, but may not work correctly on earlier LCD revisions. Before installing, obtain the original factory firmware and recovery instructions from your supplier, and back up the existing flash if possible. Do not proceed if you are unsure about hardware compatibility or cannot restore the original firmware.

## Build from Source (Advanced Users)

The Arduino application source code is available for users who wish to compile, customise or adapt the firmware for their specific hardware.

- [Arduino Source Code](src/ESP32_Companion_Satellite/)
- [Build Instructions](src/ESP32_Companion_Satellite/BUILD.md)
- [Third-Party Dependencies](src/ESP32_Companion_Satellite/THIRD_PARTY.md)

Some third-party hardware driver files are not included because their redistribution permissions have not been confirmed. Obtain the appropriate drivers from your board manufacturer or supplier. The build instructions and dependency list are preliminary and have not yet been verified through a complete clean build.

Hardware compatibility reports and contributions are welcome.

## Why This Project?

The Elgato Stream Deck XL is an excellent control surface for live production, broadcasting, presentations and AV automation. However, its relatively high price can make purchasing multiple units difficult to justify, particularly for churches, small production teams and budget-conscious users.

This project explores a more affordable alternative using a commercially available ESP32-P4 touchscreen development board. Instead of individual physical LCD keys, it uses a single capacitive touchscreen to simulate the 32-key layout of a Stream Deck XL.

The aim is to make additional Companion control surfaces more accessible without the cost of purchasing multiple dedicated hardware controllers.

## How It Works

<p align="center">
  <img src="https://github.com/user-attachments/assets/b3a28b04-1470-4d81-ae8e-e9ef0d5de845" width="560" alt="System architecture showing the ESP32 control surface, Companion host and controlled equipment">
</p>

The ESP32-P4 connects to a separate Companion host over the local network using the Companion Satellite protocol.

- Companion sends button images and feedback to the ESP32-P4.
- The ESP32-P4 displays these images as interactive touchscreen buttons.
- Touch-based button presses are sent back to Companion.
- Companion executes the configured actions and controls the connected equipment and software.

All button configurations, actions, connections and automation logic are managed by Bitfocus Companion, not by the ESP32 itself.

Both wired Ethernet and wireless Wi-Fi are supported. No permanent USB connection to the Companion host is required, although the ESP32 board requires its own USB-C power supply.

## Key Features

### Control Surface

- 32 full-colour virtual buttons in a fixed 8 × 4 layout
- 7-inch capacitive touchscreen with 1024 × 600 resolution
- Companion Satellite protocol support
- Real-time button image and feedback updates
- Progressive button image updates

### Network Connectivity

- Wired Ethernet and wireless Wi-Fi
- Built-in Wi-Fi network scanner
- Automatic network and Companion reconnection
- Network status and Wi-Fi signal indicators
- Customisable mDNS hostname

### On-device Configuration

- Dedicated Network, Companion and Display settings tabs
- On-screen virtual keyboard
- Persistent configuration storage
- Adjustable display brightness
- FPS and CPU usage monitoring

### Web Utility

- Browser-based screen capture and preview
- PNG and BMP screenshot downloads
- Device, network and performance diagnostics
- Downloadable diagnostic reports

## Hardware

The current firmware has been developed and tested on the following touchscreen development board:

| Specification | Details |
|---|---|
| Development Board | JC1060P470C_I_W_Y (V2) |
| Processor | ESP32-P4 (before v3.0) |
| Wireless Connectivity | ESP32-C6 |
| Display | 7-inch capacitive touchscreen |
| Resolution | 1024 × 600 |
| Flash Memory | 16 MB |
| PSRAM | 32 MB |
| Ethernet | 100 Mbps RJ45 |
| Power Supply | USB-C |

Compatibility with other ESP32-P4 touchscreen boards has not yet been tested.

### LCD Hardware Compatibility

Different LCD revisions have been reported, including earlier and newer versions of the display. A community user reported resolving display corruption by modifying two hardware driver files. The exact changes and compatibility across revisions have not yet been verified.

If you experience horizontal lines, incorrect colours or a black screen, the display driver may be incompatible with your hardware. A black screen combined with unavailable network access may also indicate a firmware startup or configuration problem.

Do not repeatedly flash incompatible firmware. Check the board and LCD revision, consult the supplier's recovery instructions and, if necessary, restore the original factory firmware. Advanced users may refer to the [Build Instructions](src/ESP32_Companion_Satellite/BUILD.md) to investigate using revision-specific drivers.

### USB-C Port Selection

The ESP32-P4 development board has two USB-C ports:

| USB-C Port | Recommended Use |
|---|---|
| Port 7 (Full-Speed) | Firmware installation and serial communication |
| Port 9 (High-Speed) | Normal operation and power supply |

If your computer does not detect the device:

- Make sure you are using Port 7.
- Use a USB cable that supports data transfer.
- Connect directly to your computer without a USB hub.
- Try a USB-A to USB-C cable if a USB-C to USB-C cable does not work.

After installation, disconnect the board and reconnect it to a stable USB power supply via Port 9.

## Typical Applications

- Church AV and live streaming
- Live video production and broadcast control
- PTZ camera control
- Presentation control
- Audio and lighting control
- Studio automation
- Additional Companion control surfaces

## Screenshots

### Control Surface Examples

The following screenshots show example button configurations managed by Bitfocus Companion. They are not built-in equipment-specific control modules in the ESP32 firmware.

<table>
  <tr>
    <th>ATEM Mini Pro</th>
    <th>PTZ Camera Control</th>
  </tr>
  <tr>
    <td><img src="https://github.com/user-attachments/assets/bf9ce96c-43c3-467b-8fba-91be22164c12" width="512" alt="ATEM Mini Pro buttons"></td>
    <td><img src="https://github.com/user-attachments/assets/72971d7c-98c7-4154-827b-b2c6d773db38" width="512" alt="PTZ camera buttons"></td>
  </tr>
  <tr>
    <th>ProPresenter</th>
    <th>OBS Studio</th>
  </tr>
  <tr>
    <td><img src="https://github.com/user-attachments/assets/b8e5c44d-c5fe-405b-bd11-bf397e001d50" width="512" alt="ProPresenter buttons"></td>
    <td><img src="https://github.com/user-attachments/assets/1b3c1868-6920-4c80-8028-bceaae0eaf11" width="512" alt="OBS Studio buttons"></td>
  </tr>
</table>

### On-device Settings

<table>
  <tr>
    <th>Network</th>
    <th>Companion</th>
    <th>Display</th>
  </tr>
  <tr>
    <td><img src="https://github.com/user-attachments/assets/992a696b-0166-4d78-a679-98b5a10d4367" width="340" alt="Network settings"></td>
    <td><img src="https://github.com/user-attachments/assets/428bd797-5856-4225-b95d-671d35d6eb33" width="340" alt="Companion settings"></td>
    <td><img src="https://github.com/user-attachments/assets/88805da9-14b4-457d-98c9-3be42583cf5c" width="340" alt="Display settings"></td>
  </tr>
</table>

## Built-in Web Utility

The device includes a lightweight web interface accessible from a computer, tablet or smartphone on the same local network.

Default address: **[http://esp32-companion.local/](http://esp32-companion.local/)**

If mDNS is unavailable on your network, use the device's IP address instead.

<table>
  <tr>
    <th>Screen Capture</th>
    <th>Diagnostics</th>
  </tr>
  <tr>
    <td><img src="https://github.com/user-attachments/assets/0dc29116-f929-4546-942e-7e0599f56d40" width="442" alt="Screen Capture web utility"></td>
    <td><img src="https://github.com/user-attachments/assets/13dfa4b3-fd0c-4025-a321-eebf3845f0bb" width="442" alt="Diagnostics web utility"></td>
  </tr>
</table>

### Screen Capture

- Capture the current touchscreen display
- Preview screenshots in a web browser
- Download screenshots in PNG or BMP format

### Diagnostics

- Device and firmware information
- Network and Companion connection status
- Memory usage and display performance
- Button image processing statistics
- Reconnection statistics
- Copy or download diagnostic reports

Diagnostic information is refreshed manually rather than continuously in the background.

## Camera & Privacy

Although the development board includes an onboard camera, this firmware does not initialise or use it.

- No camera drivers are used by the application.
- No camera image capture, recording or streaming is implemented.
- The screen capture utility reads only the LCD framebuffer, not the camera.
- The Wi-Fi password is not included in diagnostic reports.

The built-in HTTP interface does not currently require authentication and is intended for use on a trusted local network. Do not expose it directly to the internet.

The camera is unused at the application level; this does not imply that its electrical power supply has been physically disconnected.

## Project Status

**Current firmware version: v0.13.2**

**Release status: Preview**

The core functionality has been implemented and tested on the supported ESP32-P4 development board.

The browser-based Web Installer has been successfully tested.

The project is currently undergoing real-world testing.

### Firmware Installation

The Web Installer is the recommended installation method for compatible hardware. Advanced users can also [build from source](src/ESP32_Companion_Satellite/) using Arduino IDE and the appropriate hardware drivers.

[Open Web Installer](https://huishanwong.github.io/ESP32-Companion-Satellite/)

### Development Roadmap

- [x] Core control surface functionality
- [x] Ethernet and Wi-Fi connectivity
- [x] On-device configuration
- [x] Screen Capture and Diagnostics
- [x] Browser-based firmware installer
- [x] Arduino application source code published
- [ ] Verify complete build instructions and third-party dependencies
- [ ] Investigate compatibility with additional LCD revisions
- [ ] Improve firmware recovery and troubleshooting guidance
- [ ] Third-party software licensing review
- [ ] Extended real-world stability testing
- [ ] v1.0.0 official release

### Feedback and Support

Bug reports, compatibility reports and feature suggestions are welcome.

[Report an Issue on GitHub](https://github.com/huishanwong/ESP32-Companion-Satellite/issues)

## Acknowledgements

This project is made possible by the excellent work of the Bitfocus Companion development team and the open-source community.

- [Bitfocus Companion](https://bitfocus.io/companion)
- [Companion Satellite](https://github.com/bitfocus/companion-satellite)
- [Arduino ESP32](https://github.com/espressif/arduino-esp32)
- [LVGL](https://lvgl.io/)

This is an independent project and is not officially affiliated with Bitfocus or Elgato.

---

<p align="center">
  <b>Developed by Media4Kids</b><br>
  <a href="https://media.song4kids.com/">media.song4kids.com</a>
</p>
