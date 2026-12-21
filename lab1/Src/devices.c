#include "devices.h"
#include "i2c.h"

enum { PCA9538 = 0x70, OUTPUT_PORT = 1, PORT_CONFIG = 3 };

enum { SSD1306 = 0x3c, OLED_COMMAND = 0, OLED_DATA = 0x40 };

static bool reset_oled(void) {
    // Вывод P0 расширителя соединён с входом сброса дисплея.
    // Настраиваем его как выход и даём короткий импульс низкого уровня.
    if (!i2c_write_register(PCA9538, OUTPUT_PORT, 0xff) ||
        !i2c_write_register(PCA9538, PORT_CONFIG, 0xfe) ||
        !i2c_write_register(PCA9538, OUTPUT_PORT, 0xfe) ||
        !i2c_write_register(PCA9538, OUTPUT_PORT, 0xff))
        return false;
    pause_ms(2);
    return true;
}

static bool oled_init(void) {
    // Команды из таблицы 3 пособия. Параметры идут сразу за кодом команды.
    static const uint8_t commands[] = {
        0xae, 0x20, 0,                      // Гасим экран и выбираем горизонтальную адресацию.
        0xc8, 0x40, 0x81, 255,  0xa1, 0xa6, // Ориентация и контраст.
        0xa8, 63,   0xa4, 0xd3, 0,          // Все 64 строки без сдвига.
        0xd5, 240,  0xd9, 34,   0xda, 18,   0xdb, 32, 0x8d, 20, // Такты и питание.
        0x21, 0,    127,  0x22, 0,    7, // 128 столбцов и 8 страниц по 8 строк.
        0xaf                             // Включаем экран.
    };
    return reset_oled() && i2c_write(SSD1306, OLED_COMMAND, commands, sizeof commands);
}

bool oled_write_frame(const uint8_t pixels[FRAME_BYTES]) {
    return i2c_write(SSD1306, OLED_DATA, pixels, FRAME_BYTES);
}

static uint8_t magnetometer;

enum { WHO_AM_I = 0x0f, LSM9DS1_ID = 0x3d, CTRL1 = 0x20, CTRL2, CTRL3, CTRL4, CTRL5, X_LOW = 0x28 };

static bool find_magnetometer(void) {
    // Адрес зависит от подключения вывода выбора адреса на плате.
    const uint8_t addresses[] = {0x1c, 0x1e};
    for (unsigned i = 0; i < 2; i++) {
        uint8_t id;
        if (i2c_read_register(addresses[i], WHO_AM_I, &id) && id == LSM9DS1_ID) {
            magnetometer = addresses[i];
            return true;
        }
    }
    return false;
}

static bool magnetometer_init(void) {
    if (!find_magnetometer())
        return false;
    return i2c_write_register(magnetometer, CTRL1, 0x7c) && // X и Y, 80 измерений в секунду.
           i2c_write_register(magnetometer, CTRL2, 0) &&    // Диапазон ±4 Гс.
           i2c_write_register(magnetometer, CTRL4, 12) &&   // Высокая точность по Z.
           i2c_write_register(magnetometer, CTRL5, 64) && // Сохраняем пару байтов до конца чтения.
           i2c_write_register(magnetometer, CTRL3, 0);    // Непрерывные измерения.
}

bool devices_init(void) {
    i2c_init();
    return oled_init() && magnetometer_init();
}

bool read_magnetic_field(int field[AXIS_COUNT]) {
    for (int axis = X; axis < AXIS_COUNT; axis++) {
        uint8_t low, high;
        uint8_t reg = X_LOW + 2 * axis;
        if (!i2c_read_register(magnetometer, reg, &low) ||
            !i2c_read_register(magnetometer, reg + 1, &high))
            return false;
        // Датчик хранит каждую проекцию в двух байтах. Бит 15 задаёт знак.
        field[axis] = (int16_t)((high << 8) | low);
    }
    return true;
}
