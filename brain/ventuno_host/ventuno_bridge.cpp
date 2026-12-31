// SPDX-License-Identifier: AGPL-3.0-or-later
#include <arpa/inet.h>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <sys/socket.h>
#include <termios.h>
#include <unistd.h>

#pragma pack(push, 1)
struct RGBW {
    uint8_t r{0}, g{0}, b{0}, w{0};
};

struct SyncPacket {
    uint32_t magic{0x46535456}; // "FSTV"
    uint32_t frame_id{0};
    uint64_t show_timestamp_us{0};
    uint16_t servo_deg_x100[16]{};
    uint16_t servo_speed_dps[16]{};
    RGBW solid_fill{};
};
#pragma pack(pop)

namespace {
int g_udp_sock = -1;
sockaddr_in g_udp_dest{};
int g_mcu_fd = -1;
uint32_t g_frame_id = 0;

int open_mcu_uart(const char* dev_path) {
    int fd = open(dev_path, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) return -1;
    termios tty{};
    if (tcgetattr(fd, &tty) == 0) {
        cfmakeraw(&tty);
        cfsetispeed(&tty, B921600);
        cfsetospeed(&tty, B921600);
        tty.c_cflag |= (CLOCAL | CREAD);
        tcsetattr(fd, TCSANOW, &tty);
    }
    return fd;
}
} // namespace

extern "C" {

int ventuno_init(const char* broadcast_ip, uint16_t udp_port, const char* mcu_uart_dev) {
    g_udp_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_udp_sock < 0) return -1;

    int bcast = 1;
    setsockopt(g_udp_sock, SOL_SOCKET, SO_BROADCAST, &bcast, sizeof(bcast));

    std::memset(&g_udp_dest, 0, sizeof(g_udp_dest));
    g_udp_dest.sin_family = AF_INET;
    g_udp_dest.sin_port = htons(udp_port);
    inet_pton(AF_INET, broadcast_ip, &g_udp_dest.sin_addr);

    if (mcu_uart_dev && mcu_uart_dev[0] != '\0') {
        g_mcu_fd = open_mcu_uart(mcu_uart_dev);
    }
    return 0;
}

void ventuno_dispatch(
    uint64_t timestamp_us,
    const uint16_t* servo_deg_x100,
    const uint16_t* servo_speed_dps,
    uint8_t r, uint8_t g, uint8_t b, uint8_t w
) {
    SyncPacket pkt{};
    pkt.frame_id = g_frame_id++;
    pkt.show_timestamp_us = timestamp_us;
    std::memcpy(pkt.servo_deg_x100, servo_deg_x100, sizeof(pkt.servo_deg_x100));
    std::memcpy(pkt.servo_speed_dps, servo_speed_dps, sizeof(pkt.servo_speed_dps));
    pkt.solid_fill = RGBW{r, g, b, w};

    if (g_udp_sock >= 0) {
        sendto(g_udp_sock, &pkt, sizeof(pkt), 0,
               reinterpret_cast<sockaddr*>(&g_udp_dest), sizeof(g_udp_dest));
    }
    if (g_mcu_fd >= 0) {
        ssize_t ignored = write(g_mcu_fd, &pkt, sizeof(pkt));
        (void)ignored;
    }
}

void ventuno_shutdown() {
    if (g_udp_sock >= 0) { close(g_udp_sock); g_udp_sock = -1; }
    if (g_mcu_fd >= 0) { close(g_mcu_fd); g_mcu_fd = -1; }
}

} // extern "C"
