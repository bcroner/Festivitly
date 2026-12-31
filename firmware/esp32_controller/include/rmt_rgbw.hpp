// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include "driver/rmt_tx.h"
#include "driver/gpio.h"

namespace festivitly {

struct RGBW {
    uint8_t r{0}, g{0}, b{0}, w{0};
};

template <std::size_t NumPixels>
class RmtRgbwStrip {
public:
    explicit RmtRgbwStrip(gpio_num_t pin) : pin_(pin) {}

    esp_err_t init() {
        rmt_tx_channel_config_t tx_cfg = {
            .gpio_num = pin_,
            .clk_src = RMT_CLK_SRC_DEFAULT,
            .resolution_hz = 10'000'000, // 100ns tick
            .mem_block_symbols = 64,
            .trans_queue_depth = 4,
            .flags = { .with_dma = false }
        };
        ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_cfg, &channel_));

        rmt_bytes_encoder_config_t enc_cfg = {
            .bit0 = { .duration0 = 3, .level0 = 1, .duration1 = 9, .level1 = 0 },
            .bit1 = { .duration0 = 6, .level0 = 1, .duration1 = 6, .level1 = 0 },
            .flags = { .msb_first = 1 }
        };
        ESP_ERROR_CHECK(rmt_new_bytes_encoder(&enc_cfg, &encoder_));
        return rmt_enable(channel_);
    }

    void set_pixel(std::size_t idx, RGBW c) {
        if (idx >= NumPixels) return;
        // SK6812 GRBW wire order
        wire_buf_[idx * 4 + 0] = c.g;
        wire_buf_[idx * 4 + 1] = c.r;
        wire_buf_[idx * 4 + 2] = c.b;
        wire_buf_[idx * 4 + 3] = c.w;
    }

    esp_err_t flush() {
        rmt_transmit_config_t tx_conf = { .loop_count = 0 };
        ESP_ERROR_CHECK(rmt_transmit(channel_, encoder_, wire_buf_.data(), wire_buf_.size(), &tx_conf));
        return rmt_tx_wait_all_done(channel_, pdMS_TO_TICKS(50));
    }

private:
    gpio_num_t pin_;
    rmt_channel_handle_t channel_{nullptr};
    rmt_encoder_handle_t encoder_{nullptr};
    std::array<uint8_t, NumPixels * 4> wire_buf_{};
};

} // namespace festivitly
