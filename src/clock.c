#include "stm32f4xx.h"
#include "clock.h"

static volatile uint32_t g_ms_ticks = 0U;

void SysTick_Handler(void)
{
    g_ms_ticks++;
}

void clock_init(void)
{
    /* Aktifkan oscillator internal HSI 16 MHz */
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0U) {
        /* Tunggu hingga HSI stabil */
    }

    /* Reset prescaler bus AHB/APB1/APB2 ke /1 (16 MHz) */
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);

    /* Pilih HSI sebagai system clock (SYSCLK) */
    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) {
        /* Tunggu switch ke HSI selesai */
    }

    /* Matikan HSE/PLL agar hemat daya & tidak bergantung kristal eksternal */
    RCC->CR &= ~(RCC_CR_PLLON | RCC_CR_HSEON);

    /* Flash latency 0 wait state cukup untuk 16 MHz */
    FLASH->ACR &= ~FLASH_ACR_LATENCY;

    /* Perbarui variabel global SystemCoreClock (CMSIS) -> 16000000UL */
    SystemCoreClockUpdate();

    /* Konfigurasi SysTick interrupt setiap 1 ms */
    SysTick_Config(SystemCoreClock / 1000U);
}

uint32_t clock_millis(void)
{
    return g_ms_ticks;
}

void delay_ms(uint32_t ms)
{
    const uint32_t start = g_ms_ticks;
    while ((g_ms_ticks - start) < ms) {
        __NOP();
    }
}
