#include "stm32f4xx.h"
#include "config.h"
#include "clock.h"
#include "max7219.h"

/* Register address MAX7219 */
#define MAX7219_REG_NOOP         0x00U
#define MAX7219_REG_DIGIT0       0x01U
#define MAX7219_REG_DECODE_MODE  0x09U
#define MAX7219_REG_INTENSITY    0x0AU
#define MAX7219_REG_SCAN_LIMIT   0x0BU
#define MAX7219_REG_SHUTDOWN     0x0CU
#define MAX7219_REG_DISPLAY_TEST 0x0FU

static inline void cs_high(void)
{
    GPIOA->BSRR = (1U << MAX7219_CS_PIN);
}

static inline void cs_low(void)
{
    GPIOA->BSRR = (1U << (MAX7219_CS_PIN + 16U));
}

static void spi1_gpio_init(void)
{
    /* Aktifkan clock GPIOA dan SPI1 */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    (void)RCC->APB2ENR;

    /* Pastikan CS (PA4) HIGH sebelum mode output aktif agar tidak glitch */
    cs_high();

    /* PA4 (CS): General purpose output push-pull, fast speed, no pull */
    GPIOA->MODER &= ~(3U << (MAX7219_CS_PIN * 2U));
    GPIOA->MODER |=  (1U << (MAX7219_CS_PIN * 2U));
    GPIOA->OTYPER &= ~(1U << MAX7219_CS_PIN);
    GPIOA->OSPEEDR &= ~(3U << (MAX7219_CS_PIN * 2U));
    GPIOA->OSPEEDR |=  (2U << (MAX7219_CS_PIN * 2U));
    GPIOA->PUPDR &= ~(3U << (MAX7219_CS_PIN * 2U));

    /* PA5 (CLK / SPI1_SCK): Alternate function AF5, push-pull, fast speed */
    GPIOA->MODER &= ~(3U << (MAX7219_CLK_PIN * 2U));
    GPIOA->MODER |=  (2U << (MAX7219_CLK_PIN * 2U));
    GPIOA->OTYPER &= ~(1U << MAX7219_CLK_PIN);
    GPIOA->OSPEEDR &= ~(3U << (MAX7219_CLK_PIN * 2U));
    GPIOA->OSPEEDR |=  (2U << (MAX7219_CLK_PIN * 2U));
    GPIOA->PUPDR &= ~(3U << (MAX7219_CLK_PIN * 2U));
    GPIOA->AFR[0] &= ~(0xFU << (MAX7219_CLK_PIN * 4U));
    GPIOA->AFR[0] |=  (5U   << (MAX7219_CLK_PIN * 4U));

    /* PA7 (DIN / SPI1_MOSI): Alternate function AF5, push-pull, fast speed */
    GPIOA->MODER &= ~(3U << (MAX7219_DIN_PIN * 2U));
    GPIOA->MODER |=  (2U << (MAX7219_DIN_PIN * 2U));
    GPIOA->OTYPER &= ~(1U << MAX7219_DIN_PIN);
    GPIOA->OSPEEDR &= ~(3U << (MAX7219_DIN_PIN * 2U));
    GPIOA->OSPEEDR |=  (2U << (MAX7219_DIN_PIN * 2U));
    GPIOA->PUPDR &= ~(3U << (MAX7219_DIN_PIN * 2U));
    GPIOA->AFR[0] &= ~(0xFU << (MAX7219_DIN_PIN * 4U));
    GPIOA->AFR[0] |=  (5U   << (MAX7219_DIN_PIN * 4U));
}

static void spi1_init(void)
{
    /* Reset konfigurasi SPI1 */
    SPI1->CR1 = 0U;
    SPI1->CR2 = 0U;

    /*
     * Konfigurasi SPI1:
     * - Master mode (MSTR = 1)
     * - Software slave management (SSM = 1, SSI = 1) -> CS dikontrol PA4
     * - 16-bit data frame (DFF = 1) -> [15:8]=Register, [7:0]=Data
     * - SPI Mode 0: CPOL = 0, CPHA = 0, MSB first (LSBFIRST = 0)
     * - Baud rate: f_PCLK2 / 64 = 16 MHz / 64 = 250 kHz (sangat stabil di breadboard)
     */
    SPI1->CR1 = SPI_CR1_MSTR |
                SPI_CR1_SSM  |
                SPI_CR1_SSI  |
                SPI_CR1_DFF  |
                SPI_CR1_BR_2 | SPI_CR1_BR_0;

    /* Aktifkan SPI1 */
    SPI1->CR1 |= SPI_CR1_SPE;
}

void max7219_send(uint8_t reg, uint8_t data)
{
    const uint16_t frame = (uint16_t)(((uint16_t)reg << 8U) | (uint16_t)data);

    while ((SPI1->SR & SPI_SR_TXE) == 0U) {
        /* Tunggu TX buffer kosong */
    }

    cs_low();
    __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP();

    SPI1->DR = frame;

    while ((SPI1->SR & SPI_SR_TXE) == 0U) {
        /* Tunggu frame masuk shift register */
    }
    while ((SPI1->SR & SPI_SR_BSY) != 0U) {
        /* Tunggu transmisi fisik selesai */
    }

    /* Bersihkan flag RXNE/OVR dengan membaca DR dan SR */
    (void)SPI1->DR;
    (void)SPI1->SR;

    /* Jeda singkat sebelum latch CS naik */
    __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP();

    cs_high();
    __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP();
}

void max7219_set_intensity(uint8_t level)
{
    if (level > 15U) {
        level = 15U;
    }
    max7219_send(MAX7219_REG_INTENSITY, level);
}

void max7219_clear(void)
{
    for (uint8_t row = 0U; row < DISPLAY_HEIGHT; row++) {
        max7219_send((uint8_t)(MAX7219_REG_DIGIT0 + row), 0x00U);
    }
}

static void max7219_apply_config(void)
{
    max7219_send(MAX7219_REG_DISPLAY_TEST, 0x00U); /* Normal mode */
    max7219_send(MAX7219_REG_DECODE_MODE,  0x00U); /* Raw LED matrix */
    max7219_send(MAX7219_REG_SCAN_LIMIT,   0x07U); /* Scan semua 8 baris */
    max7219_set_intensity(MAX7219_INTENSITY);      /* Kecerahan */
    max7219_send(MAX7219_REG_SHUTDOWN,     0x01U); /* Nyalakan display */
}

void max7219_init(void)
{
    spi1_gpio_init();
    spi1_init();

    /* Tunggu tegangan suplai MAX7219 benar-benar stabil saat boot */
    delay_ms(100U);

    /* Sequence inisialisasi standar MAX7219 */
    max7219_send(MAX7219_REG_DISPLAY_TEST, 0x00U); /* Normal mode */
    max7219_send(MAX7219_REG_SHUTDOWN,     0x00U); /* Off saat setup */
    max7219_clear();                               /* Kosongkan layar */
    max7219_apply_config();
}

void max7219_render(const uint8_t rows[8])
{
    uint8_t hw_rows[8] = { 0U };

#if (DISPLAY_SWAP_XY == 0U) && (DISPLAY_FLIP_X == 0U) && (DISPLAY_FLIP_Y == 0U)
    for (uint8_t y = 0U; y < DISPLAY_HEIGHT; y++) {
        hw_rows[y] = rows[y];
    }
#else
    for (uint8_t y = 0U; y < DISPLAY_HEIGHT; y++) {
        const uint8_t row_bits = rows[y];
        for (uint8_t x = 0U; x < DISPLAY_WIDTH; x++) {
            if ((row_bits & (uint8_t)(1U << (7U - x))) != 0U) {
                uint8_t tx = x;
                uint8_t ty = y;
#if (DISPLAY_SWAP_XY != 0U)
                const uint8_t tmp = tx;
                tx = ty;
                ty = tmp;
#endif
#if (DISPLAY_FLIP_X != 0U)
                tx = (uint8_t)(7U - tx);
#endif
#if (DISPLAY_FLIP_Y != 0U)
                ty = (uint8_t)(7U - ty);
#endif
                hw_rows[ty] |= (uint8_t)(1U << (7U - tx));
            }
        }
    }
#endif

    /* Re-apply register kontrol agar otomatis pulih jika kabel sempat goyang/reset */
    max7219_apply_config();

    for (uint8_t row = 0U; row < DISPLAY_HEIGHT; row++) {
        max7219_send((uint8_t)(MAX7219_REG_DIGIT0 + row), hw_rows[row]);
    }
}
