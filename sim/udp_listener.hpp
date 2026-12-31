// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace festivitly::sim {

#pragma pack(push, 1)
struct RGBW {
    uint8_t r{40}, g{180}, b{255}, w{60};
};

struct SyncPacket {
    uint32_t magic{0x46535456};
    uint32_t frame_id{0};
    uint64_t show_timestamp_us{0};
    uint16_t servo_deg_x100[16]{};
    uint16_t servo_speed_dps[16]{};
    RGBW solid_fill{};
};
#pragma pack(pop)

class SimTelemetry {
public:
    SimTelemetry() {
        current_deg_.fill(90.0f);
        target_deg_.fill(90.0f);
        speed_dps_.fill(180.0f);
    }

    ~SimTelemetry() {
        if (sock_ >= 0) close(sock_);
    }

    bool bind_port(uint16_t port = 5568) {
        sock_ = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock_ < 0) return false;

        int reuse = 1;
        setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#ifdef SO_REUSEPORT
        setsockopt(sock_, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse));
#endif
        int flags = fcntl(sock_, F_GETFL, 0);
        fcntl(sock_, F_SETFL, flags | O_NONBLOCK);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        bound_ = (bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0);
        return bound_;
    }

    void poll_and_step(float dt, bool manual_override) {
        if (bound_ && !manual_override) {
            SyncPacket pkt{};
            while (recv(sock_, &pkt, sizeof(pkt), 0) == sizeof(SyncPacket)) {
                if (pkt.magic == 0x46535456) {
                    last_frame_id_ = pkt.frame_id;
                    packets_rx_++;
                    led_color_ = pkt.solid_fill;
                    for (int i = 0; i < 16; ++i) {
                        target_deg_[i] = std::clamp(pkt.servo_deg_x100[i] * 0.01f, 0.0f, 180.0f);
                        speed_dps_[i] = std::max(1.0f, static_cast<float>(pkt.servo_speed_dps[i]));
                    }
                }
            }
        }

        for (int i = 0; i < 16; ++i) {
            float diff = target_deg_[i] - current_deg_[i];
            if (std::fabs(diff) < 0.01f) continue;
            float max_step = speed_dps_[i] * dt;
            current_deg_[i] += std::clamp(diff, -max_step, max_step);
        }
    }

    bool is_bound() const { return bound_; }
    uint32_t last_frame_id() const { return last_frame_id_; }
    uint64_t packets_rx() const { return packets_rx_; }

    std::array<float, 16> current_deg_{};
    std::array<float, 16> target_deg_{};
    std::array<float, 16> speed_dps_{};
    RGBW led_color_{};

private:
    int sock_{-1};
    bool bound_{false};
    uint32_t last_frame_id_{0};
    uint64_t packets_rx_{0};
};

} // namespace festivitly::sim
