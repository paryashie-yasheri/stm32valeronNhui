#include "i2c.h"
#define REG(address) (*(volatile uint32_t *)(address))
#define RCC_AHB1ENR REG(0x40023830UL)
#define RCC_APB1ENR REG(0x40023840UL)
#define RCC_APB1RSTR REG(0x40023820UL)
#define GPIOB_MODER REG(0x40020400UL)
#define GPIOB_OTYPER REG(0x40020404UL)
#define GPIOB_AFRH REG(0x40020424UL)
#define I2C_CR1 REG(0x40005400UL)
#define I2C_CR2 REG(0x40005404UL)
#define I2C_DR REG(0x40005410UL)
#define I2C_SR1 REG(0x40005414UL)
#define I2C_SR2 REG(0x40005418UL)
#define I2C_CCR REG(0x4000541CUL)
#define I2C_TRISE REG(0x40005420UL)

enum {
    ENABLE = 1,
    START = 1 << 8,
    STOP = 1 << 9,
    START_SENT = 1,
    ADDRESS_ACK = 2,
    TRANSFER_DONE = 4,
    RX_READY = 1 << 6,
    TX_EMPTY = 1 << 7,
    BUS_ERRORS = 0xf00,
    BUS_BUSY = 2,
    POLL_LIMIT = 60000
};

static void configure_bus_pins(void) {
    RCC_AHB1ENR |= 1U << 1;
    RCC_APB1ENR |= 1U << 21;
    (void)RCC_APB1ENR;
    // PB8 задаёт такты, PB9 передаёт данные. В режиме открытого стока
    // устройство тянет линию вниз, а резистор возвращает её к единице.
    GPIOB_OTYPER |= 3U << 8;
    GPIOB_AFRH = (GPIOB_AFRH & ~255U) | 0x44; // AF4 подключает I2C1.
    GPIOB_MODER = (GPIOB_MODER & ~(15U << 16)) | (10U << 16);
}

void i2c_init(void) {
    configure_bus_pins();
    RCC_APB1RSTR |= 1U << 21;
    RCC_APB1RSTR &= ~(1U << 21);
    // При отношении длительностей 2 к 1 частота равна 45 МГц / (3 * 38).
    I2C_CR2 = 45;
    I2C_CCR = 0x8000 | 38;
    I2C_TRISE = 14; // Бюджет на подъём сигнала составляет 300 нс.
    I2C_CR1 = ENABLE;
}

static bool wait_for(unsigned flag) {
    // Если устройство отключили, ограничиваем число попыток.
    for (unsigned attempt = 0; attempt < POLL_LIMIT; attempt++) {
        unsigned status = I2C_SR1;
        if (status & BUS_ERRORS)
            return false;
        if (status & flag)
            return true;
    }
    return false;
}

static bool start_transfer(uint8_t device, bool reading) {
    I2C_CR1 = ENABLE | START;
    if (!wait_for(START_SENT))
        return false;
    // Семь старших бит задают адрес. Младший бит выбирает чтение или запись.
    I2C_DR = (device << 1) | reading;
    if (!wait_for(ADDRESS_ACK))
        return false;
    (void)I2C_SR2; // Чтение SR1, затем SR2 сбрасывает флаг ADDR.
    return true;
}

static bool select_register(uint8_t device, uint8_t reg) {
    unsigned attempts = POLL_LIMIT;
    while (I2C_SR2 & BUS_BUSY)
        if (--attempts == 0)
            return false;
    if (!start_transfer(device, false))
        return false;
    I2C_DR = reg;
    return true;
}

static bool abort_transfer(void) {
    I2C_CR1 = ENABLE | STOP;
    I2C_SR1 = 0;
    return false;
}

bool i2c_write(uint8_t device, uint8_t reg, const uint8_t *data, unsigned count) {
    if (!select_register(device, reg))
        return abort_transfer();
    for (unsigned i = 0; i < count; i++) {
        if (!wait_for(TX_EMPTY))
            return abort_transfer();
        I2C_DR = data[i];
    }
    // Пустой регистр ещё не означает, что последний бит вышел на шину.
    if (!wait_for(TRANSFER_DONE))
        return abort_transfer();
    I2C_CR1 = ENABLE | STOP;
    return true;
}

bool i2c_write_register(uint8_t device, uint8_t reg, uint8_t value) {
    return i2c_write(device, reg, &value, 1);
}

bool i2c_read_register(uint8_t device, uint8_t reg, uint8_t *value) {
    // Сначала передаём номер регистра. Повторный START меняет направление.
    if (!select_register(device, reg) || !wait_for(TRANSFER_DONE))
        return abort_transfer();
    if (!start_transfer(device, true))
        return abort_transfer();
    // Нужен один байт. При отключённом ACK запрашиваем STOP сразу после адреса.
    I2C_CR1 = ENABLE | STOP;
    if (!wait_for(RX_READY))
        return abort_transfer();
    *value = I2C_DR;
    return true;
}
