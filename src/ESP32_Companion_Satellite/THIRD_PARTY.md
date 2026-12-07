# Third-Party Dependencies

ESP32 Companion Satellite — Media4Kids

This project relies on third-party software libraries and hardware-specific drivers.

Some dependencies are available as open-source software, while others may be distributed directly by the hardware manufacturer.

The dependency list below is preliminary and is subject to further verification.

## 1. ESP32 Arduino Core

- Developer: Espressif Systems
- Reference version: 3.3.12
- Installation: Arduino IDE Boards Manager

Official repository:

https://github.com/espressif/arduino-esp32

Documentation:

https://docs.espressif.com/projects/arduino-esp32/en/latest/

Please refer to the original repository for licensing information.

## 2. LVGL

- Name: Light and Versatile Graphics Library
- Reference version: 8.4.0
- Licence: MIT
- Installation: Arduino IDE Library Manager

Official repository:

https://github.com/lvgl/lvgl

Official website:

https://lvgl.io/

The project requires an appropriate LVGL configuration file.

The configuration supplied with your board manufacturer's demo may require adjustments.

## 3. Hardware-Specific Drivers

The following files or driver families may be required, depending on the development board and hardware revision.

| File or Driver | Purpose |
|---|---|
| jd9165_lcd.h / .cpp | LCD initialisation |
| esp_lcd_jd9165.* | JD9165 LCD panel driver |
| gt911_touch.h / .cpp | Touch controller initialisation |
| esp_lcd_touch.* | Touch driver interface |
| esp_lcd_touch_gt911.* | GT911 touch controller driver |
| pins_config.h | Board pin configuration |
| lv_conf.h | LVGL configuration |

The exact filenames and file extensions may vary between manufacturer demo packages.

This table is not yet a verified or exhaustive dependency list.

## 4. Obtaining Hardware Drivers

Hardware-specific drivers should be obtained from the original board manufacturer or hardware supplier.

If you purchased the development board from an online marketplace, contact the seller and request:

- Original Arduino demo source code
- Board Support Package (BSP)
- LCD panel driver
- Touch controller driver
- Hardware documentation
- Pin configuration
- Original factory firmware or recovery files

Make sure the supplied files correspond to your specific hardware revision.

Different LCD versions may require different drivers, even when the boards have the same product name or appearance.

## 5. Espressif Component Registry

Some LCD and touch controller drivers may also be available through the Espressif Component Registry.

https://components.espressif.com/

Search for the appropriate component, such as:

- esp_lcd_jd9165
- esp_lcd_touch
- esp_lcd_touch_gt911

Please note that ESP-IDF components may require adaptation before they can be used in an Arduino IDE project.

Always check the component version, compatibility and licence before use.

## 6. Redistribution Notice

Some hardware driver files are intentionally not included in this repository because their redistribution permissions have not been confirmed.

Users are responsible for obtaining these files from their legitimate sources and complying with the applicable licence terms.

The availability of source code from a hardware supplier does not necessarily grant permission to redistribute it.

Third-party software remains subject to its respective licence.

## 7. Hardware Compatibility

Different hardware revisions may require different:

- LCD initialisation sequences
- Display timing parameters
- MIPI-DSI settings
- Touch controller settings
- Board pin configurations

The hardware drivers used by the developer may not be compatible with every revision of the development board.

Users should refer to the original manufacturer demo for their specific hardware.

## 8. Contributions

Contributions that improve hardware compatibility are welcome.

When submitting modifications, please include:

- Hardware model and revision
- LCD panel model
- Driver source
- Description of the changes
- Test results
- Relevant licensing information

Please do not submit third-party source files unless redistribution is permitted.

## 9. Disclaimer

This project is independently developed by Media4Kids.

It is not affiliated with or endorsed by Espressif Systems, LVGL, Bitfocus or the hardware manufacturer.

All third-party trademarks and software belong to their respective owners and are subject to their applicable terms.

## Project Website

https://media.song4kids.com/
