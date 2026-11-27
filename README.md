# ESP32 Companion Satellite

### An affordable 32-key touchscreen control surface for Bitfocus Companion

ESP32 Companion Satellite is a low-cost, network-connected touchscreen control surface designed for Bitfocus Companion. Built around an ESP32-P4 with a 7-inch capacitive touchscreen, it provides a 32-key control interface inspired by the Elgato Stream Deck XL.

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
