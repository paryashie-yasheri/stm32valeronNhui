#!/usr/bin/env python3
"""Exercise the Lab 4 keypad scanner, routing and (optionally) the physical board."""
import argparse
from contextlib import contextmanager
import ctypes
import fcntl
import os
from pathlib import Path
import select
import shlex
import subprocess
import tempfile
import termios
import time
import unittest

from lab3_garland import host_tests as animation_tests, timer_test

ROOT = Path(__file__).resolve().parents[1]
BOARD_KEYS = (1, 5, 9, 2, 6, 10, 3, 7, 11, 4, 8, 12)


class KeypadTests(unittest.TestCase):
    def setUp(self):
        self.firmware.keypad_init()
        self.firmware.lab4_app_init(0)
        self.now = 0

    def scan(self, mask, milliseconds):
        self.firmware.fake_keys(mask)
        presses = []
        for _ in range(milliseconds):
            for _ in range(20):
                event = self.firmware.keypad_poll(self.now)
                if event:
                    presses.append(event)
            self.now += 1
        return presses

    def press(self, key):
        reply = ctypes.create_string_buffer(512)
        size = self.firmware.lab4_app_press(key, reply)
        self.assertEqual(size, len(reply.value))
        return reply.value.decode("ascii")

    def test_every_matrix_position_emits_exactly_one_press(self):
        for code in range(1, 13):
            self.assertEqual(self.scan(1 << (code - 1), 35), [code])
            self.assertEqual(self.scan(1 << (code - 1), 100), [])
            self.assertEqual(self.scan(0, 35), [])

    def test_press_and_release_bounce(self):
        self.assertEqual(self.scan(1, 10), [])
        self.assertEqual(self.scan(0, 10), [])
        self.assertEqual(self.scan(1, 35), [1])
        self.assertEqual(self.scan(0, 10), [])
        self.assertEqual(self.scan(1, 35), [])
        self.assertEqual(self.scan(0, 35), [])
        self.assertEqual(self.scan(1, 35), [1])

    def test_reject_chords_until_full_release(self):
        for mask in (0b11, 0b1001, 0b11011):
            self.assertEqual(self.scan(mask, 40), [])
            self.assertEqual(self.scan(1, 40), [])
            self.assertEqual(self.scan(0, 35), [])
            self.assertEqual(self.scan(1, 35), [1])
            self.assertEqual(self.scan(0, 35), [])

    def test_fault_retry_does_not_rearm_a_held_key(self):
        self.assertEqual(self.scan(0x800, 35), [12])
        self.firmware.fake_fail_next()
        self.assertEqual(self.scan(0x800, 70), [])
        self.assertGreater(self.firmware.fake_row_reads(), 24)
        self.assertEqual(self.scan(0, 35), [])
        self.assertEqual(self.scan(0x800, 35), [12])

    def test_side_button_mode_and_keypad_application(self):
        self.assertIn("Keypad test mode", self.press(0))
        for code in range(1, 13):
            self.assertEqual(self.press(code), f"Key {code}\r\n")
        self.assertIn("Application mode", self.press(0))
        self.assertIn("Mode 2", self.press(1))
        self.assertIn("Mode 1", self.press(2))
        self.assertIn("110.0%", self.press(3))
        self.assertIn("99.0%", self.press(4))
        self.assertIn("Saved user sequence", self.press(5))
        self.assertIn("Edit 0/8", self.press(12))
        self.assertIn("off", self.press(4))
        self.assertIn("green", self.press(1))
        self.assertIn("90%", self.press(6))
        self.assertIn("100%", self.press(5))
        self.assertIn("600 ms", self.press(7))
        self.assertIn("500 ms", self.press(8))
        self.assertIn("hold", self.press(9))
        self.assertIn("Step added", self.press(11))
        self.assertIn("at least two lit colors", self.press(12))
        self.assertIn("yellow", self.press(2))
        self.assertIn("red", self.press(3))
        self.assertIn("Step added", self.press(11))
        self.assertIn("Saved | Mode 5", self.press(12))
        dump = self.press(5)
        self.assertIn("1 green 100% 500 ms hold", dump)
        self.assertIn("2 red 100% 500 ms fade", dump)
        self.press(12)
        self.assertIn("Cancelled", self.press(10))


    def test_scanned_keys_build_and_save_animation(self):
        def tap(code):
            events = self.scan(1 << (code - 1), 35)
            self.assertEqual(events, [code])
            self.assertEqual(self.scan(0, 35), [])
            return self.press(events[0])

        self.assertIn("Edit 0/8", tap(12))
        self.assertIn("Step added", tap(11))
        self.assertIn("red", tap(3))
        self.assertIn("Step added", tap(11))
        self.assertIn("Saved | Mode 5", tap(12))
        self.assertIn("2 red 100% 500 ms fade", tap(5))


def host_tests():
    with tempfile.TemporaryDirectory() as tmp:
        library = Path(tmp) / "lab4.so"
        sources = ["lab1/Src/" + name + ".c" for name in
                   ("keypad", "key_debounce", "lab4_app", "garland")]
        sources.append("tests/lab4_i2c_fake.c")
        subprocess.run(
            [*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-shared", "-fPIC",
             "-Wall", "-Wextra", "-Werror", "-Ilab1/Inc", *sources, "-o", str(library)],
            check=True, cwd=ROOT,
        )
        firmware = ctypes.CDLL(str(library))
        firmware.fake_keys.argtypes = [ctypes.c_uint16]
        firmware.keypad_poll.argtypes = [ctypes.c_uint32]
        firmware.lab4_app_init.argtypes = [ctypes.c_uint32]
        firmware.lab4_app_press.argtypes = [ctypes.c_uint, ctypes.POINTER(ctypes.c_char)]
        for function in (firmware.keypad_init, firmware.fake_keys, firmware.fake_fail_next,
                         firmware.lab4_app_init):
            function.restype = None
        for function in (firmware.keypad_poll, firmware.fake_row_reads, firmware.lab4_app_press):
            function.restype = ctypes.c_uint
        KeypadTests.firmware = firmware
        suite = unittest.defaultTestLoader.loadTestsFromTestCase(KeypadTests)
        return unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful()


@contextmanager
def serial_port(port):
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
            yield serial
        finally:
            termios.tcsetattr(fd, termios.TCSAFLUSH, original)


def read_for(serial, timeout, expected=None):
    message = bytearray()
    deadline = time.monotonic() + timeout
    while True:
        remaining = deadline - time.monotonic()
        if remaining <= 0 or not select.select([serial], [], [], remaining)[0]:
            break
        message.extend(serial.read(1024))
        if expected is not None and expected in message:
            break
    return bytes(message)


def openocd_command(port, command):
    import socket
    with socket.create_connection(("127.0.0.1", port), timeout=5) as link:
        link.sendall(command.encode() + b"\x1a")
        response = bytearray()
        while not response.endswith(b"\x1a"):
            chunk = link.recv(4096)
            if not chunk:
                raise ConnectionError("OpenOCD disconnected")
            response.extend(chunk)
        return response[:-1].decode()


def physical_test(serial):
    def expect(prompt, expected):
        print(prompt, flush=True)
        reply = read_for(serial, 120, expected)
        if expected not in reply:
            raise AssertionError(f"Expected {expected!r}, got {reply!r}")
        print(reply.decode().strip(), flush=True)
        return reply

    expect("Tap the side-panel button.", b"Keypad test mode\r\n")
    for code, button in enumerate(BOARD_KEYS, 1):
        expect(f"Press SB{button} (matrix code {code}).", f"Key {code}\r\n".encode())
    expect("Press and hold SB1 for at least 2 seconds.", b"Key 1\r\n")
    assert not read_for(serial, 2), "Held key repeated"
    chord = expect(
        "Release SB1. Hold SB1 and SB5 together, then release SB1 while still holding SB5. "
        "Release SB5, then tap SB12.",
        b"Key 12\r\n",
    )
    # A leading single is valid if it had already debounced before the chord.
    assert chord in (b"Key 12\r\n", b"Key 1\r\nKey 12\r\n"), (
        f"Unexpected event during the chord: {chord!r}"
    )
    expect("Tap the side-panel button again.", b"Application mode\r\n")
    expect("Press SB1 to select the next animation.", b"Mode 2 (preset)")
    expect("Press SB5 to return to the first animation.", b"Mode 1 (preset)")


def i2c_test(port, elf):
    def read_word(address):
        result = openocd_command(port, f"capture {{mdw {address:#x}}}")
        return int(result.partition(":")[2].strip(), 16)

    timing = openocd_command(port, "capture {mdw 0x4000541c 2}")
    assert timing.partition(":")[2].split() == ["000000e1", "0000002e"], timing
    assert read_word(0x40020400) >> 16 & 15 == 0xA, "PB8/PB9 must use AF mode"
    assert read_word(0x40020404) & 0x300 == 0x300, "PB8/PB9 must be open-drain"
    assert read_word(0x40020424) & 0xFF == 0x44, "PB8/PB9 must use AF4"

    # Read program state by ELF symbol. Avoid I2C status/data registers because
    # reads may acknowledge an event while the driver is handling it.
    symbols = {}
    for line in subprocess.check_output(["nm", "-n", str(elf)], text=True).splitlines():
        fields = line.split()
        if len(fields) == 3:
            address, _, name = fields
            symbols[name] = int(address, 16)

    deadlines = set()
    completed = 0
    for sample in range(32):
        if read_word(symbols["row"]) == 4:
            completed += 1
            deadlines.add(read_word(symbols["next_frame"]))
        time.sleep((3 + sample % 5) / 1000)
    assert completed >= 3 and len(deadlines) >= 3, "I2C scanner is not completing frames"
    print("PASS: I2C1 configured for 100 kHz; PCA9538 scan completes all four rows")


def board_test(port, tcl_port, interactive, show_trace, elf):
    with serial_port(port) as serial:
        if tcl_port:
            result = openocd_command(tcl_port, "reset run")
            if result:
                raise RuntimeError(result)
        else:
            print("Reset the board now.", flush=True)
        startup = b"Lab 4 Garland | Application mode | Mode 1 (preset)\r\n"
        reply = read_for(serial, 15, startup)
        assert startup in reply, f"Missing startup message: {reply!r}"
        serial.write(b"12345\n")
        assert not read_for(serial, 0.3), "UART input must not control the application"
        if interactive:
            physical_test(serial)
    print("PASS: board UART startup and keypad-only input")
    if interactive:
        print("PASS: all 12 physical keys, held key, chord and both modes")
    if tcl_port:
        i2c_test(tcl_port, elf)
        timer_test(tcl_port, show_trace)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="run live board UART verification")
    parser.add_argument("--openocd-tcl", type=int, help="also verify the I2C and PWM registers")
    parser.add_argument("--elf", type=Path, default=ROOT / "lab1/build/lab4.elf",
                        help="matching debug ELF for reading scanner state over JTAG")
    parser.add_argument("--interactive", action="store_true", help="prompt for physical key presses")
    parser.add_argument("--show-trace", action="store_true", help="show live PWM compare percentages")
    args = parser.parse_args()
    if (args.openocd_tcl or args.interactive) and not args.port:
        parser.error("live verification options require --port")
    if args.show_trace and not args.openocd_tcl:
        parser.error("--show-trace requires --openocd-tcl")
    if args.openocd_tcl and not args.elf.is_file():
        parser.error(f"build the firmware first or specify a matching --elf: {args.elf}")
    if not (host_tests() and animation_tests()):
        raise SystemExit(1)
    if args.port:
        board_test(args.port, args.openocd_tcl, args.interactive, args.show_trace, args.elf)
