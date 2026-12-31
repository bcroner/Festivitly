# Festivitly

**Open-Source AI Robotics & Kinetic Holiday Decoration Platform**

Festivitly powers autonomous, sensor-aware, and synchronized kinetic holiday displays using a 3-tier edge compute hierarchy led by the **Qualcomm Arduino VENTUNO Q**, **Arduino UNO Q**, and **ESP32 / RISC-V** leaf nodes.

## 3-Tier Hardware Architecture

```mermaid
graph TD
    subgraph Tier 1: Arduino VENTUNO Q [Dragonwing IQ-8275 • 40 TOPS NPU]
        A[Edge-AI Vision & Audio Director<br/>MediaPipe + QNN/ONNX + FFT Beat Sync] -->|Internal RPC / UART| B[STM32H5F5 Cortex-M33<br/>Sub-ms Real-Time MCU]
        A -->|HDMI / DP| H[Projection Mapping & Party UI]
    end

    B -->|CAN-FD / PWM| C[Hero Centerpiece Animatronic]
    A -->|UDP Port 5568 SyncPacket| D[Tier 2: Arduino UNO Q 2GB/4GB<br/>Zone Sub-Controllers]
    A -->|UDP Port 5568 SyncPacket| E[Tier 3: ESP32-C6 / P4 / S3<br/>RMT RGBW & PCA9685 Leaf Nodes]
```

## Repository Layout

- `brain/ventuno_host/` — VENTUNO Q Linux/NPU vision gesture tracker, live mic BPM/beat detector, and local STM32 bridge
- `brain/broadcaster/` — Zero-dependency C++20 50 Hz UDP `SyncPacket` (`0x46535456`) show streamer
- `brain/motion_planner/` — Python choreography director (`show_director.py`)
- `firmware/ventuno_mcu/` — STM32H5F5 Arduino/Zephyr real-time hero-prop servo & CAN-FD bridge
- `firmware/esp32_controller/` — ESP-IDF v5.x C++20 RMT RGBW + PCA9685 servo firmware (`ESP32-C6` / `P4` / `S3`)

## License

Copyright (C) 2026 Brian Croner (`bcroner`)

This program is free software: you can redistribute it and/or modify it under the terms of the **GNU Affero General Public License** as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version. See [LICENSE](LICENSE) for full details.
