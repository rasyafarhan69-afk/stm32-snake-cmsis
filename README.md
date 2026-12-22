# Snake Game STM32F411CEU6 (Pure CMSIS)

Proyek **Tugas Besar Mikroprosesor**: game Snake klasik pada modul LED dot matrix **MAX7219 8×8** menggunakan **STM32F411CEU6 (Black Pill)** dengan pemrograman register-level **CMSIS** (tanpa HAL/Arduino), dikompilasi menggunakan **VS Code + PlatformIO** dan di-upload via **ST-Link V2**.

## 1. Spesifikasi Hardware & Software

- **MCU**: STM32F411CEU6 (Black Pill), clock internal **HSI 16 MHz** + **SysTick 1 ms**
- **Display**: Modul LED dot matrix **MAX7219 8×8** (1 modul) via **SPI1** (16-bit, Mode 0, 1 MHz)
- **Input**: 4 buah push button (active LOW, **internal pull-up** — tidak perlu resistor eksternal)
- **Framework**: `cmsis` (register-level langsung ke `RCC`, `GPIOx`, `SPI1`, `SysTick`, `FLASH`)
- **IDE**: VS Code + extension **PlatformIO**
- **Programmer**: **ST-Link V2**

## 2. Wiring / Skematik Rangkaian

### A. Black Pill → MAX7219 8×8

| Pin Black Pill | Pin MAX7219 | Keterangan |
| :--- | :--- | :--- |
| `5V` | `VCC` | Catu daya modul MAX7219 |
| `G` (GND) | `GND` | Ground bersama (jalur biru `-` breadboard) |
| `A7` (`PA7`) | `DIN` | `SPI1_MOSI` (AF5) |
| `A5` (`PA5`) | `CLK` | `SPI1_SCK` (AF5) |
| `A4` (`PA4`) | `CS` | Chip Select (GPIO output, active LOW) |

### B. Black Pill → Push Button (S1–S4)

Setiap tombol menghubungkan pin GPIO ke jalur **GND (`-` breadboard)** saat ditekan:

| Tombol | Pin Black Pill | Fungsi |
| :--- | :--- | :--- |
| `S1` atas | `B12` (`PB12`) | Gerak **Atas** (`UP`) |
| `S2` bawah | `B13` (`PB13`) | Gerak **Bawah** (`DOWN`) |
| `S3` kiri | `B14` (`PB14`) | Gerak **Kiri** (`LEFT`) |
| `S4` kanan | `B15` (`PB15`) | Gerak **Kanan** (`RIGHT`) |

> **Catatan**: LED onboard Black Pill (`PC13`) otomatis berkedip setiap **500 ms** sebagai indikator *heartbeat* bahwa firmware berjalan normal.

### C. ST-Link V2 → Black Pill (Header SWD)

| Pin ST-Link V2 | Pin Black Pill (SWD) |
| :--- | :--- |
| `3.3V` | `3V3` *(opsional jika board tidak dicolok USB)* |
| `GND` | `GND` |
| `SWDIO` | `DIO` (`PA13`) |
| `SWCLK` | `CLK` (`PA14`) |

> Jangan memberi daya `3.3V` dari ST-Link bersamaan dengan `5V` dari sumber eksternal yang tidak sepaham. Paling aman: hubungkan `GND`, `SWDIO`, `SWCLK`, lalu beri daya Black Pill lewat kabel USB (agar jalur `5V` MAX7219 juga aktif dan stabil).

## 3. Cara Build & Upload di VS Code (PlatformIO)

1. Pastikan extension **PlatformIO IDE** sudah terpasang di VS Code.
2. Buka folder proyek ini di VS Code (`File` → `Open Folder...` → pilih `stm32-snake-cmsis`).
3. Tunggu PlatformIO mengunduh package `ststm32` dan `framework-cmsis` (pertama kali saja, butuh koneksi internet).
4. Sambungkan **ST-Link V2** ke Black Pill dan laptop.
5. Klik ikon **Build** (`✓`) di status bar bawah untuk memastikan compile sukses tanpa error.
6. Klik ikon **Upload** (`→`) untuk mem-flash program ke STM32F411CEU6 via ST-Link.

## 4. Fitur Permainan

- **Layar Judul**: Animasi ular mengelilingi layar saat pertama dinyalakan; tekan tombol mana saja untuk mulai.
- **Kontrol Responsif**: Debounce non-blocking **25 ms** + antrian arah (2 input) agar belokan cepat (misalnya *Atas* lalu *Kiri* saat bergerak ke *Kanan*) terasa halus dan tidak menyebabkan *self-hit* mendadak.
- **Makanan Berkedip**: Titik makanan berkedip setiap 180 ms agar mudah dibedakan dari tubuh ular.
- **Kecepatan Bertahap**: Mulai di **280 ms/langkah** dan makin cepat setiap makan hingga **110 ms/langkah**.
- **Game Over & Skor**: Saat menabrak dinding atau badan sendiri, layar berkedip, lalu menampilkan ikon **`X`** bergantian dengan **skor 2 digit** (font piksel 3×5). Tekan tombol mana saja untuk main lagi.
- **Win Screen**: Jika ular memenuhi seluruh 64 piksel (8×8), tampil ikon senyum bergantian dengan skor `61`.

## 5. Struktur File (Untuk Bahan Laporan Tubes)

```text
stm32-snake-cmsis/
├── platformio.ini          # Konfigurasi board blackpill_f411ce, cmsis, stlink
├── include/
│   ├── config.h            # Pemetaan pin, orientasi layar, & parameter game
│   ├── clock.h             # Deklarasi timer SysTick 1 ms
│   ├── max7219.h           # Deklarasi driver SPI1 + MAX7219
│   ├── buttons.h           # Deklarasi driver tombol + debounce
│   ├── font.h              # Bitmap font angka 3x5 dan ikon X / senyum
│   └── snake_game.h        # Deklarasi state machine Snake
└── src/
    ├── main.c              # Entry point, inisialisasi & superloop + LED PC13
    ├── clock.c             # Setup HSI 16 MHz & SysTick_Handler
    ├── max7219.c           # Driver SPI1 & MAX7219 murni register CMSIS
    ├── buttons.c           # Driver GPIOB pull-up internal + debounce
    └── snake_game.c        # Logika permainan, PRNG xorshift32, & renderer
```

## 6. Kalibrasi Arah & Troubleshooting

- **Arah ular terbalik atau miring 90°**:
  Buka `include/config.h` lalu ubah nilai `0U` menjadi `1U` pada:
  - `DISPLAY_FLIP_X` (mirror kiri ↔ kanan)
  - `DISPLAY_FLIP_Y` (mirror atas ↔ bawah)
  - `DISPLAY_SWAP_XY` (putar 90° / tukar sumbu X dan Y)
  Setelah diubah, tinggal **Upload** ulang tanpa mengubah kabel.
- **Layar MAX7219 gelap atau menampilkan pola acak**:
  - Pastikan semua kabel `GND` menyatu di jalur `-` breadboard.
  - Periksa urutan `DIN` (`PA7`), `CLK` (`PA5`), `CS` (`PA4`).
  - Pastikan daya `5V` cukup (colok USB Black Pill, jangan hanya mengandalkan daya kecil dari ST-Link).
  - *Catatan teknis*: datasheet MAX7219 asli mensyaratkan $V_{IH(\text{min})} = 3.5\,\text{V}$ saat disuplai `5V`, sedangkan GPIO STM32 adalah `3.3V`. Kebanyakan modul klon MAX7219 bekerja langsung tanpa masalah; jika modul Anda tetap tidak merespons, gunakan *logic level shifter* 3.3V → 5V pada jalur `DIN`, `CLK`, dan `CS`.
- **Upload ST-Link gagal (`No target connected` / `Error init mode`)**:
  - Coba tekan & tahan tombol **NRST** pada Black Pill, klik Upload, lalu lepas NRST.
  - Pastikan kabel `SWDIO` dan `SWCLK` tidak tertukar dan terpasang kencang.
  - Pada Windows, pastikan driver **ST-Link USB** sudah terpasang (biasanya otomatis lewat STM32CubeProgrammer / Zadig / STSW-LINK009).
