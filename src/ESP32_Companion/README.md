## Build from Source (Advanced Users)

For users who prefer to compile and upload the firmware using Arduino IDE, the application source code is available in the `src` directory.

Some third-party hardware driver files are not included in this repository because their redistribution permissions have not been confirmed.

Users will need to obtain the appropriate hardware drivers from their board manufacturer and install the required Arduino libraries.

Please refer to:

- [Build Instructions](BUILD.md)
- [Third-Party Dependencies](THIRD_PARTY.md)

### Hardware Compatibility Notice

Different LCD hardware revisions have been reported for this ESP32-P4 development board, even when purchased from the same supplier.

If you experience a black screen, horizontal lines or display corruption, you may need to use the hardware drivers supplied with your specific board revision.

The precompiled firmware available through the Web Installer has been tested on the developer's hardware. Compatibility with all hardware revisions is not guaranteed.
