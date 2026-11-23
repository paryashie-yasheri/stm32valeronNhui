# Lab 3 — Garland (variant 2)

The firmware runs on the SDK-1.1M STM32F427VITx module. Use the board's **DBG USB** connector for JTAG and USART6. In STM32CubeIDE import the existing `lab1` project and build it. The project name is unchanged. Alternatively, with the GNU Arm toolchain on PATH:

```sh
make -C lab1
```

The CLI build produces `lab1/build/lab3.elf`. If the compiler comes from a CubeIDE installation, pass `CROSS_COMPILE=/path/to/bin/arm-none-eabi-` to Make. Use the SDK-specific `lab1/SDK1_1_M FTDBG.cfg` OpenOCD configuration and the CubeIDE OpenOCD scripts. In CubeIDE select the **User Defined** configuration script, start Debug, and resume from `main`. To program the CLI build from the repository root:

```sh
openocd -s lab1 -f 'lab1/SDK1_1_M FTDBG.cfg' -c 'program lab1/build/lab3.elf verify reset exit'
```

Connect to USART6 with 38400 baud, 8N1 and no flow control. Enable terminal local echo if you want to see the actual keystrokes alongside the firmware's status messages.

```sh
picocom --baud 38400 --databits 8 --parity n --stopbits 1 --flow n /dev/ttyUSB1
```

## Keys

| Key | Action |
| --- | --- |
| `1` / `2` | Next / previous mode, wrapping across four presets and the user mode |
| `3` / `4` | Multiply playback speed by 1.1 / 0.9, within 10–1000% |
| `5` | Print the saved user sequence |
| Enter | Start a new draft |

In the editor, `g`, `y`, `r` and `o` select a color or off. `+` / `-` change brightness by 10 percentage points. `]` / `[` change duration by 100 ms (100–5000 ms). `f` toggles between a linear transition to the target and holding the target for the entire step. `a` adds the step. `s` saves and starts the user mode, and `q` discards the draft. The draft holds up to eight steps and must include at least two distinct colors with nonzero brightness. Saved settings last until reset. The current mode keeps playing while the draft is edited.

## Verification

Run the host tests with Python 3 and a native C compiler. The script compiles and calls the actual C application logic.

```sh
python3 tests/lab3_garland.py
```

With the firmware freshly reset and the terminal closed, add `--port` to exercise the real board UART, including single-character input, CRLF handling, editing and sequence playback selection.

```sh
python3 tests/lab3_garland.py --port /dev/ttyUSB1
```

If an OpenOCD Tcl server is already attached and the firmware is freshly reset, add
`--openocd-tcl 6666` to the UART command. The script reads the running clock and PWM
configuration and checks that the per-channel compare values vary during playback.
Add `--show-trace` to see green, yellow and red duty-cycle bars at 100 ms intervals.

```sh
python3 tests/lab3_garland.py --port /dev/ttyUSB1 --openocd-tcl 6666 --show-trace
```

The hardware PWM runs on TIM4 channels 2–4 (PD13–15). To measure the carrier, scope any of those pins during a fade when duty is between 0% and 100%. The expected period is 250 µs.

Build the report with `typst compile --root . report-template/lab3.typ`. See the [requirements and defense checklist](docs/LAB3_REQUIREMENTS.md).
