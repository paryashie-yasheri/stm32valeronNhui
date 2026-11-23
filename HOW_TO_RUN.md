# Lab 4 — I²C keypad and garland (variant 2)

The firmware runs on the SDK-1.1M STM32F427VITx module. Use the board's **DBG USB** connector for JTAG and USART6. In STM32CubeIDE import the existing `lab1` project and build it. The project name is unchanged. Alternatively, with the GNU Arm toolchain on PATH:

```sh
make -C lab1
```

The CLI build produces `lab1/build/lab4.elf`. If the compiler comes from a CubeIDE installation, pass `CROSS_COMPILE=/path/to/bin/arm-none-eabi-` to Make. Use the SDK-specific `lab1/SDK1_1_M FTDBG.cfg` OpenOCD configuration and the CubeIDE OpenOCD scripts. In CubeIDE select the **User Defined** configuration script, start Debug, and resume from `main`. To program the CLI build from the repository root:

```sh
openocd -s lab1 -f 'lab1/SDK1_1_M FTDBG.cfg' -c 'program lab1/build/lab4.elf verify reset exit'
```

Connect to USART6 with 38400 baud, 8N1 and no flow control. The terminal displays status and keypad test codes. Input comes from the physical keypad.

```sh
picocom --baud 38400 --databits 8 --parity n --stopbits 1 --flow n /dev/ttyUSB1
```

## Keypad

At startup the application plays preset 1. Tap the side-panel user button to
toggle keypad test mode. In test mode each debounced press prints its numeric
code. Tap the side button again to resume application input. The animation keeps
playing in both modes.

Codes are assigned left to right in each row, starting at the top. The board's
SB labels are numbered down each column.

| Code | Button | Playback | Editor |
| --- | --- | --- | --- |
| 1 | SB1 | Next mode | Green |
| 2 | SB5 | Previous mode | Yellow |
| 3 | SB9 | Speed ×1.1 | Red |
| 4 | SB2 | Speed ×0.9 | Off |
| 5 | SB6 | Print saved sequence | Brightness +10 percentage points |
| 6 | SB10 | — | Brightness −10 percentage points |
| 7 | SB3 | — | Duration +100 ms |
| 8 | SB7 | — | Duration −100 ms |
| 9 | SB11 | — | Toggle fade / hold |
| 10 | SB4 | — | Cancel |
| 11 | SB8 | — | Add step |
| 12 | SB12 | Open editor | Save and play |

Speed is bounded to 10–1000%, a step lasts 100–5000 ms, and the draft holds up
to eight steps. A valid sequence includes two distinct colors at nonzero
brightness. Saved settings remain in RAM until reset.

## Verification

The Python verifier compiles and exercises the actual C scanner and application
against a simulated PCA9538, then runs the inherited animation tests.

```sh
python3 -B tests/lab4_keypad.py
```

With the board flashed, picocom closed, and a local OpenOCD Tcl server on port
6666, run the live check. The script resets the board, checks UART startup and
the I²C/PWM configuration, confirms that four-row scans are completing,
and samples the three PWM channels. Pass `--elf lab1/Debug/lab1.elf` when the
board is running the CubeIDE build.

```sh
python3 -B tests/lab4_keypad.py --port /dev/ttyUSB1 --openocd-tcl 6666 --show-trace
```

Add `--interactive` to follow prompts for all 12 physical keys, hold and chord
handling, mode switching, and application navigation. Without OpenOCD, give
`--port` and reset the board when prompted. UART and debugger checks run on the
host. No test commands are included in the firmware.

Build the report with `typst compile --root . report-template/lab4.typ`. See the
[requirements and defense checklist](docs/LAB4_REQUIREMENTS.md).
