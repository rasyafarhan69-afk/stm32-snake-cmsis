#include <stdint.h>
#include "config.h"
#include "buttons.h"
#include "max7219.h"
#include "font.h"
#include "snake_game.h"

#define MAX_CELLS (DISPLAY_WIDTH * DISPLAY_HEIGHT)

typedef struct {
    uint8_t x;
    uint8_t y;
} Point;

typedef enum {
    DIR_UP = 0,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_GAME_OVER,
    STATE_WIN
} GameState;

/* Framebuffer 8x8 */
static uint8_t g_fb[DISPLAY_HEIGHT];

/* Data permainan */
static GameState g_state = STATE_TITLE;
static Point     g_snake[MAX_CELLS];
static uint8_t   g_snake_len = SNAKE_INIT_LEN;
static Point     g_food = { 5U, 3U };
static uint8_t   g_score = 0U;
static uint32_t  g_step_interval_ms = SNAKE_SPEED_INIT_MS;

/* Arah saat ini + antrian 2 input agar belokan cepat tidak memicu bunuh diri */
static Direction g_cur_dir = DIR_RIGHT;
static Direction g_dir_queue[2];
static uint8_t   g_dir_q_count = 0U;

/* Timer animasi & logika */
static uint32_t g_last_step_ms = 0U;
static uint32_t g_last_blink_ms = 0U;
static uint8_t  g_food_visible = 1U;
static uint32_t g_state_enter_ms = 0U;
static uint8_t  g_last_anim_phase = 0xFFU;
static uint8_t  g_dirty = 1U;

/* PRNG sederhana (xorshift32) */
static uint32_t g_rng_state = 0xA5C39F1DU;

static uint32_t rng_next(void)
{
    uint32_t x = g_rng_state;
    if (x == 0U) {
        x = 0xA5C39F1DU;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng_state = x;
    return x;
}

static void rng_mix(uint32_t entropy)
{
    g_rng_state ^= (entropy + 0x9E3779B9U);
    (void)rng_next();
}

static void fb_clear(void)
{
    for (uint8_t y = 0U; y < DISPLAY_HEIGHT; y++) {
        g_fb[y] = 0U;
    }
}

static void fb_set_pixel(uint8_t x, uint8_t y)
{
    if ((x < DISPLAY_WIDTH) && (y < DISPLAY_HEIGHT)) {
        g_fb[y] |= (uint8_t)(1U << (7U - x));
    }
}

static void fb_load_icon(const uint8_t icon[8])
{
    for (uint8_t y = 0U; y < DISPLAY_HEIGHT; y++) {
        g_fb[y] = icon[y];
    }
}

static void fb_draw_score(uint8_t score)
{
    fb_clear();
    if (score > 99U) {
        score = 99U;
    }
    const uint8_t tens = (uint8_t)(score / 10U);
    const uint8_t ones = (uint8_t)(score % 10U);

    /* Pusatkan angka 2 digit (3x5 + spasi 1 px + 3x5 = 7 px lebar) */
    for (uint8_t row = 0U; row < 5U; row++) {
        const uint8_t left_bits  = (uint8_t)(FONT_3X5_DIGITS[tens][row] << 5U);
        const uint8_t right_bits = (uint8_t)(FONT_3X5_DIGITS[ones][row] << 1U);
        g_fb[row + 1U] = (uint8_t)(left_bits | right_bits);
    }
}

static uint8_t is_opposite(Direction a, Direction b)
{
    return (((a == DIR_UP)    && (b == DIR_DOWN))  ||
            ((a == DIR_DOWN)  && (b == DIR_UP))    ||
            ((a == DIR_LEFT)  && (b == DIR_RIGHT)) ||
            ((a == DIR_RIGHT) && (b == DIR_LEFT))) ? 1U : 0U;
}

static void enqueue_direction(Direction dir)
{
    const Direction ref = (g_dir_q_count > 0U)
                          ? g_dir_queue[g_dir_q_count - 1U]
                          : g_cur_dir;

    if ((dir == ref) || (is_opposite(dir, ref) != 0U)) {
        return;
    }

    if (g_dir_q_count < 2U) {
        g_dir_queue[g_dir_q_count] = dir;
        g_dir_q_count++;
    } else {
        /* Ganti antrian terakhir jika penuh agar input terbaru terasa responsif */
        g_dir_queue[1] = dir;
    }
}

static void handle_direction_buttons(uint8_t btn_events)
{
    if ((btn_events & BTN_EVT_UP) != 0U) {
        enqueue_direction(DIR_UP);
    }
    if ((btn_events & BTN_EVT_DOWN) != 0U) {
        enqueue_direction(DIR_DOWN);
    }
    if ((btn_events & BTN_EVT_LEFT) != 0U) {
        enqueue_direction(DIR_LEFT);
    }
    if ((btn_events & BTN_EVT_RIGHT) != 0U) {
        enqueue_direction(DIR_RIGHT);
    }
}

static uint8_t snake_occupies(uint8_t x, uint8_t y, uint8_t ignore_tail)
{
    const uint8_t limit = (ignore_tail != 0U)
                          ? (uint8_t)(g_snake_len - 1U)
                          : g_snake_len;

    for (uint8_t i = 0U; i < limit; i++) {
        if ((g_snake[i].x == x) && (g_snake[i].y == y)) {
            return 1U;
        }
    }
    return 0U;
}

static void spawn_food(void)
{
    uint8_t free_count = 0U;
    Point free_cells[MAX_CELLS];

    for (uint8_t y = 0U; y < DISPLAY_HEIGHT; y++) {
        for (uint8_t x = 0U; x < DISPLAY_WIDTH; x++) {
            if (snake_occupies(x, y, 0U) == 0U) {
                free_cells[free_count].x = x;
                free_cells[free_count].y = y;
                free_count++;
            }
        }
    }

    if (free_count > 0U) {
        const uint32_t idx = rng_next() % free_count;
        g_food = free_cells[idx];
    }
}

static void draw_playfield(uint8_t show_food)
{
    fb_clear();
    for (uint8_t i = 0U; i < g_snake_len; i++) {
        fb_set_pixel(g_snake[i].x, g_snake[i].y);
    }
    if (show_food != 0U) {
        fb_set_pixel(g_food.x, g_food.y);
    }
}

static void prepare_ready_game(uint32_t now_ms)
{
    g_snake_len = SNAKE_INIT_LEN;
    g_snake[0] = (Point){ 3U, 3U }; /* Kepala */
    g_snake[1] = (Point){ 2U, 3U }; /* Badan  */
    g_snake[2] = (Point){ 1U, 3U }; /* Ekor   */

    /* Apel pertama tepat di depan kepala agar langsung mudah dilihat & dites */
    g_food = (Point){ 6U, 3U };

    g_cur_dir = DIR_RIGHT;
    g_dir_q_count = 0U;
    g_score = 0U;
    g_step_interval_ms = SNAKE_SPEED_INIT_MS;
    g_food_visible = 1U;

    g_state = STATE_TITLE;
    g_last_step_ms = now_ms;
    g_last_blink_ms = now_ms;
    g_state_enter_ms = now_ms;
    g_last_anim_phase = 0xFFU;

    draw_playfield(1U);
    g_dirty = 1U;
}

static void start_game_with_buttons(uint8_t btn_events, uint32_t now_ms)
{
    rng_mix(now_ms ^ (uint32_t)btn_events);

    /* Tetapkan arah awal sesuai tombol yang ditekan (hindari putar balik ke leher) */
    if ((btn_events & BTN_EVT_UP) != 0U) {
        g_cur_dir = DIR_UP;
    } else if ((btn_events & BTN_EVT_DOWN) != 0U) {
        g_cur_dir = DIR_DOWN;
    } else {
        g_cur_dir = DIR_RIGHT;
    }

    g_dir_q_count = 0U;
    g_state = STATE_PLAYING;
    g_last_step_ms = now_ms;
    g_last_blink_ms = now_ms;
    g_state_enter_ms = now_ms;
    g_food_visible = 1U;

    draw_playfield(1U);
    g_dirty = 1U;
}

static void step_snake(uint32_t now_ms)
{
    if (g_dir_q_count > 0U) {
        g_cur_dir = g_dir_queue[0];
        g_dir_queue[0] = g_dir_queue[1];
        g_dir_q_count--;
    }

    int8_t next_x = (int8_t)g_snake[0].x;
    int8_t next_y = (int8_t)g_snake[0].y;

    switch (g_cur_dir) {
        case DIR_UP:    next_y--; break;
        case DIR_DOWN:  next_y++; break;
        case DIR_LEFT:  next_x--; break;
        case DIR_RIGHT: next_x++; break;
        default: break;
    }

    /* Cek tabrak dinding -> Game Over */
    if ((next_x < 0) || (next_x >= (int8_t)DISPLAY_WIDTH) ||
        (next_y < 0) || (next_y >= (int8_t)DISPLAY_HEIGHT)) {
        g_state = STATE_GAME_OVER;
        g_state_enter_ms = now_ms;
        g_last_anim_phase = 0xFFU;
        return;
    }

    const uint8_t nx = (uint8_t)next_x;
    const uint8_t ny = (uint8_t)next_y;
    const uint8_t ate_food = ((nx == g_food.x) && (ny == g_food.y)) ? 1U : 0U;

    /* Cek tabrak badan sendiri (ekor boleh dimasuki jika tidak sedang tumbuh) */
    if (snake_occupies(nx, ny, (uint8_t)(ate_food == 0U)) != 0U) {
        g_state = STATE_GAME_OVER;
        g_state_enter_ms = now_ms;
        g_last_anim_phase = 0xFFU;
        return;
    }

    /* Geser segmen badan dari ekor ke depan */
    if (ate_food != 0U) {
        if (g_snake_len < MAX_CELLS) {
            for (uint8_t i = g_snake_len; i > 0U; i--) {
                g_snake[i] = g_snake[i - 1U];
            }
            g_snake_len++;
        }
        g_snake[0].x = nx;
        g_snake[0].y = ny;
        g_score++;

        /* Tingkatkan kecepatan bertahap */
        if (g_step_interval_ms > (SNAKE_SPEED_MIN_MS + SNAKE_SPEED_STEP_MS)) {
            g_step_interval_ms -= SNAKE_SPEED_STEP_MS;
        } else {
            g_step_interval_ms = SNAKE_SPEED_MIN_MS;
        }

        /* Cek kemenangan (seluruh 8x8 penuh) */
        if (g_snake_len >= MAX_CELLS) {
            g_state = STATE_WIN;
            g_state_enter_ms = now_ms;
            g_last_anim_phase = 0xFFU;
            return;
        }

        spawn_food();
        g_food_visible = 1U;
        g_last_blink_ms = now_ms;
    } else {
        for (uint8_t i = (uint8_t)(g_snake_len - 1U); i > 0U; i--) {
            g_snake[i] = g_snake[i - 1U];
        }
        g_snake[0].x = nx;
        g_snake[0].y = ny;
    }

    draw_playfield(g_food_visible);
    g_dirty = 1U;
}

void snake_init(void)
{
    prepare_ready_game(0U);
    max7219_render(g_fb);
    g_dirty = 0U;
}

void snake_update(uint8_t btn_events, uint32_t now_ms)
{
    if (btn_events != BTN_EVT_NONE) {
        rng_mix(now_ms ^ (uint32_t)btn_events);
    }

    switch (g_state) {
        case STATE_TITLE:
            /* Tampilkan ular asli + apel berkedip, mulai begitu tombol ditekan */
            if (btn_events != BTN_EVT_NONE) {
                start_game_with_buttons(btn_events, now_ms);
            } else if ((now_ms - g_last_blink_ms) >= FOOD_BLINK_MS) {
                g_last_blink_ms = now_ms;
                g_food_visible ^= 1U;
                draw_playfield(g_food_visible);
                g_dirty = 1U;
            }
            break;

        case STATE_PLAYING:
            handle_direction_buttons(btn_events);

            /* Kedipkan makanan agar mudah dibedakan dari tubuh ular */
            if ((now_ms - g_last_blink_ms) >= FOOD_BLINK_MS) {
                g_last_blink_ms = now_ms;
                g_food_visible ^= 1U;
                draw_playfield(g_food_visible);
                g_dirty = 1U;
            }

            if ((now_ms - g_last_step_ms) >= g_step_interval_ms) {
                g_last_step_ms = now_ms;
                step_snake(now_ms);
            }
            break;

        case STATE_GAME_OVER: {
            const uint32_t elapsed = now_ms - g_state_enter_ms;
            if ((elapsed >= GAMEOVER_LOCK_MS) && (btn_events != BTN_EVT_NONE)) {
                /* 1x tekan tombol langsung restart & mulai jalan */
                prepare_ready_game(now_ms);
                start_game_with_buttons(btn_events, now_ms);
                break;
            }

            /* Tahap 1: kedipkan posisi ular terakhir saat tabrakan (~1 detik) */
            const uint32_t flash_total = GAMEOVER_FLASH_MS * 6U;
            const uint32_t end_total   = flash_total + (GAMEOVER_SCORE_MS * 2U);
            uint8_t phase;

            if (elapsed >= end_total) {
                /* Otomatis ulang ke ular awal setelah tampil X dan skor */
                prepare_ready_game(now_ms);
                break;
            } else if (elapsed < flash_total) {
                phase = (uint8_t)((elapsed / GAMEOVER_FLASH_MS) & 1U);
                if (phase != g_last_anim_phase) {
                    g_last_anim_phase = phase;
                    if (phase == 0U) {
                        draw_playfield(1U);
                    } else {
                        fb_clear();
                    }
                    g_dirty = 1U;
                }
            } else {
                /* Tahap 2: tampilkan ikon 'X' lalu skor 2 digit */
                const uint32_t after = elapsed - flash_total;
                const uint8_t show_score = (uint8_t)((after / GAMEOVER_SCORE_MS) & 1U);
                phase = (uint8_t)(2U + show_score);
                if (phase != g_last_anim_phase) {
                    g_last_anim_phase = phase;
                    if (show_score == 0U) {
                        fb_load_icon(ICON_GAME_OVER);
                    } else {
                        fb_draw_score(g_score);
                    }
                    g_dirty = 1U;
                }
            }
            break;
        }

        case STATE_WIN: {
            const uint32_t elapsed = now_ms - g_state_enter_ms;
            if ((elapsed >= GAMEOVER_LOCK_MS) && (btn_events != BTN_EVT_NONE)) {
                prepare_ready_game(now_ms);
                start_game_with_buttons(btn_events, now_ms);
                break;
            }

            const uint8_t show_score = (uint8_t)((elapsed / GAMEOVER_SCORE_MS) & 1U);
            if (show_score != g_last_anim_phase) {
                g_last_anim_phase = show_score;
                if (show_score == 0U) {
                    fb_load_icon(ICON_WIN_SMILE);
                } else {
                    fb_draw_score(g_score);
                }
                g_dirty = 1U;
            }
            break;
        }

        default:
            prepare_ready_game(now_ms);
            break;
    }

    if (g_dirty != 0U) {
        max7219_render(g_fb);
        g_dirty = 0U;
    }
}
