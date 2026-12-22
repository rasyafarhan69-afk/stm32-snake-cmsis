#include "stm32f4xx.h"
#include "config.h"
#include "clock.h"
#include "buttons.h"
#include "max7219.h"
#include "snake_game.h"

/**
 * @brief Inisialisasi LED onboard Black Pill (PC13, active LOW)
 *        sebagai indikator heartbeat bahwa firmware berjalan normal.
 */
static void led_status_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;

    /* PC13: General purpose output push-pull */
    GPIOC->MODER &= ~(3U << (LED_STATUS_PIN * 2U));
    GPIOC->MODER |=  (1U << (LED_STATUS_PIN * 2U));
    GPIOC->OTYPER &= ~(1U << LED_STATUS_PIN);
    GPIOC->PUPDR &= ~(3U << (LED_STATUS_PIN * 2U));

    /* Mulai dalam kondisi mati (HIGH karena active LOW) */
    GPIOC->BSRR = (1U << LED_STATUS_PIN);
}

static void led_status_toggle(void)
{
    GPIOC->ODR ^= (1U << LED_STATUS_PIN);
}

int main(void)
{
    /* 1. Inisialisasi clock sistem (HSI 16 MHz) dan SysTick 1 ms */
    clock_init();

    /* 2. Inisialisasi LED heartbeat PC13 */
    led_status_init();

    /* 3. Inisialisasi tombol PB12..PB15 (internal pull-up, active LOW) */
    buttons_init();

    /* 4. Inisialisasi SPI1 + modul dot matrix MAX7219 8x8 */
    max7219_init();

    /* 5. Inisialisasi permainan Snake (layar awal / title animation) */
    snake_init();

    uint32_t last_led_ms = clock_millis();

    while (1) {
        const uint32_t now = clock_millis();

        /* Kedipkan LED PC13 tiap 500 ms */
        if ((now - last_led_ms) >= LED_HEARTBEAT_MS) {
            last_led_ms = now;
            led_status_toggle();
        }

        /* Baca event tombol dengan debounce non-blocking */
        const uint8_t btn_events = buttons_poll_events();

        /* Jalankan state machine & render permainan Snake */
        snake_update(btn_events, now);
    }
}
