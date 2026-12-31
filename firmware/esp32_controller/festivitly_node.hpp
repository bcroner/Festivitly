#pragma once
#include <cstdint>
#include <array>

namespace festivitly {

struct RGBW {
    uint8_t r{0}, g{0}, b{0}, w{0};
};

struct ActuatorPose {
    uint8_t channel{0};
    float target_deg{90.0f};
    float speed_deg_per_sec{60.0f};
};

template <std::size_t NumActuators, std::size_t NumPixels>
class DecorationNode {
public:
    void set_pose(std::size_t idx, ActuatorPose pose) {
        if (idx < NumActuators) poses_[idx] = pose;
    }

    void set_pixel(std::size_t idx, RGBW color) {
        if (idx < NumPixels) pixels_[idx] = color;
    }

    const auto& poses() const { return poses_; }
    const auto& pixels() const { return pixels_; }

private:
    std::array<ActuatorPose, NumActuators> poses_{};
    std::array<RGBW, NumPixels> pixels_{};
};

} // namespace festivitly
