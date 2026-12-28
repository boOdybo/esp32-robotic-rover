# ESP32 Robotic Rover

![Technical overview: ESP32 Robotic Rover](readme-assets/overview.svg)

**Manual, autonomous and voice-command interface prototype**

An educational mobile-robot controller built around the classic ESP32. The source demonstrates motor-state management, ultrasonic sensing, Bluetooth input and a local dashboard. It is distinct from the camera-equipped rover variant.

[**Open the interactive browser preview →**](https://boodybo.github.io/esp32-robotic-rover/) · [Preview source](docs/index.html)

> [!NOTE]
> **Browser preview only.** It does not communicate with physical hardware.

## 01 · System flow

Manual command input and autonomous range sensing are handled separately; the firmware manages directional states and exposes status through its local interface.

```mermaid
flowchart TD
    A["Bluetooth serial commands"]:::input
    B["Local dashboard commands"]:::input
    C["Ultrasonic distance"]:::input
    D["Command and mode selection"]:::logic
    E["Manual / voice command parsing"]:::logic
    F["Automatic obstacle mode"]:::logic
    G["Guarded motor-state changes"]:::logic
    H["Motor direction states"]:::output
    I["Local status / map view"]:::output
    A --> D
    B --> D
    D --> E
    D --> F
    C --> F
    E --> G
    F --> G
    G --> H
    G --> I
    classDef input fill:#123E43,stroke:#2DD4BF,color:#E6FFFB,stroke-width:2px
    classDef logic fill:#173C62,stroke:#60A5FA,color:#EFF6FF,stroke-width:2px
    classDef data fill:#553E20,stroke:#F59E0B,color:#FFF7DB,stroke-width:2px
    classDef output fill:#184A36,stroke:#4ADE80,color:#ECFDF5,stroke-width:2px
    classDef guard fill:#334155,stroke:#94A3B8,color:#F1F5F9,stroke-width:2px
```

**Color key:** Teal = input · Blue = processing · Amber = settings/storage · Green = output · Slate = constraints

**Source files**

- [`robot_esp32_v2/robot_esp32_v2.ino`](robot_esp32_v2/robot_esp32_v2.ino)

## 02 · What this project demonstrates

- Manual motor states and guarded direction changes.
- Ultrasonic obstacle sensing and autonomous mode.
- Bluetooth Serial and text voice-command interpretation.
- Local access-point status, controls and map-state routes.

## 03 · Scope and hardware requirements

ESP32 mobile robot firmware prototype with manual, autonomous and voice-command modes, ultrasonic obstacle sensing, motor control, Bluetooth Serial and a local access-point dashboard. This is a low-speed educational rover, not a safety-certified autonomous vehicle. Test only with wheels unloaded or in a controlled area; no person detection or collision safety guaranteed. Uses a classic ESP32 with WiFi, WebServer and BluetoothSerial; firmware specifies Huge APP partition.

## 04 · Build
Open the sketch in Arduino IDE: `robot_esp32_v2/robot_esp32_v2.ino`. Board target: `esp32:esp32:esp32:PartitionScheme=huge_app`. Change any demo AP password before device use. No physical device was flashed or tested in this preparation pass. No personal data, private configuration, measurements or assets included.

## 05 · Build verification
PASS. Arduino ESP32 core 3.3.8, classic ESP32 Huge APP partition. Flash 1,659,148 bytes (52%); static RAM 63,048 bytes (19%). No hardware test or calibration was performed.

## 06 · Browser demonstration

Local mock of original dashboard: selectable manual/auto/voice tabs and directional UI selections only. No sensor values, map path, voice recording, microphone permission or device communication. No motor command is sent. Local interaction and JavaScript syntax checks passed.
