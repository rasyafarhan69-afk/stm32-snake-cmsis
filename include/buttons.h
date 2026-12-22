#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>

/* Bitmask event tombol yang baru ditekan (rising press edge) */
#define BTN_EVT_NONE   0x00U
#define BTN_EVT_UP     (1U << 0)
#define BTN_EVT_DOWN   (1U << 1)
#define BTN_EVT_LEFT   (1U << 2)
#define BTN_EVT_RIGHT  (1U << 3)
#define BTN_EVT_ANY    (BTN_EVT_UP | BTN_EVT_DOWN | BTN_EVT_LEFT | BTN_EVT_RIGHT)

/**
 * @brief Inisialisasi PB12..PB15 sebagai input dengan internal pull-up.
 */
void buttons_init(void);

/**
 * @brief Polling & debounce tombol secara non-blocking.
 * @return Bitmask BTN_EVT_* untuk tombol yang BARU ditekan pada siklus ini.
 */
uint8_t buttons_poll_events(void);

#endif /* BUTTONS_H */
