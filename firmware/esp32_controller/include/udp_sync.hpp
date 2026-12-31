// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstring>
#include "lwip/sockets.h"
#include "rmt_rgbw.hpp"

namespace festivitly {

#pragma pack(push, 1)
struct SyncPacket {
    uint32_t magic{0x46535456}; // "FSTV"
    uint32_t frame_id{0};
    uint64_t show_timestamp_us{0};
    uint16_t servo_deg_x100[16]{}; // 0..18000 -> 0.00..180.00 deg
    uint16_t servo_speed_dps[16]{};
    RGBW solid_fill{};
};
#pragma pack(pop)

class UdpSyncReceiver {
public:
    bool bind_port(uint16_t port = 5568) {
        sock_ = lwip_socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
        if (sock_ < 0) return false;

        int flags = lwip_fcntl(sock_, F_GETFL, 0);
        lwip_fcntl(sock_, F_SETFL, flags | O_NONBLOCK);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        return lwip_bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0;
    }

    bool poll(SyncPacket& out_pkt) {
        if (sock_ < 0) return false;
        SyncPacket tmp{};
        int n = lwip_recv(sock_, &tmp, sizeof(tmp), 0);
        if (n == sizeof(SyncPacket) && tmp.magic == 0x46535456) {
            out_pkt = tmp;
            return true;
        }
        return false;
    }

private:
    int sock_{-1};
};

} // namespace festivitly
