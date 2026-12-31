// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace festivitly {

struct JointState {
    float current_deg{90.0f};
    float target_deg{90.0f};
    float max_deg_per_sec{120.0f};
};

class Pca9685Driver {
public:
    static constexpr uint8_t kDefaultAddr = 0x40;

    esp_err_t init(i2c_master_bus_handle_t bus, uint8_t addr = kDefaultAddr) {
        i2c_device_config_t dev_cfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = addr,
            .scl_speed_hz = 400'000,
        };
        ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_cfg, &dev_));

        // Sleep to set 50Hz prescale (25MHz / (4096 * 50) - 1 = 121)
        write_reg(0x00, 0x10);
        write_reg(0xFE, 121);
        write_reg(0x00, 0x20); // Auto-increment + wake
        vTaskDelay(pdMS_TO_TICKS(5));
        return ESP_OK;
    }

    void set_target(uint8_t ch, float deg, float speed_deg_s = 120.0f) {
        if (ch >= 16) return;
        joints_[ch].target_deg = std::clamp(deg, 0.0f, 180.0f);
        joints_[ch].max_deg_per_sec = std::max(1.0f, speed_deg_s);
    }

    void step(float dt_sec) {
        for (uint8_t ch = 0; ch < 16; ++ch) {
            auto& j = joints_[ch];
            float diff = j.target_deg - j.current_deg;
            if (std::fabs(diff) < 0.05f) continue;

            float max_step = j.max_deg_per_sec * dt_sec;
            j.current_deg += std::clamp(diff, -max_step, max_step);
            write_pwm_deg(ch, j.current_deg);
        }
    }

private:
    i2c_master_dev_handle_t dev_{nullptr};
    std::array<JointState, 16> joints_{};

    void write_reg(uint8_t reg, uint8_t val) {
        uint8_t buf[2] = {reg, val};
        i2c_master_transmit(dev_, buf, sizeof(buf), 20);
    }

    void write_pwm_deg(uint8_t ch, float deg) {
        // 500us (102 ticks) to 2500us (512 ticks) at 50Hz
        uint16_t off = static_cast<uint16_t>(102.0f + (deg / 180.0f) * 410.0f);
        uint8_t buf[5] = {
            static_cast<uint8_t>(0x06 + 4 * ch),
            0x00, 0x00,
            static_cast<uint8_t>(off & 0xFF),
            static_cast<uint8_t>((off >> 8) & 0x0F)
        };
        i2c_master_transmit(dev_, buf, sizeof(buf), 20);
    }
};

} // namespace festivitly
