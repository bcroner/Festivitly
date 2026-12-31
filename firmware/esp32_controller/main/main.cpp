// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/i2c_master.h"

#include "board_pins.hpp"
#include "rmt_rgbw.hpp"
#include "pca9685_kinematics.hpp"
#include "udp_sync.hpp"

static const char* TAG = "festivitly";

static void wifi_init_sta(const char* ssid, const char* pass) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    wifi_config_t wifi_cfg{};
    std::snprintf(reinterpret_cast<char*>(wifi_cfg.sta.ssid), sizeof(wifi_cfg.sta.ssid), "%s", ssid);
    std::snprintf(reinterpret_cast<char*>(wifi_cfg.sta.password), sizeof(wifi_cfg.sta.password), "%s", pass);

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());
}

extern "C" void app_main(void) {
    ESP_ERROR_CHECK(nvs_flash_init());
    wifi_init_sta("FESTIVITLY_SHOW", "changeme123");

    i2c_master_bus_config_t i2c_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = festivitly::board::kI2cSdaPin,
        .scl_io_num = festivitly::board::kI2cSclPin,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags = { .enable_internal_pullup = true }
    };
    i2c_master_bus_handle_t i2c_bus{};
    ESP_ERROR_CHECK(i2c_master_new_bus(&i2c_cfg, &i2c_bus));

    festivitly::Pca9685Driver servos;
    ESP_ERROR_CHECK(servos.init(i2c_bus));

    constexpr std::size_t kPixels = 60;
    festivitly::RmtRgbwStrip<kPixels> strip(festivitly::board::kRmtLedPin);
    ESP_ERROR_CHECK(strip.init());

    festivitly::UdpSyncReceiver udp;
    if (!udp.bind_port(5568)) {
        ESP_LOGE(TAG, "Failed to bind UDP sync port 5568");
    }

    ESP_LOGI(TAG, "Festivitly C++20 Node Online [%s] (AGPL-3.0-or-later)", festivitly::board::kBoardName);

    festivitly::SyncPacket pkt{};
    int64_t last_us = esp_timer_get_time();

    while (true) {
        int64_t now_us = esp_timer_get_time();
        float dt = static_cast<float>(now_us - last_us) * 1e-6f;
        last_us = now_us;

        if (udp.poll(pkt)) {
            for (uint8_t ch = 0; ch < 16; ++ch) {
                servos.set_target(ch, pkt.servo_deg_x100[ch] * 0.01f, pkt.servo_speed_dps[ch]);
            }
            for (std::size_t i = 0; i < kPixels; ++i) {
                strip.set_pixel(i, pkt.solid_fill);
            }
            strip.flush();
        }

        servos.step(dt);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
