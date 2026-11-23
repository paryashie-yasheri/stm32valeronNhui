#!/usr/bin/env python3
"""Exercise freshly reset Lab 2 firmware through the SDK-1.1M USB UART."""

import argparse
import math
import os
import select
import termios
import time
import tty
from contextlib import contextmanager


@contextmanager
def open_uart(path):
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY)
    try:
        original = termios.tcgetattr(fd)
        try:
            tty.setraw(fd, termios.TCSANOW)
            settings = termios.tcgetattr(fd)
            settings[2] = termios.B38400 | termios.CS8 | termios.CREAD | termios.CLOCAL
            settings[4:6] = [termios.B38400, termios.B38400]
            termios.tcsetattr(fd, termios.TCSANOW, settings)
            termios.tcflush(fd, termios.TCIOFLUSH)
            # The FTDI adapter may still deliver bytes buffered before the port opened.
            deadline = time.monotonic() + 0.2
            while (remaining := deadline - time.monotonic()) > 0:
                if not select.select([fd], [], [], remaining)[0]:
                    break
                if not os.read(fd, 4096):
                    raise OSError("UART disconnected")
            yield fd
        finally:
            termios.tcsetattr(fd, termios.TCSANOW, original)
    finally:
        os.close(fd)


def exchange(fd, command, terminator, expected_size, timeout, byte_delay):
    data = memoryview(command + terminator)
    while data:
        chunk = data[:1] if byte_delay else data
        data = data[os.write(fd, chunk):]
        if data and byte_delay:
            time.sleep(byte_delay)

    received = bytearray()
    deadline = time.monotonic() + timeout
    while True:
        remaining = deadline - time.monotonic()
        if len(received) >= expected_size:
            remaining = min(remaining, 0.05)
        if remaining <= 0 or not select.select([fd], [], [], remaining)[0]:
            return bytes(received)
        chunk = os.read(fd, 4096)
        if not chunk:
            raise OSError("UART disconnected")
        received.extend(chunk)


def run_garland(fd, timeout, byte_delay):
    def check(command, reply, *, terminator=b"\r"):
        expected = command + (b"\r\n" if terminator == b"\r" else b"\n") + reply
        actual = exchange(fd, command, terminator, len(expected), timeout, byte_delay)
        if actual != expected:
            raise AssertionError(f"{command!r}: expected {expected!r}, received {actual!r}")
        print(f"PASS {command.decode()} -> {actual!r}", flush=True)

    check(b"set interrupts on", b"OK\r\n")
    check(b"set 2", b"Active sequence 2.\r\n")
    check(b"set interrupts off", b"OK\r\n")
    check(b"set 3", b"Active sequence 3.\r\n", terminator=b"\n")
    check(b"set 8", b"No such sequence.\r\n")
    check(b"bad command", b"Commands: new gryn, set 1..8, set interrupts on|off\r\n")
    check(b"new g", b"Sequence must contain 2-8 chars: g, r, y, n.\r\n")

    for slot, sequence, period in (
        (5, b"gr", b"fast"),
        (6, b"yn", b"medium"),
        (7, b"gryn", b"slow"),
        (8, b"ggrryynn", b"200"),
        (5, b"ny", b"500"),
    ):
        check(b"new " + sequence, b"Period? fast (200), medium (500), slow (1000) ms: ")
        check(period, f"Saved as sequence {slot}.\r\n".encode())
        check(f"set {slot}".encode(), f"Active sequence {slot}.\r\n".encode())

    check(b"set interrupts on", b"OK\r\n")
    check(b"set 8", b"Active sequence 8.\r\n")
    check(b"set 1", b"Active sequence 1.\r\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="UART device, such as /dev/ttyUSB1")
    parser.add_argument("--timeout", type=float, default=2.0, help="reply timeout in seconds")
    parser.add_argument(
        "--byte-delay-ms", type=float, default=0.0,
        help="delay between input bytes, in milliseconds (default: send each command as a burst)",
    )
    args = parser.parse_args()
    if not math.isfinite(args.timeout) or args.timeout <= 0:
        parser.error("--timeout must be finite and positive")
    if not math.isfinite(args.byte_delay_ms) or args.byte_delay_ms < 0:
        parser.error("--byte-delay-ms must be finite and nonnegative")

    try:
        with open_uart(args.port) as fd:
            run_garland(fd, args.timeout, args.byte_delay_ms / 1000)
    except (AssertionError, OSError, termios.error) as error:
        parser.exit(1, f"FAIL {error}\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
