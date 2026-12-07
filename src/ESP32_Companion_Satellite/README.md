# Build from Source (Advanced Users)

This directory contains the application source code for ESP32 Companion Satellite, developed by Media4Kids.

The source code is intended for advanced users who wish to compile, customise or adapt the firmware for their specific hardware using Arduino IDE.

For most users, the Web Installer remains the recommended installation method.

## Installation Options

| Method | Recommended For |
|---|---|
| Web Installer | General users |
| Arduino IDE | Advanced users and developers |
| Custom Hardware Drivers | Users with different hardware revisions |

## Build Instructions

Before compiling the firmware, you will need to install the required Arduino libraries and obtain the appropriate hardware drivers for your development board.

Please refer to:

- [Build Instructions](BUILD.md)
- [Third-Party Dependencies](THIRD_PARTY.md)

## Hardware Compatibility Notice

Different LCD hardware revisions have been reported for this ESP32-P4 development board, even when purchased from the same supplier.

The precompiled firmware available through the Web Installer has been tested on the developer's hardware. Compatibility with all hardware revisions is not guaranteed.

Reported symptoms of hardware incompatibility include:

- Black screen
- Horizontal lines
- Incorrect display colours
- Display corruption
- Failure to initialise the display

Some users may need to use the hardware drivers supplied with their specific board revision.

## Third-Party Hardware Drivers

Some third-party hardware driver files are not included in this repository because their redistribution permissions have not been confirmed.

Users should obtain these files from their board manufacturer or original hardware supplier.

## Before Installing

It is strongly recommended that you obtain a copy of the original factory firmware or recovery files before installing custom firmware.

This may allow you to restore the device if compatibility issues occur.

## Contributions

Hardware compatibility reports, bug reports and improvements are welcome.

If you successfully adapt the firmware to another hardware revision, please consider sharing your findings through GitHub Issues or Pull Requests.

Please do not submit third-party files unless their redistribution permissions have been confirmed.

## Project Home

[ESP32 Companion Satellite](../../README.md)

Developed by Media4Kids.

https://media.song4kids.com/
