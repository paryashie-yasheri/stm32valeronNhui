# Lab 2 checklist — UART

Source: [SDK-1.1M manual](../SDK-1.1M_26092301.pdf), Lab 2 (section 5.2, printed pages 78–82), plus the lab-wide report and code requirements (printed pages 72–73). Check the branch for your assigned variant.

## Before implementation

- [ ] Confirm the assigned variant and baud rate.
- [ ] Read manual sections 1.3 (interrupts) and 1.4 (UART).
- [ ] Review the SDK-1.1M schematic for the debug UART signal/pin assignment.
- [ ] Study the STM32F4 RM0090 USART section: modes, configuration, registers, and register fields.
- [ ] Study PM0214’s NVIC section: interrupt organization and use.
- [ ] Review the STM32 HAL USART driver and the generated `usart.c` / `usart.h` initialization.
- [ ] Create an STM32CubeIDE project template and configure the clock tree.
- [ ] Configure the UART controller and its MCU input/output pins for the SDK board.

## Part 1 — HAL-based UART drivers and application

- [ ] Implement a UART driver using STM32 HAL in polling mode.
- [ ] Make polling receive nonblocking: return a status when no byte is available; never wait indefinitely for input.
- [ ] Disable interrupts from the UART peripheral in polling mode.
- [ ] Implement a second HAL-based UART driver in interrupt mode.
- [ ] Make interrupt-mode send and receive nonblocking: return immediately without waiting for transfer completion.
- [ ] Buffer both received and transmitted data in queues so temporary application delays do not lose bytes.
- [ ] Make queue capacity configurable at compile time.
- [ ] Keep the queue implementation independent of the application/variant logic.
- [ ] Implement the assigned variant using both driver modes; the application must support switching/running with interrupts and without them as required by the variant.
- [ ] Echo every character received by the board so it appears in the terminal.
- [ ] Start each new board message on a new line.
- [ ] Reply to every command: use the response specified by the variant, or `OK` when no response is specified.
- [ ] Report unsupported commands.
- [ ] Set the UART baud rate to the assigned variant’s value.
- [ ] Test both modes, including periods with no incoming data and bursts of input; verify no blocking and no lost bytes within the configured queue capacity.

## Variant-specific application requirements

### Variant 1 — Traffic light (57,600 bit/s)

- [ ] Extend the traffic-light application with selectable button behavior and configurable red-light timeout (in seconds).
- [ ] `?` reports the current LED state (`red`, `yellow`, `green`, or `blinking green`), mode (`mode 1`/`mode 2`), red timeout, and interrupt mode (`I`/`P`).
- [ ] `set mode 1` / `set mode 2` selects whether button presses are handled or ignored, as defined by the application’s modes.
- [ ] `set timeout X` updates the red period to X seconds.
- [ ] `set interrupts on` / `set interrupts off` selects interrupt or polling mode.

### Variant 2 — Garland (38,400 bit/s)

- [ ] Support four additional user-defined blink sequences; each has 2–8 states.
- [ ] Each state is one of `g`, `r`, `y`, or `n` (green, red, yellow, all off); never light more than one LED at a time.
- [ ] Let the user set a separate switching period for each sequence, with at least three choices (for example 200, 500, and 1000 ms).
- [ ] `new ...` accepts the sequence until Enter, then prompts for its period and accepts that until Enter.
- [ ] Assign new sequences IDs 5–8 in order; after all slots are used, overwrite 5 and continue cycling through 8.
- [ ] Print the assigned ID after saving a sequence.
- [ ] Switch active sequence both with the board button and with `set X`.
- [ ] Support `set interrupts on` / `set interrupts off`.

### Variant 3 — Morse code (115,200 bit/s)

- [ ] Decode button-entered dot/dash sequences for the Latin alphabet and print each decoded letter as `received symbol: X`.
- [ ] For each character received over UART, print `transmitting symbol: X`, encode it, and play it on an LED.
- [ ] Queue up to eight incoming characters while an LED message is playing, then play them in order.
- [ ] Keep button capture/decoding and output active while UART reception and LED playback continue.
- [ ] Toggle interrupts on/off when `+` is received and print `interrupts on` or `interrupts off`.

### Variant 4 — Calculator (19,200 bit/s)

- [ ] Parse input of the form `number operator number =` over UART, using decimal digits and `+`, `-`, `*`, `/`.
- [ ] End the first number on the operator; end the second on `=`; also stop accepting a number after five digits.
- [ ] Use signed 16-bit `short int` values for both operands and the result; operands are nonnegative, result may be negative.
- [ ] Detect input and result overflow and invalid operations; on error, light the red LED and print `error` instead of a result.
- [ ] Toggle interrupt/polling mode with the board button; print which mode is active.
- [ ] When the mode changes, clear all partial input and prompt the user to start again.

### Variant 5 — Code lock (9,600 bit/s)

- [ ] Accept the code over UART: eight Latin letters (case-insensitive) and digits.
- [ ] On the correct sequence, light green temporarily, then return to input mode.
- [ ] Signal each correct element with one yellow blink; each incorrect element with one red blink and reset input to the beginning.
- [ ] After three incorrect entries, blink red for a period, then return to input mode.
- [ ] If the sequence is not completed within a bounded time, reset to the beginning.
- [ ] Allow changing the unlock sequence: receive `+`, then a new sequence (Enter or eight characters), ask whether to activate it, and activate only after `y`.
- [ ] Toggle interrupt/polling mode with the board button and report the active mode.

## Part 2 — choose and complete one approach

### Option A: custom register-level UART driver

- [ ] Implement initialization for interrupt and polling modes, receive, transmit, and status checking.
- [ ] Use only HAL’s `USART_TypeDef` register structure and define constants if useful; implement the remaining UART/USART support yourself (no HAL/LL UART functions or other HAL/LL UART data structures).
- [ ] Replace all HAL/LL UART setup and use in the application with the custom driver.
- [ ] Disable UART initialization in the `.ioc` graphical configuration so the generated code does not configure it.
- [ ] Prepare to explain in detail how the custom driver differs from HAL and LL.

### Option B: UART software simulator

- [ ] Implement the assigned variant’s application behavior behind a serial channel (virtual COM port or `/dev/tty`); register-level simulation is not required.
- [ ] Create or use a virtual COM port (for example, a pair created with `socat`).
- [ ] Connect to the simulator using PuTTY or an equivalent terminal.
- [ ] Interrupt and polling modes are not required for the simulator.
- [ ] Document the technologies chosen and how to launch/connect to the simulator.

## Code quality and report

- [ ] Do not use an RTOS.
- [ ] Keep code readable, with meaningful names and minimal duplicated logic.
- [ ] Separate drivers and logically independent modules into files; keep application logic free of hardware-specific details.
- [ ] Avoid unnecessary busy-wait loops, especially in drivers.
- [ ] Include report cover details: university, faculty/department, course, lab number/title, variant, each author’s name/group, instructor, and year.
- [ ] Describe the required application behavior and its logic.
- [ ] Describe the architecture and driver relationships; include an application flowchart or equivalent.
- [ ] Include any required supplementary material (for Part 2, describe the custom driver or simulator as applicable).
- [ ] Include your own source code (main application, drivers, and authored libraries); generated and standard/third-party library code need not be reproduced. A repository link may supplement, not replace, required report content.
- [ ] Include conclusions from the work.
- [ ] Make the report self-contained; use searchable text, not screenshots of text/code.
- [ ] Format the report to the manual’s stated requirements: ГОСТ 2.105-95; 12–14 pt body text; 1–1.5 line spacing; margins at least 2 cm; readable dark text/figures on a light background; numbered and captioned figures/tables with in-text references; numbered pages except the cover.

## Demo and defense preparation

- [ ] Demonstrate the assigned application and its UART commands at the specified baud rate.
- [ ] Demonstrate both interrupt and polling operation for Part 1.
- [ ] Explain UART framing/protocol, the STM32 USART configuration/register roles, and the NVIC interrupt flow.
- [ ] Explain the SDK-1.1M UART wiring and the relevant schematic connections.
- [ ] Explain your driver/application architecture and the libraries/tooling used.
- [ ] If doing Part 2A, explain your register-level implementation and differences from HAL/LL; if doing Part 2B, show the simulator and terminal connection.

## Assignment details to confirm

- Assigned variant: __________
- Part 2 choice (custom driver / simulator): __________
- Baud rate: __________
- Names and group: __________
