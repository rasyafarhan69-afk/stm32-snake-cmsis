#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

/**
 * @brief Inisialisasi clock sistem (HSI 16 MHz) dan SysTick 1 ms.
 */
void clock_init(void);

/**
 * @brief Mengembalikan waktu berjalan dalam milidetik sejak boot.
 */
uint32_t clock_millis(void);

/**
 * @brief Blocking delay dalam satuan milidetik.
 */
void delay_ms(uint32_t ms);

#endif /* CLOCK_H */
