# ESP32 Robotic Rover

**Manual, autonomous and voice-command interface prototype**

An educational mobile-robot controller built around the classic ESP32. The source demonstrates motor-state management, ultrasonic sensing, Bluetooth input and a local dashboard. It is distinct from the camera-equipped rover variant.

[**Open the interactive browser preview →**](https://boodybo.github.io/esp32-robotic-rover/) · [Preview source](docs/index.html)

> **Browser preview only.** It does not communicate with physical hardware.

## What this project demonstrates

- Manual motor states and guarded direction changes.
- Ultrasonic obstacle sensing and autonomous mode.
- Bluetooth Serial and text voice-command interpretation.
- Local access-point status, controls and map-state routes.

## Firmware overview

```text
Bluetooth / local dashboard → command & mode logic → motor states
                                         ↑
                              ultrasonic distance sensing
```

- [`robot_esp32_v2/robot_esp32_v2.ino`](robot_esp32_v2/robot_esp32_v2.ino)

## Scope and hardware requirements

ESP32 mobile robot firmware prototype with manual, autonomous and voice-command modes, ultrasonic obstacle sensing, motor control, Bluetooth Serial and a local access-point dashboard. This is a low-speed educational rover, not a safety-certified autonomous vehicle. Test only with wheels unloaded or in a controlled area; no person detection or collision safety guaranteed. Uses a classic ESP32 with WiFi, WebServer and BluetoothSerial; firmware specifies Huge APP partition.

## Build
Open the sketch in Arduino IDE: `robot_esp32_v2/robot_esp32_v2.ino`. Board target: `esp32:esp32:esp32:PartitionScheme=huge_app`. Change any demo AP password before device use. No physical device was flashed or tested in this preparation pass. No personal data, private configuration, measurements or assets included.

## Build verification
PASS. Arduino ESP32 core 3.3.8, classic ESP32 Huge APP partition. Flash 1,659,148 bytes (52%); static RAM 63,048 bytes (19%). No hardware test or calibration was performed.

## Browser demonstration

Local mock of original dashboard: selectable manual/auto/voice tabs and directional UI selections only. No sensor values, map path, voice recording, microphone permission or device communication. No motor command is sent. Local interaction and JavaScript syntax checks passed.
