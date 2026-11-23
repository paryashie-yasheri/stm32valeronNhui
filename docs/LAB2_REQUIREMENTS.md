# Lab 2 UART Requirements
[Конспект для защиты на русском](LAB2_THEORY_RU.md)

See the [SDK-1.1M manual](../SDK-1.1M_26092301.pdf), section 5.2, printed pages 78–82. This project implements Variant 2, Garland. The [Lab 2 checklist](LAB2_CHECKLIST.md) covers all five variants and the report and defense requirements.

## Оригинальный текст методички

Раздел 5.2, печатные страницы 78–80.

### 5.2. Лабораторная работа 2. Последовательный интерфейс UART

### Цели работы

1. Изучить протокол передачи данных по интерфейсу UART.

2. Получить базовые знания об организации системы прерываний в микроконтроллерах на примере микроконтроллера STM32.

3. Изучить устройство и принципы работы контроллера интерфейса UART, получить навыки организации обмена данными по UART в режимах опроса и прерываний.

### Задание

### Часть 1. Разработка программы для стенда с использованием интерфейса UART.

Разработать и реализовать два варианта драйвера UART для стенда SDK-1.1M: с использованием прерываний и в «режиме опроса» (без использования прерываний).

Драйверы должны базироваться на использовании функций стандартного драйвера UART, входящего в состав библиотеки HAL для STM32.

Функции драйвера, использующего прерывания, должны обеспечивать работу в «неблокирующем» режиме (возврат из функции происходит сразу же, без ожидания окончания приема/отправки), а также буферизацию как принимаемых, так и отправляемых данных в буфере типа «очередь» для исключения случайной потери данных. Размер буфера должен быть настраиваемым на этапе компиляции программы. Реализация буфера не должна быть завязана на особенности прикладной задачи программы.

В драйвере, не использующем прерывания, функция приема данных также должна быть «неблокирующей», то есть она не должна «повисать» до приема данных (которые могут никогда не поступить). При отсутствии данных она должна возвращать соответствующий статус.

При использовании режима «без прерываний» прерывания от соответствующего блока UART должны быть запрещены.

С использованием данных драйверов написать программу, которая реализует определенную вариантом функциональность. Для всех вариантов должно быть реализовано два режима работы программы: с использованием и без использования прерываний.

Каждый принимаемый стендом символ должен отсылаться обратно, чтобы он был выведен в консоли (так называемое «эхо»). Каждое новое сообщение от стенда должно выводиться с новой строки. Если вариант предусматривает работу с командами, то на каждую команду должен выводиться ответ, определенный в задании или «ОК», если ответ не требуется. Если введена команда, которая не поддерживается, должно быть выведено сообщение об этом.

Скорость работы интерфейса UART должна соответствовать указанной в варианте задания.

### Часть 2. Изучение логики работы приемопередатчика UART в STM32.

Данная часть выполняется одним из двух способов на выбор исполнителей.

### Способ 1.

Разработать собственную реализации драйвера UART (не HAL и LL) и внедрить ее в разработанную ранее программу для стенда.

Требования к драйверу:

   - должны быть реализованы функции инициализации UART в режиме прерываний

и в режиме опроса, приема и передачи данных, проверки состояния;

   - допускается использование определенной в HAL структуры регистров типа

USART_TypeDef и define-определений; остальные структуры и функции для

работы с UART/USART использовать нельзя, требуется разработать свои

варианты.

При внедрении разработанного драйвера необходимо удалить из программы все обращения к функциям стандартных библиотек HAL и LL для настройки и использования UART, в том числе необходимо отключить инициализацию UART в графическом конфигураторе (файл *.ioc). Все должно выполняться с помощью функций разработанного драйвера.

Для защиты данной части требуется уметь детально объяснить, чем разработанный драйвер отличается от стандартных драйверов HAL и LL.

### Способ 2.

Разработать программный симулятор стенда в части его взаимодействия по UART.

Требования:

   - симуляция на уровне регистров не требуется – достаточно описать прикладную

логику, с которой можно взаимодействовать через последовательный канал

(виртуальный COM-порт или /dev/tty), при этом сам симулятор должен создавать

или использовать готовый виртуальный COM-порт;

   - разделения на режимы прерываний и опроса не требуется; реализовать удобный

вариант;

   - можно использовать готовые средства для создания пар виртуальных COM-

портов, такие как утилита socat;

   - подключение к симулятору должно выполняться через терминал Putty или

аналогичный.

Симулятор должен реализовывать логику, близкую к заданию лабораторной работы по варианту.

Выбор технологий для реализации симулятора – на усмотрение исполнителей.

### Порядок выполнения работы

1. Изучить:

   - разделы учебного пособия:
     - 1.3. Прерывания;
     - 1.4. Последовательный интерфейс UART;
   - электрическую принципиальную схему стенда в части назначения сигналов

отладочного интерфейса UART;

   - раздел справочного руководства RM0090: «Universal synchronous asynchronous receiver

transmitter (USART)», знать устройство контроллера USART, режимы его работы и

способы настройки, назначение регистров UART и их отдельных полей – не

обязательно знать точные числовые значения, но нужно понимать режимы и принцип

работы;

   - раздел справочного руководства PM0214 (programming manual) [43] о контроллере

прерываний: «Nested vectored interrupt controller (NVIC)», знать принципы организации

системы прерываний в микроконтроллере STM32F4 и приемы ее использования;

   - состав стандартного драйвера USART из библиотеки HAL и содержимое создаваемых

генератором файлов usart.c/.h.

2. Подготовить шаблон проекта для STM32CubeIDE, настроить тактовые частоты.

3. Задать настройки контроллера UART, настроить входы и выходы микроконтроллера.

4. Разработать драйверы UART для работы в режимах опроса и прерывания. Драйвер, работающий в режиме прерывания, должен поддерживать буферизацию данных и работу в «неблокирующем режиме».

5. Разработать программу согласно варианту задания и провести ее тестирование.

6. Выполнить вторую часть лабораторной работы.

## Summary

### Part 1 — HAL UART

Implement polling and interrupt modes using STM32 HAL. Polling receive must return immediately with a status when no data is available, and USART interrupts must be disabled in that mode. Interrupt mode must offer nonblocking send and receive with reusable RX and TX queues whose capacities are configurable at compile time.

Run the same application in both modes. Echo each received character and start each board message on a new line. Reply to commands with the variant response or `OK` when no response is specified. Report unsupported commands.

### Variant 2 — Garland

Use 38,400 bit/s. Extend the garland with four custom sequences in slots 5–8. Each new sequence contains two to eight states. A state lights one LED (green, red, or yellow) or leaves all LEDs off. Every custom sequence has its own step period.

| Input | Behavior |
| --- | --- |
| `new gryn` + Enter | Accept a sequence made up of `g`, `r`, `y`, and `n`, then ask for its step period. Offer at least three choices. Save on Enter and print the slot number. After slot 8, overwrite slot 5 and continue in order. |
| `set X` | Select saved sequence X. The board button must also switch sequences. |
| `set interrupts on` / `set interrupts off` | Switch the UART between interrupt and polling mode. |

### Part 2 — Choose one option

- **Custom UART driver.** Implement polling and interrupt initialization, send, receive, and status checks. Integrate the driver into the same application. Remove HAL and LL UART calls from this build and disable generated UART initialization in the `.ioc` if one is used. Be prepared to explain how the custom driver differs from HAL and LL.
- **UART simulator.** Implement the variant's application behavior over a virtual serial port that a terminal can open. Register simulation and separate interrupt and polling modes are optional.

See [HOW_TO_RUN.md](../HOW_TO_RUN.md) for the project build and terminal setup.

## Where the requirements are implemented

This cross-reference is based on source inspection. The default build uses the custom driver. The HAL build requires the external dependencies and compiler definitions in [HOW_TO_RUN.md](../HOW_TO_RUN.md#lab-2-builds). For the links below, the line number is shown in the label so it is available when viewing the document locally.

| Requirement | Code and verification notes |
| --- | --- |
| CubeIDE project, clock, MCU pins, and UART setup | [CubeIDE project file](../lab1/.cproject), [startup and GPIO setup, main.c:3–55](../lab1/Src/main.c#L3-L55), and [USART6 clock and PC6/PC7 setup, uart.c:217–230](../lab1/Src/uart.c#L217-L230). The custom build uses the 16 MHz reset clock. |
| Part 1 HAL polling and interrupt modes | [HAL initialization, uart.c:131–142](../lab1/Src/uart.c#L131-L142), [mode changes, uart.c:156–180](../lab1/Src/uart.c#L156-L180), and [HAL interrupt handler and callbacks, uart.c:57–90](../lab1/Src/uart.c#L57-L90). The [startup vector, startup_stm32f427vitx.s:217](../lab1/Startup/startup_stm32f427vitx.s#L217) connects the USART6 interrupt. |
| Polling receive returns an empty status and disables UART interrupts | [Polling receive, uart.c:184–199](../lab1/Src/uart.c#L184-L199) uses a zero HAL timeout or tests the custom driver's RX-ready flag, returning false without data. [Switching to polling, uart.c:156–180](../lab1/Src/uart.c#L156-L180) disables the USART6 NVIC interrupt and aborts HAL interrupt reception or clears the custom RX interrupt bit. The transition itself waits for pending TX work. |
| Nonblocking interrupt send and receive, with compile-time RX/TX buffering | [Queue capacity and generic push/pop operations, uart.c:10–50](../lab1/Src/uart.c#L10-L50), [receive API, uart.c:241–248](../lab1/Src/uart.c#L241-L248), and [send API, uart.c:249–259](../lab1/Src/uart.c#L249-L259). In interrupt mode the driver returns immediately. Each index has one writer, and the USART6 handler starts queued transmissions. RX bytes can be dropped if the queue fills, and the application retries TX in [console_putc, part2.c:27–31](../lab1/Src/part2.c#L27-L31). |
| Same application in both modes and builds | [Application entry, main.c:47–55](../lab1/Src/main.c#L47-L55), [garland loop, part2.c:264–275](../lab1/Src/part2.c#L264-L275), and [interrupt commands and their OK replies, part2.c:175–183](../lab1/Src/part2.c#L175-L183). |
| Echo, line formatting, and command feedback | [Per-byte echo and Enter handling, part2.c:197–234](../lab1/Src/part2.c#L197-L234), [CRLF conversion, part2.c:33–41](../lab1/Src/part2.c#L33-L41), and [command replies and fallback usage message, part2.c:135–195](../lab1/Src/part2.c#L135-L195). Normal command replies follow the echoed Enter. Period prompts leave the cursor on the input line, and button-triggered status output can begin on that same line. The fresh-line requirement is therefore only partially enforced. |
| Variant 2 UART speed of 38,400 bit/s | [HAL baud setting and custom BRR calculation, uart.c:131–152](../lab1/Src/uart.c#L131-L152). |
| Garland states, custom sequences, and individual periods | [Sequence validation and period choices, part2.c:99–133](../lab1/Src/part2.c#L99-L133), [new sequence prompt, save, slot announcement, and rollover, part2.c:135–174](../lab1/Src/part2.c#L135-L174), [LED output, part2.c:48–62](../lab1/Src/part2.c#L48-L62), and [per-sequence playback timing, part2.c:253–262](../lab1/Src/part2.c#L253-L262). |
| Sequence selection by command or board button | [Sequence selection and cycling, part2.c:64–98](../lab1/Src/part2.c#L64-L98), [set command, part2.c:185–193](../lab1/Src/part2.c#L185-L193), and [debounced board button, part2.c:237–251](../lab1/Src/part2.c#L237-L251). |
| Part 2 Option 1 custom UART initialization, send, receive, and status | [Custom USART6 ISR, uart.c:109–127](../lab1/Src/uart.c#L109-L127), [register initialization, uart.c:144–152](../lab1/Src/uart.c#L144-L152), [interrupt control, uart.c:156–180](../lab1/Src/uart.c#L156-L180), and [send and receive paths, uart.c:184–214](../lab1/Src/uart.c#L184-L214). Status handling is integrated into the ISR and I/O operations through register flags and return values. The driver exposes no separate public status function. |
| Part 2 custom build without HAL or LL UART calls or generated initialization | [Compile-time HAL selection and direct-register branches, uart.c:57–215](../lab1/Src/uart.c#L57-L215). With `LAB2_USE_HAL` undefined, the default build uses register and NVIC accesses. The CubeIDE project has no checked-in `.ioc` to modify. |
| Part 2 Option 2 UART simulator | The project chose Option 1. The UART simulator requirements are optional under that choice. |
| Study, testing, and defense | The original text lists the assigned reading. [HOW_TO_RUN.md](../HOW_TO_RUN.md#open-and-build) covers building and running the firmware. For the defense, compare the HAL callbacks with the custom ISR in [uart.c:57–127](../lab1/Src/uart.c#L57-L127). Source inspection does not verify board behavior or establish that testing and study were completed. |
