// SKY STRIKE - Raspberry Pi Pico + Waveshare Pico-LCD-1.14 (ST7789, 240x135).
#include "pico/stdlib.h"
#include <stdio.h>
#include "hardware/spi.h"
#include "hardware/dma.h"
#include "game.h"
#include "audio.h"

// Waveshare Pico-LCD-1.14 pinout
#define LCD_SPI  spi1
#define PIN_DC   8
#define PIN_CS   9
#define PIN_CLK  10
#define PIN_MOSI 11
#define PIN_RST  12
#define PIN_BL   13
#define KEY_A     15
#define KEY_B     17
#define KEY_UP    2
#define KEY_DOWN  18
#define KEY_LEFT  16
#define KEY_RIGHT 20
#define KEY_CTRL  3

// Two framebuffers: the game draws into one while DMA sends the other to the panel.
static uint16_t fbs[2][SCR_W * SCR_H];
static uint16_t *fb = fbs[0];
static bool dma_busy;
static int dma_ch;

static void lcd_cmd(uint8_t c) {
    gpio_put(PIN_DC, 0);
    gpio_put(PIN_CS, 0);
    spi_write_blocking(LCD_SPI, &c, 1);
    gpio_put(PIN_CS, 1);
}
static void lcd_data(const uint8_t *d, size_t n) {
    gpio_put(PIN_DC, 1);
    gpio_put(PIN_CS, 0);
    spi_write_blocking(LCD_SPI, d, n);
    gpio_put(PIN_CS, 1);
}
#define CMD(c, ...) do { static const uint8_t d_[] = {__VA_ARGS__}; lcd_cmd(c); lcd_data(d_, sizeof d_); } while (0)

static void lcd_init(void) {
    spi_init(LCD_SPI, 62500 * 1000);
    gpio_set_function(PIN_CLK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);
    const uint pins[] = {PIN_DC, PIN_CS, PIN_RST, PIN_BL};
    for (unsigned i = 0; i < 4; i++) { gpio_init(pins[i]); gpio_set_dir(pins[i], GPIO_OUT); }
    gpio_put(PIN_CS, 1);
    gpio_put(PIN_BL, 0);

    gpio_put(PIN_RST, 1); sleep_ms(50);
    gpio_put(PIN_RST, 0); sleep_ms(50);
    gpio_put(PIN_RST, 1); sleep_ms(120);

    CMD(0x36, 0x70);                     // MADCTL: landscape, buttons on the right
    CMD(0x3A, 0x05);                     // 16-bit colour
    CMD(0xB2, 0x0C, 0x0C, 0x00, 0x33, 0x33);
    CMD(0xB7, 0x35);
    CMD(0xBB, 0x19);
    CMD(0xC0, 0x2C);
    CMD(0xC2, 0x01);
    CMD(0xC3, 0x12);
    CMD(0xC4, 0x20);
    CMD(0xC6, 0x0F);
    CMD(0xD0, 0xA4, 0xA1);
    CMD(0xE0, 0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23);
    CMD(0xE1, 0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23);
    lcd_cmd(0x21);                       // inversion on (this panel needs it)
    lcd_cmd(0x11); sleep_ms(120);        // sleep out
    lcd_cmd(0x29);                       // display on

    // full-screen window; panel RAM is offset by (40,53) in this orientation
    const uint16_t x0 = 40, x1 = 40 + SCR_W - 1, y0 = 53, y1 = 53 + SCR_H - 1;
    uint8_t ca[] = {x0 >> 8, x0 & 0xFF, x1 >> 8, x1 & 0xFF};
    uint8_t ra[] = {y0 >> 8, y0 & 0xFF, y1 >> 8, y1 & 0xFF};
    lcd_cmd(0x2A); lcd_data(ca, 4);
    lcd_cmd(0x2B); lcd_data(ra, 4);

    dma_ch = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(dma_ch);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_dreq(&c, spi_get_dreq(LCD_SPI, true));
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    dma_channel_configure(dma_ch, &c, &spi_get_hw(LCD_SPI)->dr, fbs[0], sizeof fbs[0], false);
}

static void lcd_wait(void) {             // let the transfer in flight finish
    if (!dma_busy) return;
    dma_channel_wait_for_finish_blocking(dma_ch);
    while (spi_is_busy(LCD_SPI)) tight_loop_contents();
    gpio_put(PIN_CS, 1);
    dma_busy = false;
}

// Send fb to the panel in the background and switch drawing to the other buffer.
static void lcd_push(void) {
    // panel wants big-endian RGB565 over an 8-bit bus
    for (int i = 0; i < SCR_W * SCR_H; i++) fb[i] = (uint16_t)((fb[i] >> 8) | (fb[i] << 8));
    lcd_wait();
    lcd_cmd(0x2C);                       // RAMWR (window set once at init)
    gpio_put(PIN_DC, 1);
    gpio_put(PIN_CS, 0);
    dma_channel_set_read_addr(dma_ch, fb, false);
    dma_channel_set_trans_count(dma_ch, sizeof fbs[0], true);
    dma_busy = true;
    fb = fb == fbs[0] ? fbs[1] : fbs[0];
}

static const uint KEYS[] = {KEY_A, KEY_B, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_CTRL};

static void keys_init(void) {
    for (unsigned i = 0; i < sizeof KEYS / sizeof KEYS[0]; i++) {
        gpio_init(KEYS[i]);
        gpio_set_dir(KEYS[i], GPIO_IN);
        gpio_pull_up(KEYS[i]);
    }
}
static inline bool down(uint pin) { return !gpio_get(pin); }

// ---------------------------------------------------------------- timing
// The games run at a fixed rate (game_tick_hz) whatever the drawing costs: each pass runs as
// many game ticks as the clock says are due (up to MAX_CATCHUP), then draws once.
// A slow frame costs a skipped picture, never slow motion.
#define TICK_US     (1000000u / (uint32_t)game_tick_hz())
#define MAX_CATCHUP 4

static input_t read_keys(void) {
    return (input_t){
        .up = down(KEY_UP), .down = down(KEY_DOWN), .left = down(KEY_LEFT), .right = down(KEY_RIGHT),
        .a = down(KEY_A), .b = down(KEY_B), .start = down(KEY_CTRL),
    };
}

// 'b' over USB serial: run every game for a while with scripted input and print how
// long its tick, its drawing and the LCD transfer take (all in microseconds)
static void benchmark(void) {
    printf("\nbenchmark: game, ticks, tick avg/max, draw avg/max, lcd avg  (us; budget %lu per tick)\n", (unsigned long)TICK_US);
    for (int g = 0; g < arcade_n_games; g++) {
        const arcade_game_t *gm = arcade_games[g];
        gm->init(12345);
        uint32_t st = 0, sm = 0, dt = 0, dm = 0, lt = 0;
        const int N = 600;
        uint32_t r = 1;
        input_t in = {0};
        for (int f = 0; f < N; f++) {
            r ^= r << 13; r ^= r >> 17; r ^= r << 5;
            if (f % 6 == 0) in = (input_t){.left = (r & 3) == 0, .right = (r & 3) == 1, .up = (r & 12) == 0,
                                           .down = (r & 12) == 4, .a = f < 20 ? (f & 2) : (r & 16) != 0};
            uint32_t t0 = time_us_32();
            gm->step(&in);
            uint32_t t1 = time_us_32();
            gm->render(fb);
            uint32_t t2 = time_us_32();
            lcd_push();
            uint32_t t3 = time_us_32();
            st += t1 - t0; if (t1 - t0 > sm) sm = t1 - t0;
            dt += t2 - t1; if (t2 - t1 > dm) dm = t2 - t1;
            lt += t3 - t2;
        }
        printf("%-20s %d  %5lu/%6lu  %6lu/%6lu  %5lu\n", gm->name, N, (unsigned long)(st / N), (unsigned long)sm,
               (unsigned long)(dt / N), (unsigned long)dm, (unsigned long)(lt / N));
    }
    printf("benchmark done\n");
    game_init(time_us_32() ^ 0xA5A5F00Du);
}

int main(void) {
    stdio_init_all();   // keeps the USB reset interface so picotool -f can reflash
    keys_init();
    lcd_init();
    audio_init();

    game_init(time_us_32() ^ 0xA5A5F00Du);
    game_render(fb);
    lcd_push();
    gpio_put(PIN_BL, 1);

    absolute_time_t next = get_absolute_time();
    uint32_t drawn = 0, ticks = 0, skipped = 0, t_report = time_us_32();
    for (;;) {
        int c = getchar_timeout_us(0);
        if (c == 'b') { music(NULL); benchmark(); next = get_absolute_time(); }
        int due = 0;
        while (absolute_time_diff_us(next, get_absolute_time()) >= 0 && due < MAX_CATCHUP) {
            input_t in = read_keys();
            game_step(&in);
            next = delayed_by_us(next, TICK_US);
            due++;
        }
        if (!due) { sleep_until(next); continue; }
        if (absolute_time_diff_us(next, get_absolute_time()) > 0) next = get_absolute_time();   // hopelessly behind: let it go
        ticks += due; skipped += due - 1; drawn++;
        game_render(fb);
        lcd_push();
        if (c == 's' || time_us_32() - t_report > 10000000u) {     // 's', or every 10 s: how it is keeping up
            printf("ticks %lu, frames drawn %lu, ticks without a picture %lu\n", (unsigned long)ticks, (unsigned long)drawn, (unsigned long)skipped);
            ticks = drawn = skipped = 0; t_report = time_us_32();
        }
    }
}
