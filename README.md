# Espressif 32: development platform for [PlatformIO](https://platformio.org)

[![Build Status](https://github.com/platformio/platform-espressif32/workflows/Examples/badge.svg)](https://github.com/platformio/platform-espressif32/actions)

ESP32 is a series of low-cost, low-power system on a chip microcontrollers with integrated Wi-Fi and Bluetooth. ESP32 integrates an antenna switch, RF balun, power amplifier, low-noise receive amplifier, filters, and power management modules.

* [Home](https://registry.platformio.org/platforms/platformio/espressif32) (home page in the PlatformIO Registry)
* [Documentation](https://docs.platformio.org/page/platforms/espressif32.html) (advanced usage, packages, boards, frameworks, etc.)

# Usage

1. [Install PlatformIO](https://platformio.org)
2. Create PlatformIO project and configure a platform option in [platformio.ini](https://docs.platformio.org/page/projectconf.html) file:

## Stable version

See `platform` [documentation](https://docs.platformio.org/en/latest/projectconf/sections/env/options/platform/platform.html#projectconf-env-platform) for details.

```ini
[env:yolo_uno]
platform = espressif32@6.5.0
board = yolo_uno
framework = arduino
monitor_speed = 115200
upload_speed = 115200

build_flags =
    -std=gnu++11
    -D THINGSBOARD_ENABLE_OTA=1  ; ĐÃ BẬT OTA THÀNH CÔNG!

lib_deps =
    bblanchon/ArduinoJson@6.21.5
    thingsboard/ThingsBoard@^0.12.0 ; Giữ bản 0.11.4 để bảo vệ code cũ
    arduino-libraries/ArduinoHttpClient @ ^0.5.0 ; BẮT BUỘC có để ThingsBoard biên dịch OTA
    adafruit/DHT sensor library @ ^1.4.6
    dfrobot/DFRobot_DHT20@^1.0.0
    ericksimoes/Ultrasonic@^3.0.0
    adafruit/Adafruit NeoPixel@^1.15.1
    iakop/LiquidCrystal_I2C_ESP32@^1.1.6
    adafruit/Adafruit Unified Sensor@^1.1.15
    https://github.com/ayushsharma82/ElegantOTA
    tanakamasayuki/TensorFlowLite_ESP32 @ ^1.0.0
    Update
    WebServer

# ĐÃ XÓA KHỐI lib_ignore ĐỂ TRÁNH LỖI

lib_extra_dirs =
    lib
    lib/Utils

lib_ldf_mode = deep+
board_build.filesystem = littlefs
board_build.partitions = default_16MB.csv




    
# Configuration

Please navigate to [documentation](https://docs.platformio.org/page/platforms/espressif32.html).