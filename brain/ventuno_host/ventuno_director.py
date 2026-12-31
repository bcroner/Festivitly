#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
import ctypes
import math
import os
import platform
import sys
import time
import numpy as np

try:
    import cv2
except ImportError:
    cv2 = None

try:
    import mediapipe as mp
except ImportError:
    mp = None

try:
    import sounddevice as sd
except ImportError:
    sd = None


def load_bridge_lib():
    ext = "dylib" if platform.system() == "Darwin" else "so"
    here = os.path.dirname(os.path.abspath(__file__))
    candidates = [
        os.path.join(here, f"libventuno_bridge.{ext}"),
        os.path.join(here, "build", f"libventuno_bridge.{ext}"),
    ]
    for path in candidates:
        if os.path.exists(path):
            lib = ctypes.CDLL(path)
            lib.ventuno_init.argtypes = [ctypes.c_char_p, ctypes.c_uint16, ctypes.c_char_p]
            lib.ventuno_init.restype = ctypes.c_int
            lib.ventuno_dispatch.argtypes = [
                ctypes.c_uint64,
                ctypes.POINTER(ctypes.c_uint16),
                ctypes.POINTER(ctypes.c_uint16),
                ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint8,
            ]
            return lib
    return None


class AudioBeatTracker:
    def __init__(self, samplerate: int = 44100, blocksize: int = 1024):
        self.energy = 0.0
        self.stream = None
        if sd is not None:
            try:
                self.stream = sd.InputStream(
                    channels=1, samplerate=samplerate, blocksize=blocksize, callback=self._cb
                )
                self.stream.start()
            except Exception:
                self.stream = None

    def _cb(self, indata, frames, time_info, status):
        fft = np.abs(np.fft.rfft(indata[:, 0]))
        bass = float(np.mean(fft[1:12]))
        self.energy = min(1.0, 0.7 * self.energy + 0.3 * (bass * 0.15))

    def get_energy(self, t: float) -> float:
        if self.stream is not None:
            return self.energy
        return 0.5 + 0.5 * math.sin(t * 6.28318)


class VisionGestureTracker:
    def __init__(self, cam_index: int = 0):
        self.cap = None
        self.pose = None
        if cv2 is not None and mp is not None:
            cap = cv2.VideoCapture(cam_index)
            if cap.isOpened():
                self.cap = cap
                self.pose = mp.solutions.pose.Pose(
                    model_complexity=0, min_detection_confidence=0.5, min_tracking_confidence=0.5
                )

    def poll(self, t: float) -> tuple[float, float, bool]:
        if self.cap is not None and self.pose is not None:
            ok, frame = self.cap.read()
            if ok:
                rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
                res = self.pose.process(rgb)
                if res.pose_landmarks:
                    lm = res.pose_landmarks.landmark
                    nose = lm[0]
                    l_wrist, r_wrist = lm[15], lm[16]
                    waving = (l_wrist.y < nose.y) or (r_wrist.y < nose.y)
                    pan = (0.5 - nose.x) * 2.0
                    tilt = (0.5 - nose.y) * 2.0
                    return pan, tilt, waving
        return math.sin(t * 1.2), 0.3 * math.cos(t * 1.7), False


def main():
    bcast_ip = sys.argv[1] if len(sys.argv) > 1 else "255.255.255.255"
    mcu_uart = sys.argv[2] if len(sys.argv) > 2 else "/dev/ttyHS1"

    lib = load_bridge_lib()
    if lib is None:
        print("Build libventuno_bridge first: cmake -S brain/ventuno_host -B brain/ventuno_host/build && cmake --build brain/ventuno_host/build")
        sys.exit(1)

    lib.ventuno_init(bcast_ip.encode("utf-8"), 5568, mcu_uart.encode("utf-8"))
    audio = AudioBeatTracker()
    vision = VisionGestureTracker()

    print(f"VENTUNO Q Edge-AI Director running -> UDP {bcast_ip}:5568 + MCU {mcu_uart}")
    t0 = time.monotonic()

    try:
        while True:
            t = time.monotonic() - t0
            pan, tilt, waving = vision.poll(t)
            beat = audio.get_energy(t)

            servos = (ctypes.c_uint16 * 16)(*([9000] * 16))
            speeds = (ctypes.c_uint16 * 16)(*([180] * 16))

            servos[0] = int(max(0, min(18000, (pan + 1.0) * 9000)))
            servos[1] = int(max(0, min(18000, (tilt + 1.0) * 9000)))
            speeds[0] = 300
            speeds[1] = 300

            if waving:
                wave_angle = int((90.0 + 55.0 * math.sin(t * 14.0)) * 100)
                servos[2] = wave_angle
                servos[3] = 18000 - wave_angle
                speeds[2] = 450
                speeds[3] = 450

            r = int(min(255, (255 if waving else int(beat * 255))))
            g = int(min(255, (220 if waving else int((1.0 - beat) * 160))))
            b = int(min(255, int(100 + beat * 155)))
            w = int(min(255, int((beat ** 2) * 240)))

            lib.ventuno_dispatch(int(t * 1_000_000), servos, speeds, r, g, b, w)
            time.sleep(0.02)
    except KeyboardInterrupt:
        lib.ventuno_shutdown()
        print("\nVENTUNO Q Director stopped.")


if __name__ == "__main__":
    main()
