"""SDK-1.1M compass. Pass a serial port or an FTDI URL."""
import argparse
from datetime import datetime
import tkinter as tk
from tkinter import ttk
from serial import serial_for_url, SerialException


def run(port, log):
    def record(direction, line):
        print(datetime.now().isoformat(timespec="milliseconds"), direction, line,
              file=log, flush=True)

    def send(line):
        port.write((line + "\n").encode("ascii"))
        record("TX", line)

    send("PING")
    root = tk.Tk()
    root.title("Компас · SDK-1.1M")
    panel = ttk.Frame(root, padding=18)
    panel.pack()
    status = tk.StringVar(value="Ожидание PONG")
    ttk.Label(panel, textvariable=status).pack()
    dial = tk.Canvas(panel, width=280, height=280, bg="#102836", highlightthickness=0)
    dial.pack(pady=12)
    dial.create_oval(24, 24, 256, 256, outline="#578897", width=2)
    for x, y, label in [(140, 12, "+Y"), (140, 268, "−Y"),
                        (12, 140, "−X"), (268, 140, "+X")]:
        dial.create_text(x, y, text=label, fill="white")
    arrow = dial.create_line(140, 140, 140, 140, width=4, fill="#51e4c2",
                             arrow=tk.LAST, arrowshape=(16, 20, 7))
    values = tk.StringVar(value="X —   Y —   Z —")
    ttk.Label(panel, textvariable=values, font="TkFixedFont").pack()
    controls = []
    for axis in "XYZ":
        row = ttk.Frame(panel)
        row.pack(fill="x")
        ttk.Label(row, text=axis + " %").pack(side="left")
        slider = tk.Scale(row, from_=0, to=200, orient="horizontal", length=240)
        slider.set(100)
        slider.pack(side="right")
        controls.append(slider)

    def apply():
        send("SET " + " ".join(str(s.get()) for s in controls))

    button = ttk.Button(panel, text="Применить масштаб", command=apply, state="disabled")
    button.pack(pady=8)
    buffer = bytearray()

    def poll():
        try:
            buffer.extend(port.read(1024))
        except SerialException:
            status.set("Порт отключён")
            button.configure(state="disabled")
            return
        while b"\n" in buffer:
            end = buffer.index(10)
            line = buffer[:end].decode("ascii", "replace").strip()
            del buffer[:end+1]
            record("RX", line)
            if line == "PONG":
                status.set("Стенд подключён")
                button.configure(state="normal")
            elif line in ("OK", "ERR", "I2C_ERROR"):
                status.set(line)
            elif line.startswith("DATA "):
                try:
                    x, y, z, frame = map(int, line.split()[1:])
                except ValueError:
                    continue
                values.set(f"X {x}   Y {y}   Z {z}   · {frame:02d}")
                scale = 106 / max((x*x + y*y)**0.5, 1)
                dial.coords(arrow, 140, 140, 140+x*scale, 140-y*scale)
                dial.itemconfigure(arrow, state="normal" if x or y else "hidden")
        root.after(15, poll)

    poll()
    root.mainloop()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    args = parser.parse_args()
    if args.port.startswith("ftdi:"):
        import pyftdi.serialext
    with open("compass.log", "a", encoding="utf-8") as log:
        with serial_for_url(args.port, baudrate=38400, timeout=0) as port:
            run(port, log)
