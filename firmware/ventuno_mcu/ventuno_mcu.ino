// SPDX-License-Identifier: AGPL-3.0-or-later
// Target: Arduino VENTUNO Q Co-Processor (STM32H5F5 Cortex-M33 @ 250 MHz)
#include <Arduino.h>
#include <Servo.h>

#pragma pack(push, 1)
struct RGBW {
    uint8_t r, g, b, w;
};

struct SyncPacket {
    uint32_t magic; // 0x46535456 ("FSTV")
    uint32_t frame_id;
    uint64_t show_timestamp_us;
    uint16_t servo_deg_x100[16];
    uint16_t servo_speed_dps[16];
    RGBW solid_fill;
};
#pragma pack(pop)

static constexpr uint32_t kSyncMagic = 0x46535456UL;
static constexpr uint8_t kLocalServos = 8;
static const uint8_t kServoPins[kLocalServos] = {2, 3, 4, 5, 6, 7, 8, 9};

Servo heroServos[kLocalServos];
float currentDeg[kLocalServos];
float targetDeg[kLocalServos];
float maxSpeedDps[kLocalServos];

uint8_t rxBuf[sizeof(SyncPacket)];
size_t rxPos = 0;
uint32_t lastStepUs = 0;

void setup() {
    Serial1.begin(921600); // Internal Dragonwing IQ-8275 <-> STM32H5F5 link
    for (uint8_t i = 0; i < kLocalServos; ++i) {
        heroServos[i].attach(kServoPins[i], 500, 2500);
        currentDeg[i] = 90.0f;
        targetDeg[i] = 90.0f;
        maxSpeedDps[i] = 180.0f;
        heroServos[i].writeMicroseconds(1500);
    }
    lastStepUs = micros();
}

void applyPacket(const SyncPacket& pkt) {
    for (uint8_t i = 0; i < kLocalServos; ++i) {
        targetDeg[i] = constrain(pkt.servo_deg_x100[i] * 0.01f, 0.0f, 180.0f);
        maxSpeedDps[i] = max(1.0f, static_cast<float>(pkt.servo_speed_dps[i]));
    }
}

void stepKinematics(float dtSec) {
    for (uint8_t i = 0; i < kLocalServos; ++i) {
        float diff = targetDeg[i] - currentDeg[i];
        if (fabsf(diff) < 0.05f) continue;
        float maxStep = maxSpeedDps[i] * dtSec;
        currentDeg[i] += constrain(diff, -maxStep, maxStep);
        uint16_t pulseUs = static_cast<uint16_t>(500.0f + (currentDeg[i] / 180.0f) * 2000.0f);
        heroServos[i].writeMicroseconds(pulseUs);
    }
}

void loop() {
    while (Serial1.available() > 0) {
        uint8_t b = static_cast<uint8_t>(Serial1.read());
        rxBuf[rxPos++] = b;

        // Re-align stream if magic header doesn't match
        if (rxPos == 4) {
            uint32_t hdr = 0;
            memcpy(&hdr, rxBuf, 4);
            if (hdr != kSyncMagic) {
                memmove(rxBuf, rxBuf + 1, 3);
                rxPos = 3;
            }
        } else if (rxPos == sizeof(SyncPacket)) {
            SyncPacket pkt{};
            memcpy(&pkt, rxBuf, sizeof(SyncPacket));
            if (pkt.magic == kSyncMagic) {
                applyPacket(pkt);
            }
            rxPos = 0;
        }
    }

    uint32_t nowUs = micros();
    if (nowUs - lastStepUs >= 1000) { // 1 kHz (1 ms) deterministic servo loop
        float dt = (nowUs - lastStepUs) * 1e-6f;
        lastStepUs = nowUs;
        stepKinematics(dt);
    }
}
