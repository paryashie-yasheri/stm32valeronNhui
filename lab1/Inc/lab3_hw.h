#ifndef LAB3_HW_H
#define LAB3_HW_H

#include "garland.h"

enum {
    LAB3_CORE_HZ = 90000000,
    LAB3_APB1_HZ = LAB3_CORE_HZ / 2,
    LAB3_APB2_HZ = LAB3_CORE_HZ / 2,
    LAB3_TIM4_HZ = LAB3_CORE_HZ,
    LAB3_PWM_HZ = 4000
};

void lab3_clock_init(void);
void lab3_pwm_init(void);
void lab3_pwm_write(const uint16_t levels[GARLAND_COLORS]);

#endif
