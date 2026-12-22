#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

/* =========================================================================
 * Pin Mapping (sesuai skematik rangkaian)
 * =========================================================================
 * MAX7219 (SPI1):
 *   PA4 -> CS   (GPIO Output, Active LOW)
 *   PA5 -> CLK  (SPI1_SCK,  AF5)
 *   PA7 -> DIN  (SPI1_MOSI, AF5)
 *   5V  -> VCC
 *   GND -> GND
 *
 * Push Buttons (Internal Pull-Up, Active LOW ke GND):
 *   PB12 -> S1 Atas  (UP)
 *   PB13 -> S2 Bawah (DOWN)
 *   PB14 -> S3 Kiri  (LEFT)
 *   PB15 -> S4 Kanan (RIGHT)
 *
 * Indikator Opsional (LED onboard Black Pill, Active LOW):
 *   PC13 -> Heartbeat LED (berkedip setiap 500 ms)
 * ========================================================================= */

/* Pin bit positions on GPIOA (MAX7219) */
#define MAX7219_CS_PIN      4U   /* PA4 */
#define MAX7219_CLK_PIN     5U   /* PA5 (AF5 SPI1_SCK) */
#define MAX7219_DIN_PIN     7U   /* PA7 (AF5 SPI1_MOSI) */

/* Pin bit positions on GPIOB (Buttons) */
#define BTN_UP_PIN          12U  /* PB12 - S1 atas  */
#define BTN_DOWN_PIN        13U  /* PB13 - S2 bawah */
#define BTN_LEFT_PIN        14U  /* PB14 - S3 kiri  */
#define BTN_RIGHT_PIN       15U  /* PB15 - S4 kanan */

/* Onboard LED on GPIOC (Black Pill F411: active LOW) */
#define LED_STATUS_PIN      13U  /* PC13 */
#define LED_HEARTBEAT_MS    500U

/* =========================================================================
 * Konfigurasi Tampilan MAX7219 8x8
 * =========================================================================
 * Jika arah ular atau orientasi angka terbalik/miring karena posisi modul
 * 8x8 di breadboard, cukup ubah nilai 0 menjadi 1 di bawah ini tanpa
 * perlu mengubah kabel.
 */
#define DISPLAY_WIDTH       8U
#define DISPLAY_HEIGHT      8U
#define MAX7219_INTENSITY   4U   /* Kecerahan LED: 0 (redup) .. 15 (terang) */

#define DISPLAY_FLIP_X      0U   /* 1 = cermin kiri <-> kanan */
#define DISPLAY_FLIP_Y      0U   /* 1 = cermin atas <-> bawah */
#define DISPLAY_SWAP_XY     0U   /* 1 = putar 90 derajat (tukar sumbu X & Y) */

/* =========================================================================
 * Konfigurasi Timing Tombol & Permainan
 * ========================================================================= */
#define BTN_DEBOUNCE_MS     25U   /* Waktu debounce tombol (ms) */

#define SNAKE_INIT_LEN      3U    /* Panjang awal ular */
#define SNAKE_SPEED_INIT_MS 280U  /* Kecepatan awal (ms per langkah) */
#define SNAKE_SPEED_STEP_MS 8U    /* Pengurangan delay tiap makan apel */
#define SNAKE_SPEED_MIN_MS  110U  /* Batas tercepat (ms per langkah) */

#define FOOD_BLINK_MS       180U  /* Periode kedip titik makanan (ms) */
#define TITLE_ANIM_MS       320U  /* Kecepatan animasi layar awal (ms) */
#define GAMEOVER_LOCK_MS    250U  /* Jeda sebelum boleh restart (ms) */
#define GAMEOVER_FLASH_MS   160U  /* Kecepatan kedip saat menabrak (ms) */
#define GAMEOVER_SCORE_MS   1300U /* Durasi tampil skor / ikon X (ms) */

#endif /* CONFIG_H */
