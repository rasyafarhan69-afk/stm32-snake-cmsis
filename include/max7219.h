#ifndef MAX7219_H
#define MAX7219_H

#include <stdint.h>

/**
 * @brief Inisialisasi peripheral SPI1 dan modul MAX7219 8x8.
 *        PA4 = CS (GPIO output), PA5 = CLK (AF5), PA7 = DIN (AF5).
 */
void max7219_init(void);

/**
 * @brief Kirim perintah (register, data) 16-bit ke MAX7219.
 */
void max7219_send(uint8_t reg, uint8_t data);

/**
 * @brief Atur kecerahan LED matrix (0..15).
 */
void max7219_set_intensity(uint8_t level);

/**
 * @brief Matikan semua LED di matrix.
 */
void max7219_clear(void);

/**
 * @brief Render framebuffer 8x8 (rows[y] bit (7-x)) ke MAX7219.
 *        Transformasi orientasi (FLIP_X/FLIP_Y/SWAP_XY) otomatis diterapkan.
 */
void max7219_render(const uint8_t rows[8]);

#endif /* MAX7219_H */
