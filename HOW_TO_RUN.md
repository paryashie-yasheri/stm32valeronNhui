# HOW_TO_RUN

## Requirements

- STM32CubeIDE installed.
- SDK-1.1M with the STM32F427VITx processor module.
- USB cable connected to the board's **DBG USB** connector.

The firmware starts Lab 2 Variant 2 (Garland). The CubeIDE project is still named `lab1`. The old LED exercise is in `lab1/Src/part1.c`.

Connect to USART6 (PC6 TX, PC7 RX) at **38400 baud, 8N1, no flow control**. Turn off local echo so you see the firmware's echo.

- Press the board button or send `set 1` through `set 8` to select a saved sequence.
- Send `new gryn`, then `fast`, `medium`, or `slow`. The letters mean green, red, yellow, and off. Sequences accept 2–8 letters. Custom sequences cycle through slots 5–8.
- Send `set interrupts on` or `set interrupts off` to switch USART6 between interrupts and polling. The firmware starts in interrupt mode.

Read `main.c` for startup, `part2.c` for the garland and command parser, and `uart.c` for the UART. SysTick increments a millisecond counter. The application checks that counter to advance the LEDs without delaying the main loop. In interrupt mode, the UART interrupt moves bytes between USART6 and the receive/transmit queues.

See the [Lab 2 requirements](docs/LAB2_REQUIREMENTS.md) and [checklist](docs/LAB2_CHECKLIST.md).

## Lab 2 builds

- **Part 2, custom UART:** build the project as checked in. It sets up USART6 directly using its registers.
- **Part 1, HAL UART:** add STM32CubeF4 HAL and CMSIS to the project and define `LAB2_USE_HAL` and `STM32F427xx` in the compiler settings. Use a HAL configuration enabling UART, RCC, and Cortex support, and compile the corresponding HAL sources including the HAL core and the CMSIS `system_stm32f4xx.c` file. Keep the startup file and interrupt handlers in this project. The checked-in project does not bundle STM32CubeF4 and defaults to the custom driver.

## Open and build

1. Start STM32CubeIDE and select a workspace.
2. If `lab1` is not already in the Project Explorer, choose **File → Import → General → Existing Projects into Workspace** and select this repository's `lab1` directory.
3. Select `lab1`, then choose **Project → Build Project**. The ELF file is created at `lab1/Debug/lab1.elf`.

## Flash and run

1. Open **Run → Debug Configurations…** and create an **STM32 Cortex-M C/C++ Application** configuration for `lab1`.
2. On the **Debugger** tab, select **ST-LINK (OpenOCD)** and set **Configuration Script** to **User Defined**.
3. Browse to `lab1/SDK1_1_M FTDBG.cfg` and apply the configuration.
4. Click **Debug**. When execution stops at `main`, press **Resume (F8)**. The selected LED sequence should start.

The OpenOCD files `lab1/SDK1_1_M FTDBG.cfg` and `lab1/SDK11M_FT.cfg` configure the SDK-1.1M's built-in FTDI JTAG debugger for STM32F427.

## Lab 2 UART end-to-end test

With the board running freshly reset firmware and the serial terminal closed, run the Python test against the SDK debugger's interface 1 UART device. Substitute the actual device path if it differs.

```bash
python3 tests/lab2_uart_e2e.py /dev/ttyUSB1
```

The test checks exact UART echo and replies in both interrupt and polling modes, including sequence creation and slot rollover. It sends each command in one write by default. To reproduce manual input, add `--byte-delay-ms 5`. Reset the board before each run so the custom sequence slots start empty. Run the same test separately after flashing each firmware build.

## If the debugger cannot connect

- Check that the cable is plugged into **DBG USB**, not the processor module's USB connector.
- On Linux, grant the logged-in user access to the debugger (`0403:6010`) with a udev rule, then reload udev rules and reconnect the board. The handbook in `README.md`, section 4.2, has the rule and setup steps.
- Confirm the debug configuration uses the SDK-specific OpenOCD script above.

## ЛР3 и ЛР4 по редакции 11.10.2026

Для [ЛР3](lab3/HOW_TO_RUN.md) выполните `make -C lab3`. Вариант 2 «Компас» работает без ОС. Проект в `lab1` сохраняет ЛР2.

Для [ЛР4](lab4/HOW_TO_RUN.md) выполните `make -C lab4`. В этой версии FreeRTOS распределяет время процессора между обновлением экрана и обработкой команд ПК. Сравнить главный цикл и задачи можно в [lab3/Src/main.c](lab3/Src/main.c) и [lab4/Src/main.c](lab4/Src/main.c).
