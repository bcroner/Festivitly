#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
import math
import socket
import struct
import sys
import time

MAGIC = 0x46535456  # "FSTV"
PACKET_FMT = "<IIQ16H16H4B"


class FestivitlyDirector:
    def __init__(self, target_ip: str = "255.255.255.255", port: int = 5568):
        self.addr = (target_ip, port)
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
        self.frame_id = 0
        self.t0 = time.monotonic()

    def send_frame(self, pan_norm: float, tilt_norm: float, beat_energy: float) -> None:
        now_us = int((time.monotonic() - self.t0) * 1_000_000)
        pan_deg = int(max(0.0, min(180.0, (pan_norm + 1.0) * 90.0)) * 100)
        tilt_deg = int(max(0.0, min(180.0, (tilt_norm + 1.0) * 90.0)) * 100)

        servos = [9000] * 16
        speeds = [150] * 16
        servos[0] = pan_deg
        servos[1] = tilt_deg
        speeds[0] = 240
        speeds[1] = 240

        r = int(max(0, min(255, beat_energy * 255)))
        g = int(max(0, min(255, (1.0 - beat_energy) * 180)))
        b = int(max(0, min(255, 120 + beat_energy * 135)))
        w = int(max(0, min(255, (beat_energy ** 2) * 200)))

        payload = struct.pack(
            PACKET_FMT,
            MAGIC,
            self.frame_id,
            now_us,
            *servos,
            *speeds,
            r, g, b, w,
        )
        self.sock.sendto(payload, self.addr)
        self.frame_id += 1


if __name__ == "__main__":
    ip = sys.argv[1] if len(sys.argv) > 1 else "255.255.255.255"
    director = FestivitlyDirector(target_ip=ip)
    print(f"Streaming Python Show Director frames to {ip}:5568 (Ctrl+C to stop)")
    try:
        while True:
            t = time.monotonic()
            pan = math.sin(t * 1.5)
            tilt = 0.5 * math.cos(t * 2.0)
            beat = 0.5 + 0.5 * math.sin(t * 6.0)
            director.send_frame(pan, tilt, beat)
            time.sleep(0.02)
    except KeyboardInterrupt:
        print("\nStopped.")
