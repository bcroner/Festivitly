// SPDX-License-Identifier: AGPL-3.0-or-later
#include <arpa/inet.h>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

#pragma pack(push, 1)
struct RGBW {
    uint8_t r{0}, g{0}, b{0}, w{0};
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

int main(int argc, char** argv) {
    std::string target_ip = (argc > 1) ? argv[1] : "255.255.255.255";
    uint16_t port = (argc > 2) ? static_cast<uint16_t>(std::stoi(argv[2])) : 5568;

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        std::cerr << "Failed to open UDP socket\n";
        return 1;
    }

    int broadcast = 1;
    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast));

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(port);
    inet_pton(AF_INET, target_ip.c_str(), &dest.sin_addr);

    std::cout << "Festivitly C++20 Broadcaster streaming 50Hz UDP to " << target_ip << ":" << port << "\n";

    auto start = std::chrono::steady_clock::now();
    uint32_t frame = 0;

    while (true) {
        auto now = std::chrono::steady_clock::now();
        double t = std::chrono::duration<double>(now - start).count();

        SyncPacket pkt{};
        pkt.frame_id = frame++;
        pkt.show_timestamp_us = static_cast<uint64_t>(t * 1'000'000.0);

        for (int ch = 0; ch < 16; ++ch) {
            double phase = t * 2.5 + ch * 0.4;
            double deg = 90.0 + 45.0 * std::sin(phase);
            pkt.servo_deg_x100[ch] = static_cast<uint16_t>(deg * 100.0);
            pkt.servo_speed_dps[ch] = 180;
        }

        double pulse = 0.5 + 0.5 * std::sin(t * 4.0);
        pkt.solid_fill = RGBW{
            static_cast<uint8_t>(255 * pulse),
            static_cast<uint8_t>(40 * (1.0 - pulse)),
            static_cast<uint8_t>(180 * (1.0 - pulse)),
            static_cast<uint8_t>(60 * pulse)
        };

        sendto(sock, &pkt, sizeof(pkt), 0, reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    close(sock);
    return 0;
}
