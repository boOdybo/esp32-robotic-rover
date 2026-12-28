# Esp32 Robotic Rover

ESP32 mobile robot firmware prototype with manual, autonomous and voice-command modes, ultrasonic obstacle sensing, motor control, Bluetooth Serial and a local access-point dashboard. This is a low-speed educational rover, not a safety-certified autonomous vehicle. Test only with wheels unloaded or in a controlled area; no person detection or collision safety guaranteed. Uses a classic ESP32 with WiFi, WebServer and BluetoothSerial; firmware specifies Huge APP partition.

## Build
Open the sketch in Arduino IDE: `robot_esp32_v2/robot_esp32_v2.ino`. Board target: `esp32:esp32:esp32:PartitionScheme=huge_app`. Change any demo AP password before device use. No physical device was flashed or tested in this preparation pass. No personal data, private configuration, measurements or assets included.

## Build verification
PASS. Arduino ESP32 core 3.3.8, classic ESP32 Huge APP partition. Flash 1,659,148 bytes (52%); static RAM 63,048 bytes (19%). No hardware test or calibration was performed.

## Browser preview
[Open the live educational browser preview](https://boodybo.github.io/esp32-robotic-rover/). [Preview source](docs/index.html). Local mock of original dashboard: selectable manual/auto/voice tabs and directional UI selections only. No sensor values, map path, voice recording, microphone permission or device communication. No motor command is sent. Local interaction and JavaScript syntax checks passed.
