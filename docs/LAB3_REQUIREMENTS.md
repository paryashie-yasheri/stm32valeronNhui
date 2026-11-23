# Lab 3 Timer Requirements

The manual marks Lab 3 as provisional. Implement the common requirements and the behavior for your assigned variant. See [the SDK-1.1M manual](../SDK-1.1M_26092301.pdf), section 5.3, printed pages 82–86, and the general lab requirements on pages 72–73.

## Common requirements

- Use timers to control LED brightness and/or the sound emitter as required by the variant. Timer interrupts and hardware timer channels are both permitted. Blocking waits, including `HAL_Delay()`, are prohibited.
- Communicate with the PC over UART. Process each received character individually as a keystroke, without waiting for a complete line. Choose either the polling or interrupt-driven UART driver. One implementation is sufficient.
- Set the CPU core clock and, for LED variants, the LED PWM frequency to the assigned values.

| Variant | CPU core clock | LED PWM |
| --- | ---: | ---: |
| 1. Musical keyboard | 120 MHz | — |
| 2. Garland | 90 MHz | 4,000 Hz |
| 3. LED controller | 45 MHz | 250 Hz |
| 4. Music box | 180 MHz | — |
| 5. Rhythm game | 60 MHz | 500 Hz |

Study manual section 1.5 on programmable timers, the sound-emitter portion of the board schematic, and the RM0090 chapters on basic timers (TIM6–7), general-purpose timers (TIM2–5 and TIM9–14), and advanced-control timers (TIM1 and TIM8). Review the HAL timer drivers and the generated `tim.c` and `tim.h`.

Prepare an STM32CubeIDE project and configure its clocks, MCU inputs and outputs, timers, and UART. Develop the LED and/or sound drivers needed by the variant, derive the frequency calculations, and implement and test the application. Include the formulas in the report and explain how the program implements them.

## Variant 1 Musical keyboard

Start at the first octave (fifth of the nine standard octaves) with a note duration of 1 s. Reference frequencies for keys `1`–`7` in that octave are C 261.63 Hz, D 293.67 Hz, E 329.63 Hz, F 349.23 Hz, G 392.00 Hz, A 440.00 Hz, and B 493.88 Hz. Double or halve the frequency for each octave moved up or down.

| Input | Behavior |
| --- | --- |
| `1`–`7` | Play the corresponding note in the current octave for the current duration. |
| `+` / `-` | Raise or lower the octave by one within the range from the subcontra octave through the fifth octave (positions 1–9). |
| `A` / `a` | Increase or decrease the duration by 0.1 s within 0.1–5 s. |
| Enter | Play all seven notes of the current octave in order at the current duration, with no gaps. |

Report the note, octave, and duration over UART for note and scale playback. Report the updated octave and duration for setting keys. For any other character, report “неверный символ” (invalid character) and its code.

## Variant 2 Garland

Provide four preset animations and one configurable user animation with smooth on/off fades and color transitions. Use at least two LEDs in every mode. They may light at different times.

| Input | Behavior |
| --- | --- |
| `1` / `2` | Select the next or previous mode. |
| `3` / `4` | Increase or decrease playback speed by 10% of the current speed. |
| `5` | Print the saved user animation settings over UART. |
| Enter | Open the configuration menu. |
| Implementer-defined keys | Set the LED color, brightness, whether to use a smooth transition, duration, and the end of the sequence. |

After each character, report the active mode or the current settings being entered in the menu over UART.

## Variant 3 LED controller

Provide operating and configuration modes for the side-panel LEDs. In operating mode, keys `1`–`9` light the LED at the brightness assigned to the key and switch off the previous LED. The selected LED stays lit until the next character. Key `0` turns off all LEDs. Enter opens configuration mode.

| Default LED | 10% | 40% | 100% |
| --- | --- | --- | --- |
| Green | `1` | `2` | `3` |
| Yellow | `4` | `5` | `6` |
| Red | `7` | `8` | `9` |

In configuration mode, choose the binding to edit with `1`–`9`. Choose green, yellow, or red with `a`, `b`, or `c`, respectively. Adjust duty cycle with `+` and `-` in 10-percentage-point steps within 0–100%. Press Enter to save the binding and return to operating mode. After each character, report the active mode or the settings being entered over UART.

## Variant 4 Music box

Provide four preset melodies and one configurable user melody. A melody consists of tones with specified frequencies and durations, plus rests.

| Input | Behavior |
| --- | --- |
| `1`–`4` | Play the corresponding preset melody. |
| `5` | Play the user melody. |
| Enter | Open the configuration menu. |
| Implementer-defined keys | Enter frequency (note and octave), duration, the end of the melody, and other settings needed to define it. |

After each character, report the active mode or the current settings being entered in the menu over UART.

## Variant 5 Rhythm game

Define nine pulse types using green, yellow, and red at 20%, 50%, and 100% brightness. Map each color/brightness combination one-to-one to a tone frequency that is easy to distinguish by ear and to an input key from `1` through `9`. Provide one preset sequence of at least 20 pulses.

During play, the player must enter the matching key during the current pulse. Count missed inputs as incorrect. Choose a scoring rule that rewards more correct matches and play at higher speeds. When the sequence finishes or the player stops it early, print the score and an input trace identifying correct and incorrect responses.

| Input | Behavior |
| --- | --- |
| `1`–`9` | Answer the current pulse during play. Outside a game, preview the matching pulse with LED and sound and print its color, brightness, and tone frequency. |
| `+` | Cycle through slow, medium, and fast pulse durations. Make slow play comfortable for scoring and fast play achievable. |
| `a` | Cycle through LEDs and sound, LEDs only, and sound only. |
| Enter | Start the game with a 3 s countdown interval before the sequence begins, or stop it early. |

After each character, report the selected pulse or the selected game mode over UART.

## Code, report, and defense

- Develop without an RTOS. Vendor libraries such as HAL are allowed. Use readable code and descriptive names. Keep hardware details in drivers and split the code into loosely coupled, reusable modules. Avoid duplicate code and unnecessary busy-waiting, especially in drivers.
- Include a title page with the university, faculty, department, course, lab number and topic, variant, each participant’s surname, initials and group number, the instructor’s surname and initials, and the current year.
- Include the assigned program behavior, architecture and component relationships, application algorithm, frequency formulas and their implementation, any required supporting materials, relevant original source code, and conclusions. Omit standard, third-party, and CubeMX-generated code from listings. For large projects, include the most relevant original excerpts. A repository link may supplement the listings.
- Make the report self-contained and format it as specified by the manual under GOST 2.105-95. Use black 12–14 pt body text in Times, Calibri, or a similar font, 1–1.5 line spacing, and margins of at least 2 cm. Use searchable text for the assignment and code, with monospaced code and preserved indentation. Use light backgrounds for figures and ensure they are legible in print. Number and caption figures and tables, reference them in the text, and number pages starting after the title page, which counts as page 1.
- Prepare to discuss the theory, board and MCU documentation, SDK-1.1M schematic, development tools, and source code, including the libraries used.

## Checklist

- [ ] Identify the assigned variant and review the manual, sound-emitter schematic, RM0090 timer chapters, and HAL timer files.
- [ ] Configure the STM32CubeIDE project, clocks, MCU pins, timers, and UART. Verify the assigned CPU clock and LED PWM frequency where applicable.
- [ ] Verify that LED and/or sound timing uses timer interrupts or timer channels, and that the application runs without blocking delays.
- [ ] Verify that UART handles individual keystrokes and sends the responses specified by the assigned variant.
- [ ] Variant 1 — Test all seven notes, octave and duration defaults and bounds, gapless scale playback, and invalid-character feedback.
- [ ] Variant 2 — Test all five animations, use of at least two LEDs per mode, fades and color transitions, both speed controls, and editing and reading saved settings.
- [ ] Variant 3 — Test all nine defaults, LED switching and all-off, color selection, duty-cycle steps and bounds, and saving a binding and returning to operating mode.
- [ ] Variant 4 — Test the four presets and user melody, including note frequencies, durations, rests, and menu feedback.
- [ ] Variant 5 — Test all nine pulse mappings and previews, the minimum sequence length, all speeds and output modes, and the 3 s start delay. Check scoring and correct, incorrect, and missed inputs in the trace after both completion and early stop.
- [ ] Review code for hardware isolation, module boundaries, readability, duplication, and unnecessary busy-waiting.
- [ ] Complete the report with frequency calculations, architecture, original code, conclusions, and the required formatting.
- [ ] Prepare for the defense.
