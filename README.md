# Festivitly

**Open-Source AI Robotics & Kinetic Holiday Decoration Platform**

Festivitly powers autonomous, sensor-aware, and synchronized kinetic holiday displays using embedded microcontrollers (ESP32 / RISC-V) and edge AI choreography.

## System Architecture

```mermaid
graph TD
    A[AI Choreography & Vision Engine] -->|MQTT / WebSockets| B[ESP32 / RISC-V Master Node]
    B -->|PWM / Servo Bus| C[Animatronic Actuators]
    B -->|SPI / RMT| D[Addressable RGBW LED Matrices]
    B -->|I2S| E[Spatial Audio & Sync]
    F[Presence & Depth Sensors] -->|Telemetry| A
```

## Repository Layout

- `brain/` — Edge AI choreography, spatial mapping, and audio-reactive motion planning
- `firmware/` — Real-time C++20 firmware for ESP32 / RISC-V actuator & LED nodes
- `sim/` — Kinematic previewer and timeline simulator
- `tests/` — Hardware-in-the-loop and unit test suites

## License

Copyright (C) 2026 Brian Croner (`bcroner`)

This program is free software: you can redistribute it and/or modify it under the terms of the **GNU Affero General Public License** as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version. See [LICENSE](LICENSE) for full details.
