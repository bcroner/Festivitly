// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "driver/gpio.h"
#include "sdkconfig.h"

namespace festivitly::board {

#if defined(CONFIG_IDF_TARGET_ESP32C6)
    constexpr gpio_num_t kI2cSdaPin = GPIO_NUM_6;
    constexpr gpio_num_t kI2cSclPin = GPIO_NUM_7;
    constexpr gpio_num_t kRmtLedPin = GPIO_NUM_8;
    constexpr const char* kBoardName = "ESP32-C6 (RISC-V)";
#elif defined(CONFIG_IDF_TARGET_ESP32P4)
    constexpr gpio_num_t kI2cSdaPin = GPIO_NUM_7;
    constexpr gpio_num_t kI2cSclPin = GPIO_NUM_8;
    constexpr gpio_num_t kRmtLedPin = GPIO_NUM_20;
    constexpr const char* kBoardName = "ESP32-P4 (RISC-V)";
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
    constexpr gpio_num_t kI2cSdaPin = GPIO_NUM_8;
    constexpr gpio_num_t kI2cSclPin = GPIO_NUM_9;
    constexpr gpio_num_t kRmtLedPin = GPIO_NUM_48;
    constexpr const char* kBoardName = "ESP32-S3 (Xtensa)";
#else
    constexpr gpio_num_t kI2cSdaPin = GPIO_NUM_21;
    constexpr gpio_num_t kI2cSclPin = GPIO_NUM_22;
    constexpr gpio_num_t kRmtLedPin = GPIO_NUM_18;
    constexpr const char* kBoardName = "ESP32-Generic";
#endif

} // namespace festivitly::board
