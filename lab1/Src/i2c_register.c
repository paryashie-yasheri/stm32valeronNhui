#include "i2c_register.h"
#include "lab3_hw.h"

#define REG(address) (*(volatile uint32_t *)(address))
#define RCC_AHB1ENR REG(0x40023830UL)
#define RCC_APB1ENR REG(0x40023840UL)
#define RCC_APB1RSTR REG(0x40023820UL)
#define GPIOB_MODER REG(0x40020400UL)
#define GPIOB_OTYPER REG(0x40020404UL)
#define GPIOB_IDR REG(0x40020410UL)
#define GPIOB_BSRR REG(0x40020418UL)
#define GPIOB_AFRH REG(0x40020424UL)
#define I2C_CR1 REG(0x40005400UL)
#define I2C_CR2 REG(0x40005404UL)
#define I2C_DR REG(0x40005410UL)
#define I2C_SR1 REG(0x40005414UL)
#define I2C_SR2 REG(0x40005418UL)
#define I2C_CCR REG(0x4000541CUL)
#define I2C_TRISE REG(0x40005420UL)

enum {
    APB1_MHZ = LAB3_APB1_HZ / 1000000, I2C_HZ = 100000, TIMEOUT_MS = 4,
    SCL = 1U << 8, SDA = 1U << 9, PINS = SCL | SDA,
    PIN_MODES = 0xFU << 16, AF_MODES = 0xAU << 16, GPIO_MODES = 0x5U << 16,
    ENABLE = 1U, START = 1U << 8, STOP = 1U << 9,
    SB = 1U, ADDR = 1U << 1, BTF = 1U << 2, RXNE = 1U << 6, TXE = 1U << 7,
    ERRORS = 0xDF00, BUSY = 1U << 1
};

static enum {
    WAIT_BUS, SEND_WRITE_ADDRESS, SEND_REGISTER, SEND_VALUE, WAIT_WRITE,
    SEND_READ_ADDRESS, START_RECEIVE, RECEIVE,
    RECOVER_LOW, RECOVER_HIGH, RECOVER_STOP_LOW, RECOVER_STOP_HIGH, RECOVER_RELEASE
} state;
static uint32_t started, recovery_tick;
static unsigned recovery_pulses;
static uint8_t address_byte, register_number, write_value;
static bool reading;

static void reset_peripheral(void)
{
    RCC_APB1RSTR |= 1U << 21;
    RCC_APB1RSTR &= ~(1U << 21);
    I2C_CR2 = APB1_MHZ;
    I2C_CCR = LAB3_APB1_HZ / (2U * I2C_HZ); /* Standard mode: 45 MHz / (2 * 225) = 100 kHz. */
    I2C_TRISE = APB1_MHZ + 1;
    I2C_CR1 = ENABLE; /* ACK and POS remain clear for a one-byte read. */
}

void i2c_init(void)
{
    RCC_AHB1ENR |= 1U << 1;
    RCC_APB1ENR |= 1U << 21;
    (void)RCC_APB1ENR;
    GPIOB_OTYPER |= 3U << 8;
    GPIOB_AFRH = (GPIOB_AFRH & ~0xFFU) | 0x44U;
    GPIOB_MODER = (GPIOB_MODER & ~PIN_MODES) | AF_MODES;
    reset_peripheral();
}

void i2c_start(uint32_t now, uint8_t address, uint8_t reg, bool read, uint8_t value)
{
    started = now;
    address_byte = (uint8_t)(address << 1);
    register_number = reg;
    reading = read;
    write_value = value;
    state = WAIT_BUS;
}

static void recover_bus(uint32_t now)
{
    I2C_CR1 = 0;
    GPIOB_BSRR = PINS;
    GPIOB_MODER = (GPIOB_MODER & ~PIN_MODES) | GPIO_MODES;
    recovery_tick = now;
    recovery_pulses = 0;
    state = RECOVER_LOW;
}

static I2cResult recovery_poll(uint32_t now)
{
    if (now == recovery_tick)
        return I2C_PENDING;
    recovery_tick = now;

    switch (state) {
    case RECOVER_LOW:
        if (GPIOB_IDR & SCL) {
            GPIOB_BSRR = SCL << 16;
            state = (GPIOB_IDR & SDA) || recovery_pulses == 9
                ? RECOVER_STOP_LOW : RECOVER_HIGH;
            break;
        }
        /* An external device still holds SCL. Release the pins and retry later. */
        GPIOB_BSRR = PINS;
        state = RECOVER_RELEASE;
        break;
    case RECOVER_HIGH:
        GPIOB_BSRR = SCL;
        ++recovery_pulses;
        state = RECOVER_LOW;
        break;
    case RECOVER_STOP_LOW:
        GPIOB_BSRR = SDA << 16;
        state = RECOVER_STOP_HIGH;
        break;
    case RECOVER_STOP_HIGH:
        GPIOB_BSRR = SCL;
        state = RECOVER_RELEASE;
        break;
    case RECOVER_RELEASE:
        GPIOB_BSRR = SDA;
        GPIOB_MODER = (GPIOB_MODER & ~PIN_MODES) | AF_MODES;
        reset_peripheral();
        return I2C_FAILED;
    default:
        break;
    }
    return I2C_PENDING;
}

I2cResult i2c_poll(uint32_t now, uint8_t *value)
{
    if (state >= RECOVER_LOW)
        return recovery_poll(now);

    uint32_t status = I2C_SR1;
    if ((status & ERRORS) || now - started >= TIMEOUT_MS) {
        recover_bus(now);
        return I2C_PENDING;
    }

    switch (state) {
    case WAIT_BUS:
        if (!(I2C_SR2 & BUSY)) {
            I2C_CR1 |= START;
            state = SEND_WRITE_ADDRESS;
        }
        break;
    case SEND_WRITE_ADDRESS:
        if (status & SB) {
            I2C_DR = address_byte;
            state = SEND_REGISTER;
        }
        break;
    case SEND_REGISTER:
        if (status & ADDR) {
            (void)I2C_SR2; /* SR1 then SR2 clears ADDR. */
            I2C_DR = register_number;
            state = reading ? WAIT_WRITE : SEND_VALUE;
        }
        break;
    case SEND_VALUE:
        if (status & TXE) {
            I2C_DR = write_value;
            state = WAIT_WRITE;
        }
        break;
    case WAIT_WRITE:
        if (status & BTF) {
            if (reading) {
                I2C_CR1 |= START;
                state = SEND_READ_ADDRESS;
            } else {
                I2C_CR1 |= STOP;
                return I2C_DONE;
            }
        }
        break;
    case SEND_READ_ADDRESS:
        if (status & SB) {
            I2C_DR = address_byte | 1U;
            state = START_RECEIVE;
        }
        break;
    case START_RECEIVE:
        if (status & ADDR) {
            /* Keep the ADDR clear and STOP request adjacent for a one-byte read. */
            uint32_t primask;
            __asm volatile ("mrs %0, primask; cpsid i" : "=r"(primask) :: "memory");
            (void)I2C_SR2;
            I2C_CR1 |= STOP;
            __asm volatile ("msr primask, %0" :: "r"(primask) : "memory");
            state = RECEIVE;
        }
        break;
    case RECEIVE:
        if (status & RXNE) {
            *value = (uint8_t)I2C_DR;
            return I2C_DONE;
        }
        break;
    default: /* Recovery states are handled above. */
        break;
    }
    return I2C_PENDING;
}
