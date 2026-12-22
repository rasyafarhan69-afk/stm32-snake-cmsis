#ifndef SNAKE_GAME_H
#define SNAKE_GAME_H

#include <stdint.h>

/**
 * @brief Inisialisasi state awal permainan Snake (masuk ke layar judul).
 */
void snake_init(void);

/**
 * @brief Update logika dan render permainan secara non-blocking.
 * @param btn_events Bitmask BTN_EVT_* dari buttons_poll_events().
 * @param now_ms     Timestamp saat ini dalam milidetik (clock_millis()).
 */
void snake_update(uint8_t btn_events, uint32_t now_ms);

#endif /* SNAKE_GAME_H */
