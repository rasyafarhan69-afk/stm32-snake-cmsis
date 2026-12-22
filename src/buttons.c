#include "stm32f4xx.h"
#include "config.h"
#include "clock.h"
#include "buttons.h"

#define BTN_COUNT 4U

typedef struct {
    uint8_t  pin;
    uint8_t  event_mask;
    uint8_t  last_raw;
    uint8_t  stable;
    uint32_t last_change_ms;
} ButtonState;

static ButtonState g_buttons[BTN_COUNT] = {
    { BTN_UP_PIN,    BTN_EVT_UP,    0U, 0U, 0U },
    { BTN_DOWN_PIN,  BTN_EVT_DOWN,  0U, 0U, 0U },
    { BTN_LEFT_PIN,  BTN_EVT_LEFT,  0U, 0U, 0U },
    { BTN_RIGHT_PIN, BTN_EVT_RIGHT, 0U, 0U, 0U },
};

static inline uint8_t read_pressed(uint8_t pin)
{
    /* Active LOW: tombol terhubung ke GND, logika 0 berarti ditekan */
    return ((GPIOB->IDR & (1U << pin)) == 0U) ? 1U : 0U;
}

void buttons_init(void)
{
    /* Aktifkan clock GPIOB */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC->AHB1ENR;

    const uint32_t now = clock_millis();

    for (uint8_t i = 0U; i < BTN_COUNT; i++) {
        const uint8_t pin = g_buttons[i].pin;

        /* Mode Input (MODER = 00) */
        GPIOB->MODER &= ~(3U << (pin * 2U));

        /* Internal Pull-Up (PUPDR = 01) */
        GPIOB->PUPDR &= ~(3U << (pin * 2U));
        GPIOB->PUPDR |=  (1U << (pin * 2U));
    }

    /* Tunggu sesaat agar pull-up internal stabil sebelum membaca kondisi awal */
    for (volatile uint32_t d = 0U; d < 200U; d++) {
        __NOP();
    }

    for (uint8_t i = 0U; i < BTN_COUNT; i++) {
        const uint8_t initial = read_pressed(g_buttons[i].pin);
        g_buttons[i].last_raw = initial;
        g_buttons[i].stable = initial;
        g_buttons[i].last_change_ms = now;
    }
}

uint8_t buttons_poll_events(void)
{
    uint8_t events = BTN_EVT_NONE;
    const uint32_t now = clock_millis();

    for (uint8_t i = 0U; i < BTN_COUNT; i++) {
        ButtonState *btn = &g_buttons[i];
        const uint8_t raw = read_pressed(btn->pin);

        if (raw != btn->last_raw) {
            btn->last_raw = raw;
            btn->last_change_ms = now;
        } else if ((raw != btn->stable) && ((now - btn->last_change_ms) >= BTN_DEBOUNCE_MS)) {
            btn->stable = raw;
            if (raw == 1U) {
                events |= btn->event_mask;
            }
        }
    }

    return events;
}
