#!/usr/bin/env python3
"""Run the firmware's C animation engine on the host and optionally test real UART."""
import argparse
import ctypes
import fcntl
import os
from pathlib import Path
import select
import shlex
import socket
import subprocess
import tempfile
import termios
import time
import unittest

ROOT = Path(__file__).resolve().parents[1]
LEVELS = ctypes.c_uint16 * 3


class GarlandTests(unittest.TestCase):
    def setUp(self):
        self.engine.garland_init(0)

    def key(self, key):
        reply = ctypes.create_string_buffer(512)
        size = self.engine.garland_key(key.encode("ascii"), reply)
        self.assertLess(size, len(reply))
        self.assertEqual(size, len(reply.value))
        return reply.value.decode("ascii")

    def levels(self, now):
        levels = LEVELS()
        self.engine.garland_update(now, levels)
        return tuple(levels)

    def test_fade_up_crossfade_fade_out_and_repeat(self):
        for now, expected in (
            (0, (0, 0, 0)), (350, (5000, 0, 0)), (700, (10000, 0, 0)),
            (1050, (5000, 5000, 0)), (1400, (0, 10000, 0)),
            (1750, (0, 5000, 5000)), (2100, (0, 0, 10000)),
            (2450, (0, 0, 5000)), (2800, (0, 0, 0)), (3150, (5000, 0, 0)),
        ):
            self.assertEqual(self.levels(now), expected, f"at {now} ms")

    def test_each_mode_has_distinct_animation_and_two_colors(self):
        samples = set()
        for mode in range(1, 6):
            self.engine.garland_init(0)
            for _ in range(mode - 1):
                reply = self.key("1")
            if mode > 1:
                self.assertIn(f"Mode {mode} ", reply)
            trace = tuple(self.levels(t) for t in range(0, 4000, 25))
            samples.add(trace)
            self.assertGreaterEqual(sum(any(p) for p in zip(*trace)), 2)
        self.assertEqual(len(samples), 5)
        self.assertIn("Mode 1 ", self.key("1"))
        self.assertIn("Mode 5 ", self.key("2"))
        self.assertIn("Unknown key | Mode 5 ", self.key("?"))

    def test_speed_scales_elapsed_time_and_preserves_phase(self):
        self.assertEqual(self.levels(70), (1000, 0, 0))
        self.assertIn("110.0%", self.key("3"))
        self.assertEqual(self.levels(70), (1000, 0, 0))
        self.assertEqual(self.levels(170), (2571, 0, 0))
        self.assertIn("99.0%", self.key("4"))
        self.assertEqual(self.levels(270), (3985, 0, 0))
        for _ in range(100):
            reply = self.key("4")
        self.assertIn("10.0%", reply)
        for _ in range(100):
            reply = self.key("3")
        self.assertIn("1000.0%", reply)

    def test_recovers_from_timer_wrap_and_skipped_cycles(self):
        self.engine.garland_init(0xFFFFFF00)
        self.assertEqual(self.levels(94), (5000, 0, 0))
        self.assertEqual(self.levels(94 + 2800 * 10), (5000, 0, 0))

    def test_user_menu_validation_save_and_playback(self):
        old_settings = self.key("5")
        self.assertIn("Edit 0/8", self.key("\r"))
        self.assertEqual(self.key("\n"), "")
        self.assertIn("green 50% 500 ms fade", self.key_many("-----")[-1])
        self.assertIn("Step added", self.key("a"))
        self.assertIn("at least two lit colors", self.key("s"))
        self.key_many("roas")
        self.assertIn("Cancelled", self.key("q"))
        self.assertEqual(self.key("5"), old_settings)

        self.key("\n")
        self.key_many("-----[ay]fa")
        self.assertIn("Saved | Mode 5", self.key("s"))
        report = self.key("5")
        self.assertIn("1 green 50% 400 ms fade", report)
        self.assertIn("2 yellow 100% 600 ms hold", report)
        self.assertEqual(self.levels(200), (2500, 0, 0))
        self.assertEqual(self.levels(400), (0, 10000, 0))
        self.assertEqual(self.levels(1200), (2500, 5000, 0))

    def test_menu_bounds_and_longest_dump(self):
        self.key("\n")
        self.assertIn("green 0% 100 ms", self.key_many("-" * 12 + "[" * 8)[-1])
        self.assertIn("green 100% 5000 ms", self.key_many("+" * 12 + "]" * 51)[-1])
        self.key_many("ara" * 4)
        self.assertIn("Sequence full", self.key("a"))
        self.assertIn("Saved | Mode 5", self.key("s"))
        report = self.key("5").splitlines()
        self.assertEqual(len(report), 9)
        self.assertTrue(report[-1].startswith("8 red "))

    def key_many(self, keys):
        return [self.key(key) for key in keys]


def host_tests():
    with tempfile.TemporaryDirectory() as tmp:
        library = Path(tmp) / "garland.so"
        subprocess.run(
            [*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-shared", "-fPIC",
             "-Wall", "-Wextra", "-Werror", "-I", str(ROOT / "lab1/Inc"),
             str(ROOT / "lab1/Src/garland.c"), "-o", str(library)],
            check=True,
        )
        engine = ctypes.CDLL(str(library))
        engine.garland_init.argtypes = [ctypes.c_uint32]
        engine.garland_init.restype = None
        engine.garland_update.argtypes = [ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint16)]
        engine.garland_update.restype = None
        engine.garland_key.argtypes = [ctypes.c_char, ctypes.POINTER(ctypes.c_char)]
        engine.garland_key.restype = ctypes.c_uint
        GarlandTests.engine = engine
        suite = unittest.defaultTestLoader.loadTestsFromTestCase(GarlandTests)
        return unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful()


def uart_test(port):
    with open(port, "r+b", buffering=0) as serial:
        fd = serial.fileno()
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        original = termios.tcgetattr(fd)
        settings = termios.tcgetattr(fd)
        settings[:6] = [0, 0, termios.CS8 | termios.CREAD | termios.CLOCAL,
                        0, termios.B38400, termios.B38400]
        settings[6][termios.VMIN] = 1
        settings[6][termios.VTIME] = 0
        termios.tcsetattr(fd, termios.TCSAFLUSH, settings)
        try:
            def expect(keys, *markers):
                serial.write(keys)
                received = bytearray()
                deadline = time.monotonic() + 2
                while not all(marker in received for marker in markers):
                    remaining = deadline - time.monotonic()
                    if remaining <= 0 or not select.select([fd], [], [], remaining)[0]:
                        raise AssertionError(f"{keys!r}: expected {markers!r}, got {received!r}")
                    received += serial.read(4096)

            expect(b"1", b"Mode 2 (preset) | speed 100.0%\r\n")
            expect(b"2", b"Mode 1 (preset) | speed 100.0%\r\n")
            expect(b"3", b"speed 110.0%\r\n")
            expect(b"4", b"speed 99.0%\r\n")
            expect(b"\r\n", b"Edit 0/8: green", b"q=cancel\r\n")
            expect(b"a", b"Step added | Edit 1/8:", b"q=cancel\r\n")
            expect(b"s", b"at least two lit colors", b"q=cancel\r\n")
            expect(b"y-f", b"yellow 100% 500 ms fade", b"yellow 90% 500 ms fade",
                   b"yellow 90% 500 ms hold", b"q=cancel\r\n")
            expect(b"a", b"Step added | Edit 2/8:", b"q=cancel\r\n")
            expect(b"s", b"Saved | Mode 5 (user) | speed 99.0%\r\n")
            expect(b"5", b"1 green 100% 500 ms fade\r\n", b"2 yellow 90% 500 ms hold\r\n")
            expect(b"1", b"Mode 1 (preset) | speed 99.0%\r\n")
        finally:
            termios.tcsetattr(fd, termios.TCSAFLUSH, original)
    print(f"PASS: Lab 3 UART on {port}")


def timer_test(tcl_port, show_trace):
    with socket.create_connection(("127.0.0.1", tcl_port), timeout=3) as link:
        def read_words(address, count=1):
            link.sendall(f"capture {{mdw {address:#x} {count}}}".encode() + b"\x1a")
            response = bytearray()
            while not response.endswith(b"\x1a"):
                chunk = link.recv(4096)
                if not chunk:
                    raise ConnectionError("OpenOCD closed the Tcl connection")
                response.extend(chunk)
            words = [int(word, 16) for line in response[:-1].decode().splitlines()
                     for word in line.partition(":")[2].split()]
            if len(words) != count:
                raise AssertionError(f"Could not read {address:#x}: {response!r}")
            return words

        _, pll, clock = read_words(0x40023800, 3)
        assert not (pll & (1 << 22)), "PLL must use HSI"
        assert (clock >> 2) & 3 == 2, "PLL must be selected as SYSCLK"
        assert (clock >> 4) & 15 < 8, "Expected AHB /1"
        assert (clock >> 10) & 7 == (clock >> 13) & 7 == 4, "Expected APB1/2 /2"
        numerator = 16_000_000 * ((pll >> 6) & 511)
        denominator = (pll & 63) * (2 * (((pll >> 16) & 3) + 1))
        assert numerator == 90_000_000 * denominator, "Wrong core clock"
        assert read_words(0xE000E014)[0] == 89_999, "Wrong SysTick reload"
        assert read_words(0x40020C00)[0] >> 26 == 0x2A, "PD13–15 must use AF mode"
        assert read_words(0x40020C24)[0] >> 20 == 0x222, "PD13–15 must use AF2"

        control = read_words(0x40000800)[0]
        assert control & 1 and not control & 0x70, "TIM4 must count up in edge-aligned mode"
        ccmr1, ccmr2, outputs = read_words(0x40000818, 3)
        for config in (ccmr1 >> 8, ccmr2, ccmr2 >> 8):
            assert config & 0x7B == 0x68, "Expected PWM mode 1 with compare preload"
        assert outputs & 0x3330 == 0x1110, "Expected active-high PWM on CH2–4"
        prescaler, period = read_words(0x40000828, 2)
        assert 90_000_000 == 4_000 * (prescaler + 1) * (period + 1), "Wrong PWM clock"

        trace = []
        started = time.monotonic()
        for index in range(31):
            deadline = started + index / 10
            time.sleep(max(0, deadline - time.monotonic()))
            trace.append((time.monotonic() - started, read_words(0x40000838, 3)))

        samples = [sample for _, sample in trace]
        if show_trace:
            print(f"{'Time':>7} | {'Green':^19} | {'Yellow':^19} | {'Red':^19}")
            for elapsed, sample in trace:
                bars = []
                for ticks in sample:
                    duty = 100 * ticks / (period + 1)
                    filled = round(duty / 10)
                    bars.append(f"[{'#' * filled:<10}] {duty:5.1f}%")
                print(f"{elapsed:6.2f}s | " + " | ".join(bars))

        assert all(0 <= level <= period + 1 for sample in samples for level in sample)
        for channel in zip(*samples):
            assert len({level for level in channel if 0 < level <= period}) >= 3, "Missing fade"

        for old, new in ((0, 1), (1, 2)):
            assert any(
                before[old] > after[old] > 0 and 0 < before[new] < after[new]
                for before, after in zip(samples, samples[1:])
            ), f"Missing crossfade from channel {old + 2} to {new + 2}"
    print("PASS: live registers match 90 MHz core and 4 kHz TIM4 PWM")
    print("PASS: varying duties on all three channels, with green-to-yellow and yellow-to-red crossfades")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="also test UART on freshly reset Lab 3 firmware")
    parser.add_argument("--openocd-tcl", type=int,
                        help="also verify live PWM through a local OpenOCD Tcl port")
    parser.add_argument("--show-trace", action="store_true",
                        help="display the three sampled duty cycles as terminal bars")
    args = parser.parse_args()
    if args.show_trace and not args.openocd_tcl:
        parser.error("--show-trace requires --openocd-tcl")
    if args.openocd_tcl and not args.port:
        parser.error("--openocd-tcl requires --port to select the expected animation")
    if not host_tests():
        raise SystemExit(1)
    if args.port:
        uart_test(args.port)
    if args.openocd_tcl:
        timer_test(args.openocd_tcl, args.show_trace)
