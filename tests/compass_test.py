"""Run against the connected board. Restore default scaling on exit."""
import sys
import time
from serial import serial_for_url

if sys.argv[1].startswith('ftdi:'):
    import pyftdi.serialext

with serial_for_url(sys.argv[1], baudrate=38400, timeout=.2) as port:
    def expect(prefix):
        deadline = time.monotonic() + 2
        while time.monotonic() < deadline:
            reply = port.readline().strip()
            if reply.startswith(prefix):
                return reply
        raise TimeoutError(prefix)

    def data():
        return list(map(int, expect(b'DATA ').split()[1:]))

    port.write(b'PING\n')
    expect(b'PONG')
    try:
        for scale in [100, 0, 200, 100]:
            port.write(f'SET {scale} {scale} {scale}\n'.encode())
            expect(b'OK')
            data()
            values = data()[:3]
            print(scale, values, flush=True)
            if scale == 0:
                assert values == [0]*3
            else:
                assert all(abs(n) <= 328*scale for n in values)
        port.write(b'SET 201 0 0\n')
        expect(b'ERR')
        prev = data()[3]
        start = time.monotonic()
        for i in range(110):
            current = data()[3]
            assert current == (prev+1)%100, (prev,current)
            prev = current
        fps = 110/(time.monotonic()-start)
        print(f'{fps:.2f} frames/s')
        assert fps >= 20
    finally:
        port.write(b'SET 100 100 100\n')
