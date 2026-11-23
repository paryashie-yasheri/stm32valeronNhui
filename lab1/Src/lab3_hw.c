#include "board.h"
#include "lab3_hw.h"

#define REGISTER(address) (*(volatile uint32_t *)(address))
#define RCC_CR       REGISTER(0x40023800UL)
#define RCC_PLLCFGR  REGISTER(0x40023804UL)
#define RCC_CFGR     REGISTER(0x40023808UL)
#define RCC_APB1ENR  REGISTER(0x40023840UL)
#define PWR_CR       REGISTER(0x40007000UL)
#define FLASH_ACR    REGISTER(0x40023C00UL)
#define GPIOD_AFRH   REGISTER(0x40020C24UL)
#define TIM4_CR1     REGISTER(0x40000800UL)
#define TIM4_EGR     REGISTER(0x40000814UL)
#define TIM4_CCMR1   REGISTER(0x40000818UL)
#define TIM4_CCMR2   REGISTER(0x4000081CUL)
#define TIM4_CCER    REGISTER(0x40000820UL)
#define TIM4_PSC     REGISTER(0x40000828UL)
#define TIM4_ARR     REGISTER(0x4000082CUL)
#define TIM4_CCR2    REGISTER(0x40000838UL)
#define TIM4_CCR3    REGISTER(0x4000083CUL)
#define TIM4_CCR4    REGISTER(0x40000840UL)

enum { PWM_COUNTS = LAB3_TIM4_HZ / LAB3_PWM_HZ };
_Static_assert(LAB3_TIM4_HZ % LAB3_PWM_HZ == 0 && PWM_COUNTS <= UINT16_MAX,
               "TIM4 must represent the PWM period and the 100% compare value");

void lab3_clock_init(void)
{
    /* Reset starts on HSI. Select voltage scale 1 and set Flash wait states
       before switching SYSCLK to the PLL. */
    RCC_APB1ENR |= 1U << 28;
    (void)RCC_APB1ENR;
    PWR_CR |= 3U << 14;
    FLASH_ACR = (3U << 8) | 3U;

    /* HSI 16 MHz / 16 * 360 / 4 = 90 MHz. AHB /1, APB1 and APB2 /2. */
    RCC_PLLCFGR = 16U | (360U << 6) | (1U << 16) | (8U << 24);
    RCC_CFGR = (4U << 10) | (4U << 13);
    RCC_CR |= 1U << 24;
    while ((RCC_CR & (1U << 25)) == 0) {}
    RCC_CFGR |= 2U;
    while ((RCC_CFGR & (3U << 2)) != (2U << 2)) {}
}

void lab3_pwm_init(void)
{
    enum { PWM_MODE_1_PRELOADED = (6U << 4) | (1U << 3) };

    RCC_APB1ENR |= 1U << 2;
    *RCC_AHB1ENR |= 1U << 3;
    (void)*RCC_AHB1ENR;
    TIM4_CR1 = 1U << 7; /* ARR preload */
    TIM4_PSC = 0;
    TIM4_ARR = PWM_COUNTS - 1;
    TIM4_CCMR1 = PWM_MODE_1_PRELOADED << 8;
    TIM4_CCMR2 = PWM_MODE_1_PRELOADED | (PWM_MODE_1_PRELOADED << 8);
    const uint16_t dark[GARLAND_COLORS] = {0};
    lab3_pwm_write(dark);
    TIM4_EGR = 1; /* Load the prescaler, period and initial duties. */
    TIM4_CCER = (1U << 4) | (1U << 8) | (1U << 12);
    TIM4_CR1 |= 1;

    /* PD13/14/15, AF2 = TIM4 CH2/3/4 respectively. */
    GPIOD_AFRH = (GPIOD_AFRH & ~(0xFFFU << 20)) | (0x222U << 20);
    *GPIOD_MODER = (*GPIOD_MODER & ~(0x3FU << 26)) | (0x2AU << 26);
}

static uint32_t compare_value(uint16_t level)
{
    return ((uint32_t)level * PWM_COUNTS + GARLAND_FULL / 2) / GARLAND_FULL;
}

void lab3_pwm_write(const uint16_t levels[GARLAND_COLORS])
{
    /* Apply all three preloaded channels at the same PWM period boundary. */
    TIM4_CR1 |= 1U << 1;
    TIM4_CCR2 = compare_value(levels[0]);
    TIM4_CCR3 = compare_value(levels[1]);
    TIM4_CCR4 = compare_value(levels[2]);
    TIM4_CR1 &= ~(1U << 1);
}
