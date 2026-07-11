#include <stdint.h>

#define UART0 ((volatile unsigned int *)0x09000000)
#define FRAMEBUFFER_BASE ((volatile uint32_t *)0x0000000040000000)
#define FRAMEBUFFER_WIDTH 1024
#define FRAMEBUFFER_HEIGHT 768
#define FRAMEBUFFER_BPP 4

#define COLOR_BG 0xFF0C1223
#define COLOR_PANEL 0xFF16233A
#define COLOR_PANEL_ALT 0xFF1C2E4D
#define COLOR_ACCENT 0xFF5BC8FF
#define COLOR_ACCENT_2 0xFF8CFFB3
#define COLOR_TEXT 0xFFFFFFFF
#define COLOR_MUTED 0xFF9BB3D1
#define COLOR_SUCCESS 0xFF49D88B

#define CONSOLE_AREA_X 330
#define CONSOLE_AREA_Y 470
#define CONSOLE_AREA_WIDTH 620
#define CONSOLE_AREA_HEIGHT 120
#define CONSOLE_LINE_COUNT 5
#define CONSOLE_LINE_LENGTH 44

static void uart_putc(char c)
{
    *UART0 = c;
}

static void uart_puts(const char *s)
{
    while (*s)
        uart_putc(*s++);
}

static void uart_put_hex32(uint32_t value)
{
    static const char hex[] = "0123456789ABCDEF";

    for (int shift = 28; shift >= 0; shift -= 4)
        uart_putc(hex[(value >> shift) & 0xF]);
}

static void *memset(void *dest, int value, unsigned long n)
{
    unsigned char *ptr = (unsigned char *)dest;

    while (n--)
        *ptr++ = (unsigned char)value;

    return dest;
}

static void *memcpy(void *dest, const void *src, unsigned long n)
{
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;

    while (n--)
        *d++ = *s++;

    return dest;
}

static void framebuffer_clear(uint32_t color)
{
    volatile uint32_t *fb = FRAMEBUFFER_BASE;

    for (unsigned int i = 0; i < FRAMEBUFFER_WIDTH * FRAMEBUFFER_HEIGHT; ++i)
        fb[i] = color;
}

static void framebuffer_draw_pixel(unsigned int x, unsigned int y, uint32_t color)
{
    volatile uint32_t *fb = FRAMEBUFFER_BASE;
    unsigned int offset = y * FRAMEBUFFER_WIDTH + x;

    if (x < FRAMEBUFFER_WIDTH && y < FRAMEBUFFER_HEIGHT)
        fb[offset] = color;
}

static void framebuffer_fill_rect(unsigned int x, unsigned int y, unsigned int width, unsigned int height, uint32_t color)
{
    if (x >= FRAMEBUFFER_WIDTH || y >= FRAMEBUFFER_HEIGHT)
        return;

    if (width == 0 || height == 0)
        return;

    unsigned int max_x = x + width;
    unsigned int max_y = y + height;

    if (max_x > FRAMEBUFFER_WIDTH)
        max_x = FRAMEBUFFER_WIDTH;
    if (max_y > FRAMEBUFFER_HEIGHT)
        max_y = FRAMEBUFFER_HEIGHT;

    for (unsigned int row = y; row < max_y; ++row)
    {
        volatile uint32_t *fb = FRAMEBUFFER_BASE + (row * FRAMEBUFFER_WIDTH);
        for (unsigned int col = x; col < max_x; ++col)
            fb[col] = color;
    }
}

static void framebuffer_draw_rect(unsigned int x, unsigned int y, unsigned int width, unsigned int height, uint32_t color)
{
    if (width == 0 || height == 0)
        return;

    framebuffer_fill_rect(x, y, width, 1, color);
    framebuffer_fill_rect(x, y + height - 1, width, 1, color);
    framebuffer_fill_rect(x, y, 1, height, color);
    framebuffer_fill_rect(x + width - 1, y, 1, height, color);
}

static void framebuffer_draw_bar(unsigned int x, unsigned int y, unsigned int width, unsigned int height, uint32_t color, unsigned int fill)
{
    framebuffer_fill_rect(x, y, width, height, COLOR_PANEL_ALT);
    if (fill > width)
        fill = width;
    framebuffer_fill_rect(x, y, fill, height, color);
}

static void framebuffer_draw_glyph(unsigned int x, unsigned int y, const uint8_t glyph[5], uint32_t fg, uint32_t bg)
{
    for (unsigned int row = 0; row < 7; ++row)
    {
        for (unsigned int col = 0; col < 5; ++col)
        {
            if ((glyph[col] >> row) & 0x1U)
                framebuffer_fill_rect(x + (col * 6), y + (row * 6), 5, 5, fg);
            else
                framebuffer_fill_rect(x + (col * 6), y + (row * 6), 5, 5, bg);
        }
    }
}

static void framebuffer_draw_char(unsigned int x, unsigned int y, char ch, uint32_t fg, uint32_t bg)
{
    static const uint8_t glyph_space[5] = {0x00, 0x00, 0x00, 0x00, 0x00};
    static const uint8_t glyph_a[5] = {0x7E, 0x11, 0x11, 0x11, 0x7E};
    static const uint8_t glyph_b[5] = {0x7F, 0x49, 0x49, 0x49, 0x36};
    static const uint8_t glyph_c[5] = {0x3E, 0x41, 0x41, 0x41, 0x22};
    static const uint8_t glyph_d[5] = {0x7F, 0x41, 0x41, 0x22, 0x1C};
    static const uint8_t glyph_e[5] = {0x7F, 0x49, 0x49, 0x49, 0x41};
    static const uint8_t glyph_f[5] = {0x7F, 0x09, 0x09, 0x09, 0x01};
    static const uint8_t glyph_g[5] = {0x3E, 0x41, 0x49, 0x49, 0x7A};
    static const uint8_t glyph_h[5] = {0x7F, 0x08, 0x08, 0x08, 0x7F};
    static const uint8_t glyph_i[5] = {0x00, 0x41, 0x7F, 0x41, 0x00};
    static const uint8_t glyph_j[5] = {0x20, 0x40, 0x41, 0x3F, 0x01};
    static const uint8_t glyph_k[5] = {0x7F, 0x08, 0x14, 0x22, 0x41};
    static const uint8_t glyph_l[5] = {0x7F, 0x40, 0x40, 0x40, 0x40};
    static const uint8_t glyph_m[5] = {0x7F, 0x03, 0x0E, 0x03, 0x7F};
    static const uint8_t glyph_n[5] = {0x7F, 0x01, 0x06, 0x38, 0x7F};
    static const uint8_t glyph_o[5] = {0x3E, 0x41, 0x41, 0x41, 0x3E};
    static const uint8_t glyph_p[5] = {0x7F, 0x09, 0x09, 0x09, 0x06};
    static const uint8_t glyph_q[5] = {0x3E, 0x41, 0x51, 0x21, 0x5E};
    static const uint8_t glyph_r[5] = {0x7F, 0x09, 0x19, 0x29, 0x46};
    static const uint8_t glyph_s[5] = {0x46, 0x49, 0x49, 0x49, 0x31};
    static const uint8_t glyph_t[5] = {0x01, 0x01, 0x7F, 0x01, 0x01};
    static const uint8_t glyph_u[5] = {0x3F, 0x40, 0x40, 0x40, 0x3F};
    static const uint8_t glyph_v[5] = {0x1F, 0x20, 0x40, 0x20, 0x1F};
    static const uint8_t glyph_w[5] = {0x7F, 0x20, 0x18, 0x20, 0x7F};
    static const uint8_t glyph_x[5] = {0x63, 0x14, 0x08, 0x14, 0x63};
    static const uint8_t glyph_y[5] = {0x03, 0x04, 0x78, 0x04, 0x03};
    static const uint8_t glyph_z[5] = {0x61, 0x51, 0x49, 0x45, 0x43};
    static const uint8_t glyph_0[5] = {0x3E, 0x51, 0x49, 0x45, 0x3E};
    static const uint8_t glyph_1[5] = {0x00, 0x42, 0x7F, 0x40, 0x00};
    static const uint8_t glyph_2[5] = {0x42, 0x61, 0x51, 0x49, 0x46};
    static const uint8_t glyph_3[5] = {0x21, 0x41, 0x45, 0x4B, 0x31};
    static const uint8_t glyph_4[5] = {0x18, 0x14, 0x12, 0x7F, 0x10};
    static const uint8_t glyph_5[5] = {0x27, 0x45, 0x45, 0x45, 0x39};
    static const uint8_t glyph_6[5] = {0x3C, 0x4A, 0x49, 0x49, 0x30};
    static const uint8_t glyph_7[5] = {0x01, 0x71, 0x09, 0x05, 0x03};
    static const uint8_t glyph_8[5] = {0x36, 0x49, 0x49, 0x49, 0x36};
    static const uint8_t glyph_9[5] = {0x06, 0x49, 0x49, 0x29, 0x1E};
    static const uint8_t glyph_minus[5] = {0x08, 0x08, 0x08, 0x08, 0x08};
    static const uint8_t glyph_dot[5] = {0x60, 0x60, 0x00, 0x00, 0x00};

    switch (ch)
    {
        case 'A': framebuffer_draw_glyph(x, y, glyph_a, fg, bg); break;
        case 'B': framebuffer_draw_glyph(x, y, glyph_b, fg, bg); break;
        case 'C': framebuffer_draw_glyph(x, y, glyph_c, fg, bg); break;
        case 'D': framebuffer_draw_glyph(x, y, glyph_d, fg, bg); break;
        case 'E': framebuffer_draw_glyph(x, y, glyph_e, fg, bg); break;
        case 'F': framebuffer_draw_glyph(x, y, glyph_f, fg, bg); break;
        case 'G': framebuffer_draw_glyph(x, y, glyph_g, fg, bg); break;
        case 'H': framebuffer_draw_glyph(x, y, glyph_h, fg, bg); break;
        case 'I': framebuffer_draw_glyph(x, y, glyph_i, fg, bg); break;
        case 'J': framebuffer_draw_glyph(x, y, glyph_j, fg, bg); break;
        case 'K': framebuffer_draw_glyph(x, y, glyph_k, fg, bg); break;
        case 'L': framebuffer_draw_glyph(x, y, glyph_l, fg, bg); break;
        case 'M': framebuffer_draw_glyph(x, y, glyph_m, fg, bg); break;
        case 'N': framebuffer_draw_glyph(x, y, glyph_n, fg, bg); break;
        case 'O': framebuffer_draw_glyph(x, y, glyph_o, fg, bg); break;
        case 'P': framebuffer_draw_glyph(x, y, glyph_p, fg, bg); break;
        case 'Q': framebuffer_draw_glyph(x, y, glyph_q, fg, bg); break;
        case 'R': framebuffer_draw_glyph(x, y, glyph_r, fg, bg); break;
        case 'S': framebuffer_draw_glyph(x, y, glyph_s, fg, bg); break;
        case 'T': framebuffer_draw_glyph(x, y, glyph_t, fg, bg); break;
        case 'U': framebuffer_draw_glyph(x, y, glyph_u, fg, bg); break;
        case 'V': framebuffer_draw_glyph(x, y, glyph_v, fg, bg); break;
        case 'W': framebuffer_draw_glyph(x, y, glyph_w, fg, bg); break;
        case 'X': framebuffer_draw_glyph(x, y, glyph_x, fg, bg); break;
        case 'Y': framebuffer_draw_glyph(x, y, glyph_y, fg, bg); break;
        case 'Z': framebuffer_draw_glyph(x, y, glyph_z, fg, bg); break;
        case 'a': framebuffer_draw_glyph(x, y, glyph_a, fg, bg); break;
        case 'b': framebuffer_draw_glyph(x, y, glyph_b, fg, bg); break;
        case 'c': framebuffer_draw_glyph(x, y, glyph_c, fg, bg); break;
        case 'd': framebuffer_draw_glyph(x, y, glyph_d, fg, bg); break;
        case 'e': framebuffer_draw_glyph(x, y, glyph_e, fg, bg); break;
        case 'f': framebuffer_draw_glyph(x, y, glyph_f, fg, bg); break;
        case 'g': framebuffer_draw_glyph(x, y, glyph_g, fg, bg); break;
        case 'h': framebuffer_draw_glyph(x, y, glyph_h, fg, bg); break;
        case 'i': framebuffer_draw_glyph(x, y, glyph_i, fg, bg); break;
        case 'j': framebuffer_draw_glyph(x, y, glyph_j, fg, bg); break;
        case 'k': framebuffer_draw_glyph(x, y, glyph_k, fg, bg); break;
        case 'l': framebuffer_draw_glyph(x, y, glyph_l, fg, bg); break;
        case 'm': framebuffer_draw_glyph(x, y, glyph_m, fg, bg); break;
        case 'n': framebuffer_draw_glyph(x, y, glyph_n, fg, bg); break;
        case 'o': framebuffer_draw_glyph(x, y, glyph_o, fg, bg); break;
        case 'p': framebuffer_draw_glyph(x, y, glyph_p, fg, bg); break;
        case 'q': framebuffer_draw_glyph(x, y, glyph_q, fg, bg); break;
        case 'r': framebuffer_draw_glyph(x, y, glyph_r, fg, bg); break;
        case 's': framebuffer_draw_glyph(x, y, glyph_s, fg, bg); break;
        case 't': framebuffer_draw_glyph(x, y, glyph_t, fg, bg); break;
        case 'u': framebuffer_draw_glyph(x, y, glyph_u, fg, bg); break;
        case 'v': framebuffer_draw_glyph(x, y, glyph_v, fg, bg); break;
        case 'w': framebuffer_draw_glyph(x, y, glyph_w, fg, bg); break;
        case 'x': framebuffer_draw_glyph(x, y, glyph_x, fg, bg); break;
        case 'y': framebuffer_draw_glyph(x, y, glyph_y, fg, bg); break;
        case 'z': framebuffer_draw_glyph(x, y, glyph_z, fg, bg); break;
        case '0': framebuffer_draw_glyph(x, y, glyph_0, fg, bg); break;
        case '1': framebuffer_draw_glyph(x, y, glyph_1, fg, bg); break;
        case '2': framebuffer_draw_glyph(x, y, glyph_2, fg, bg); break;
        case '3': framebuffer_draw_glyph(x, y, glyph_3, fg, bg); break;
        case '4': framebuffer_draw_glyph(x, y, glyph_4, fg, bg); break;
        case '5': framebuffer_draw_glyph(x, y, glyph_5, fg, bg); break;
        case '6': framebuffer_draw_glyph(x, y, glyph_6, fg, bg); break;
        case '7': framebuffer_draw_glyph(x, y, glyph_7, fg, bg); break;
        case '8': framebuffer_draw_glyph(x, y, glyph_8, fg, bg); break;
        case '9': framebuffer_draw_glyph(x, y, glyph_9, fg, bg); break;
        case '-': framebuffer_draw_glyph(x, y, glyph_minus, fg, bg); break;
        case '.': framebuffer_draw_glyph(x, y, glyph_dot, fg, bg); break;
        case ' ': framebuffer_draw_glyph(x, y, glyph_space, fg, bg); break;
        default: framebuffer_draw_glyph(x, y, glyph_space, fg, bg); break;
    }
}

static void framebuffer_draw_string(unsigned int x, unsigned int y, const char *text, uint32_t fg, uint32_t bg)
{
    unsigned int cursor_x = x;
    while (*text)
    {
        framebuffer_draw_char(cursor_x, y, *text, fg, bg);
        cursor_x += 30;
        ++text;
    }
}

static char framebuffer_console_lines[CONSOLE_LINE_COUNT][CONSOLE_LINE_LENGTH];

static void framebuffer_console_reset(void)
{
    for (unsigned int line = 0; line < CONSOLE_LINE_COUNT; ++line)
        framebuffer_console_lines[line][0] = '\0';
}

static void framebuffer_console_add(const char *text)
{
    unsigned int count = 0;
    while (text[count] && text[count] != '\n' && count < CONSOLE_LINE_LENGTH - 1)
        ++count;

    for (unsigned int line = CONSOLE_LINE_COUNT - 1; line > 0; --line)
        memcpy(framebuffer_console_lines[line], framebuffer_console_lines[line - 1], CONSOLE_LINE_LENGTH);

    for (unsigned int i = 0; i < count; ++i)
        framebuffer_console_lines[0][i] = text[i];
    framebuffer_console_lines[0][count] = '\0';
}

static void framebuffer_console_render(void)
{
    framebuffer_fill_rect(CONSOLE_AREA_X, CONSOLE_AREA_Y, CONSOLE_AREA_WIDTH, CONSOLE_AREA_HEIGHT, 0xFF0E1A2E);
    framebuffer_draw_rect(CONSOLE_AREA_X, CONSOLE_AREA_Y, CONSOLE_AREA_WIDTH, CONSOLE_AREA_HEIGHT, COLOR_ACCENT_2);

    unsigned int y = CONSOLE_AREA_Y + 20;
    for (unsigned int line = 0; line < CONSOLE_LINE_COUNT; ++line)
    {
        if (framebuffer_console_lines[line][0] != '\0')
        {
            framebuffer_draw_string(CONSOLE_AREA_X + 20, y, framebuffer_console_lines[line], COLOR_TEXT, 0xFF0E1A2E);
            y += 20;
        }
    }
}

static void framebuffer_draw_window(void)
{
    framebuffer_clear(COLOR_BG);

    framebuffer_fill_rect(40, 40, 944, 688, COLOR_PANEL);
    framebuffer_fill_rect(40, 40, 944, 68, COLOR_PANEL_ALT);
    framebuffer_draw_rect(40, 40, 944, 688, COLOR_ACCENT);

    framebuffer_fill_rect(75, 118, 210, 210, 0xFF0B1421);
    framebuffer_draw_rect(75, 118, 210, 210, COLOR_ACCENT_2);

    framebuffer_fill_rect(100, 145, 160, 24, COLOR_ACCENT);
    framebuffer_fill_rect(100, 184, 160, 24, COLOR_ACCENT_2);
    framebuffer_fill_rect(100, 223, 160, 24, COLOR_SUCCESS);

    framebuffer_fill_rect(330, 120, 620, 70, 0xFF10233E);
    framebuffer_draw_rect(330, 120, 620, 70, COLOR_ACCENT);
    framebuffer_fill_rect(360, 145, 16, 16, COLOR_ACCENT_2);
    framebuffer_fill_rect(390, 145, 280, 16, COLOR_TEXT);

    framebuffer_fill_rect(330, 216, 620, 200, 0xFF10233E);
    framebuffer_draw_rect(330, 216, 620, 200, COLOR_ACCENT);
    framebuffer_fill_rect(360, 245, 180, 14, COLOR_ACCENT);
    framebuffer_fill_rect(360, 280, 420, 12, COLOR_MUTED);
    framebuffer_fill_rect(360, 308, 330, 12, COLOR_MUTED);
    framebuffer_fill_rect(360, 336, 260, 12, COLOR_MUTED);

    framebuffer_draw_bar(360, 380, 280, 18, COLOR_ACCENT, 210);
    framebuffer_draw_bar(360, 410, 280, 18, COLOR_SUCCESS, 240);

    framebuffer_console_reset();
    framebuffer_console_add("MonOS Desktop");
    framebuffer_console_add("Framebuffer console ready");
    framebuffer_console_add("ARM64 graphics path");
    framebuffer_console_add("QEMU ramfb active");
    framebuffer_console_render();
}

void kernel_main(void)
{
    uint32_t memory_test[4];
    uint32_t source_value = 0xCAFEBABE;
    uint32_t copied_value = 0;

    memset(memory_test, 0xAA, sizeof(memory_test));
    memcpy(&copied_value, &source_value, sizeof(copied_value));

    framebuffer_draw_window();

    uart_puts("MonOS ARM64 booted\n");
    uart_puts("UART0 diagnostic: 0x");
    uart_put_hex32(0xDEADBEEF);
    uart_putc('\n');

    uart_puts("memset test: 0x");
    uart_put_hex32(memory_test[0]);
    uart_putc('\n');

    uart_puts("memcpy test: 0x");
    uart_put_hex32(copied_value);
    uart_putc('\n');

    while (1)
    {
        __asm__ volatile("wfe");
    }
}