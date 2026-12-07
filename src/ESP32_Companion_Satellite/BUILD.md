# Build Instructions

ESP32 Companion Satellite — Media4Kids

This guide is intended for advanced users who wish to compile and upload the firmware using Arduino IDE.

The build configuration and dependency list are preliminary and may require adjustments for different hardware revisions.

## 1. Install Arduino IDE

Download and install Arduino IDE 2.x from the official Arduino website:

https://www.arduino.cc/en/software

## 2. Install ESP32 Board Support

Open Arduino IDE and go to:

Tools > Board > Boards Manager

Search for:

esp32 by Espressif Systems

Reference version: 3.3.12

Other versions may require modifications to the source code or hardware drivers.

Official ESP32 Arduino documentation:

https://docs.espressif.com/projects/arduino-esp32/en/latest/

## 3. Install Required Libraries

Open:

Sketch > Include Library > Manage Libraries

Install the following library:

| Library | Reference Version |
|---|---|
| LVGL | 8.4.0 |

LVGL 9.x is not a direct replacement for LVGL 8.x and may require source code modifications.

Official LVGL repository:

https://github.com/lvgl/lvgl

Additional dependencies may be required depending on the hardware drivers used.

## 4. Download the Source Code

Download or clone the GitHub repository.

Locate the following directory:

src/ESP32_Companion_Satellite/

The main Arduino sketch is:

ESP32_Companion_Satellite.ino

Make sure the sketch folder name matches the main INO filename.

## 5. Obtain Hardware Drivers

Some hardware-specific driver files are not included in this repository.

Obtain the original Arduino demo source code or Board Support Package (BSP) from your hardware manufacturer or supplier.

Depending on your board revision, you may need:

- LCD panel drivers
- MIPI-DSI display drivers
- Touch controller drivers
- Board pin configuration
- LVGL configuration files
- Hardware initialisation files

Use the drivers that correspond to your specific hardware revision.

See [Third-Party Dependencies](THIRD_PARTY.md) for further information.

Copy the required hardware driver files into the appropriate sketch or library directory, following the manufacturer's original demo structure.

## 6. Arduino IDE Board Configuration

Select:

Tools > Board > ESP32 Arduino > ESP32P4 Dev Module

The following settings are provided as a preliminary reference for the developer's hardware.

| Setting | Reference Configuration |
|---|---|
| Board | ESP32P4 Dev Module |
| ESP32-P4 Revision | Before v3.00 |
| Flash Size | 16 MB |
| PSRAM | Enabled |
| Partition Scheme | 3MB APP / 9.9MB FATFS |
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |

These settings must be checked against your specific hardware and Arduino Core version.

Do not assume that every ESP32-P4 development board uses the same configuration.

## 7. USB-C Port Selection

The reference development board has two USB-C ports.

| USB-C Port | Recommended Use |
|---|---|
| Port 7 (Full-Speed) | Firmware upload and serial communication |
| Port 9 (High-Speed) | Normal operation and power supply |

Use Port 7 when uploading firmware.

Make sure your USB cable supports data transfer.

If the device is not detected:

- Try another USB cable.
- Connect directly to your computer.
- Avoid USB hubs.
- Try a USB-A to USB-C cable.
- Check the available serial ports.
- Consult the manufacturer's instructions for entering Download Mode.

Port numbering may differ on other hardware revisions.

## 8. Compile the Firmware

Open ESP32_Companion_Satellite.ino in Arduino IDE.

Click Verify to compile the firmware.

If compilation fails:

- Check the installed ESP32 Arduino Core version.
- Check the LVGL version.
- Check for missing hardware driver files.
- Check the board configuration.
- Review the compiler error messages.

Do not proceed with uploading until compilation completes successfully.

## 9. Upload the Firmware

Before uploading, make sure you have access to the original factory firmware or recovery files.

Connect the development board using the recommended USB-C programming port.

Select the correct serial port in Arduino IDE.

Click Upload.

Do not disconnect the USB cable during the upload process.

After uploading, disconnect the board and reconnect it to a stable power supply.

## 10. Hardware Compatibility

Different LCD hardware revisions have been reported for this development board.

If the display is corrupted or remains black, the LCD driver or hardware configuration may not be compatible with your board.

Check the following:

- LCD panel model
- LCD controller
- Display resolution
- MIPI-DSI configuration
- LCD timing parameters
- Touch controller
- Board revision
- Power supply

Use the hardware drivers supplied with your specific board revision.

## 11. Troubleshooting

### Device Not Detected

Check the USB-C port, USB cable and serial port selection.

### Black Screen

Check the serial output and hardware initialisation messages.

A black screen may indicate a display driver problem, incorrect board configuration or firmware startup failure.

### Horizontal Lines or Display Corruption

Check LCD driver compatibility and display timing parameters.

### Network Connection Not Available

Check the serial output to determine whether the firmware has completed its startup process.

Also check the Ethernet or Wi-Fi configuration.

### Recovery

If the firmware does not operate correctly, consult the board manufacturer's recovery instructions and restore the original factory firmware where available.

## 12. Reporting Issues

When reporting a problem on GitHub, please include:

- Board model
- Hardware revision
- LCD model, if known
- Supplier or product link
- Arduino IDE version
- ESP32 Arduino Core version
- LVGL version
- Board configuration
- Serial Monitor output
- Photos of the problem

Please remove any Wi-Fi passwords or other sensitive information before sharing logs.

GitHub Issues:

https://github.com/huishanwong/ESP32-Companion-Satellite/issues

## Credits

ESP32 Companion Satellite

Developed by Media4Kids.

https://media.song4kids.com/
