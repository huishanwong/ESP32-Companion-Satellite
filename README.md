# ESP32 Companion Satellite

### An affordable 32-key touchscreen control surface for Bitfocus Companion

ESP32 Companion Satellite is a low-cost, network-connected touchscreen control surface designed for Bitfocus Companion. Built around an ESP32-P4 with a 7-inch capacitive touchscreen, it provides a 32-key control interface inspired by the Elgato Stream Deck XL.

<img width="939" height="1080" alt="HowItWorks" src="https://github.com/user-attachments/assets/b3a28b04-1470-4d81-ae8e-e9ef0d5de845" />

## Why This Project?

The Elgato Stream Deck XL is an excellent control surface for live production, broadcasting, presentations, and AV automation. However, its relatively high price can make it difficult to justify purchasing multiple units, particularly for churches, small production teams, and budget-conscious users.

This project explores a more affordable alternative using a commercially available ESP32-P4 touchscreen development board.

Instead of physical LCD keys, the device uses a large capacitive touchscreen to provide 32 full-colour virtual buttons, arranged in an 8 × 4 layout.

## How It Works

**This device is NOT a standalone Bitfocus Companion system.**

Bitfocus Companion must be running on a separate computer, such as:

- Windows PC
- Mac
- Linux PC
- Raspberry Pi

The ESP32-P4 connects to the Companion server over a local network using the Companion Satellite protocol.

It acts purely as a remote control surface, receiving button images and feedback from Companion and sending touch-based button presses back to the server.

All button configurations, actions, connections, and automation logic are managed by Bitfocus Companion, not by the ESP32 itself.

The device supports both wired Ethernet and wireless Wi-Fi connections. No permanent USB connection to the Companion host computer is required.

## Key Features

- 32 full-colour virtual buttons in an 8 × 4 layout
- 7-inch capacitive touchscreen
- 1024 × 600 display resolution
- Real-time button image and feedback updates
- Companion Satellite protocol support
- Wired Ethernet connectivity
- Wireless Wi-Fi connectivity
- Automatic network and Companion reconnection
- Built-in Wi-Fi network scanner
- On-device configuration with a virtual keyboard
- Persistent configuration storage
- Adjustable display brightness
- Customisable mDNS hostname
- Network status and Wi-Fi signal indicators
- FPS and CPU usage monitoring
- Built-in web-based screen capture utility
- PNG and BMP screenshot downloads
- Web-based diagnostic information and downloadable reports

## Hardware

The current firmware is developed and tested using the following hardware:

| Specification | Details |
|---|---|
| Development Board | JC1060P470C_I_W_Y |
| Processor | ESP32-P4 |
| Wireless Connectivity | ESP32-C6 |
| Display | 7-inch capacitive touchscreen |
| Resolution | 1024 × 600 |
| Flash Memory | 16 MB |
| PSRAM | 32 MB |
| Ethernet | 100 Mbps RJ45 |
| Power Supply | USB-C |

Support for other ESP32-P4 touchscreen boards has not yet been tested.

## Typical Applications

- Church AV and live streaming
- Live video production
- Broadcast control
- PTZ camera control
- Presentation control
- Audio and lighting control
- Studio automation
- Additional Companion control surfaces

## Built-in Web Utility

The device includes a lightweight web interface accessible from a computer, tablet, or smartphone on the same local network.

The default address is:

http://esp32-companion.local/

The web utility provides two main functions:

### Screen Capture

- Capture the current touchscreen display
- Preview screenshots in a web browser
- Download screenshots in PNG or BMP format

### Diagnostics

- Device and firmware information
- Network and Companion connection status
- Memory usage
- Display performance
- Button image processing statistics
- Reconnection statistics
- Downloadable diagnostic reports

## Project Status

**Current development version: v0.13.2**

The project is currently feature-complete and undergoing real-world testing before its first official public release.

The following items are planned for the public release:

- Firmware binaries
- Installation instructions
- User documentation
- Source code
- Browser-based firmware installer, subject to compatibility testing

## Acknowledgements

This project is made possible by the excellent work of the Bitfocus Companion development team and the open-source community.

- [Bitfocus Companion](https://bitfocus.io/companion)
- [Companion Satellite](https://github.com/bitfocus/companion-satellite)
- [Arduino ESP32](https://github.com/espressif/arduino-esp32)
- [LVGL](https://lvgl.io/)

This is an independent project and is not officially affiliated with Bitfocus or Elgato.

---

**Developed by Media4Kids**

https://media.song4kids.com/

---

## Screenshots
**ATEM Mini Pro**

<img width="1024" height="600" alt="ESP32_20261127_230918" src="https://github.com/user-attachments/assets/bf9ce96c-43c3-467b-8fba-91be22164c12" />

**PTZ**

<img width="1024" height="600" alt="ESP32_20261127_230935" src="https://github.com/user-attachments/assets/72971d7c-98c7-4154-827b-b2c6d773db38" />

**ProPresenter**

<img width="1024" height="600" alt="ESP32_20261127_231037" src="https://github.com/user-attachments/assets/b8e5c44d-c5fe-405b-bd11-bf397e001d50" />

**OBS Studio**

<img width="1024" height="600" alt="ESP32_20261127_231057" src="https://github.com/user-attachments/assets/1b3c1868-6920-4c80-8028-bceaae0eaf11" />

**Network Setting**

<img width="1024" height="600" alt="ESP32_20261127_231150" src="https://github.com/user-attachments/assets/992a696b-0166-4d78-a679-98b5a10d4367" />

**Companion Setting**

<img width="1024" height="600" alt="ESP32_20261127_231202" src="https://github.com/user-attachments/assets/428bd797-5856-4225-b95d-671d35d6eb33" />

**Display Setting**

<img width="1024" height="600" alt="ESP32_20261127_231212" src="https://github.com/user-attachments/assets/88805da9-14b4-457d-98c9-3be42583cf5c" />

**Web Utility**

<img width="884" height="1188" alt="WebUtility1" src="https://github.com/user-attachments/assets/0dc29116-f929-4546-942e-7e0599f56d40" />
<img width="884" height="1188" alt="WebUtility2" src="https://github.com/user-attachments/assets/13dfa4b3-fd0c-4025-a321-eebf3845f0bb" />
