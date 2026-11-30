/* ABYSS graphics: one 240x240 RGB565 frame in RAM (pixels byte-swapped, as the panel takes them), drawn into
 * by the UI, sent to the ST7789 by rows that changed. The panel's SPI runs at 12 MHz: a full frame is ~77 ms, so
 * the UI only ever sends the bands it redrew, a chunk at a time, polling the keys between chunks. */
#define W 240u
#define H 240u
#define RGB(r, g, b) ((uint16_t)((((r) & 0xF8u) << 8) | (((g) & 0xFCu) << 3) | ((b) >> 3)))
#define SWAP16(c) ((uint16_t)(((c) >> 8) | ((c) << 8)))

static uint16_t fb[W * H] __attribute__((section(".pool"), aligned(4)));
static uint8_t lcd_small[8];
static uint8_t lcd_busy;

static void gfx_poll(void);      /* the UI: keys and MIDI while a band goes out */

static void lcd_sync(void)
{
    if (!lcd_busy)
        return;
    fm1_lcd_wait();
    fm1_lcd_deselect();
    lcd_busy = 0;
}
static void lcd_cmd(uint8_t c)
{
    lcd_sync();
    fm1_lcd_send_cmd(c);
    fm1_lcd_wait();
    fm1_lcd_deselect();
}
static void lcd_data(const void *p, uint32_t n)
{
    if (!n)
        return;
    lcd_sync();
    fm1_lcd_send_data(p, n);
    lcd_busy = 1;
}
static void lcd_window(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1)
{
    lcd_small[0] = 0; lcd_small[1] = (uint8_t)x0; lcd_small[2] = 0; lcd_small[3] = (uint8_t)x1;
    lcd_cmd(0x2A);
    lcd_data(lcd_small, 4);
    lcd_sync();
    lcd_small[4] = 0; lcd_small[5] = (uint8_t)y0; lcd_small[6] = 0; lcd_small[7] = (uint8_t)y1;
    lcd_cmd(0x2B);
    lcd_data(lcd_small + 4, 4);
    lcd_sync();
    lcd_cmd(0x2C);
}
static void lcd_spin(uint32_t n)
{
    for (volatile uint32_t i = 0; i < n; i++)
        ;
}
static void lcd_init(void)
{
    static const uint8_t seq[] = {0x01, 0, 0x00, 150, 0x11, 0, 0x00, 120, 0x3A, 1, 0x55, 0x36, 1, 0x00,
                                  0x21, 0, 0x13, 0};
    uint32_t r = 0;
    fm1_lcd_hw_init();
    lcd_spin(2000000u);
    while (r < sizeof seq) {
        if (seq[r] == 0x00) {                    /* wait ~ms */
            lcd_spin(seq[r + 1u] * 25000u);
            r += 2u;
            continue;
        }
        lcd_cmd(seq[r]);
        if (seq[r + 1u]) {
            lcd_small[0] = seq[r + 2u];
            lcd_data(lcd_small, 1);
            lcd_sync();
        }
        r += 2u + seq[r + 1u];
    }
    fm1_lcd_baud(4);                             /* 12 MHz, as Felucca */
}

/* send rows y0..y1-1 of the frame, 16 rows a transfer, the keys polled while each goes out */
static void gfx_flush_rows(uint32_t y0, uint32_t y1)
{
    if (y1 > H)
        y1 = H;
    if (y0 >= y1)
        return;
    lcd_window(0, y0, W - 1u, y1 - 1u);
    while (y0 < y1) {
        uint32_t n = y1 - y0 > 16u ? 16u : y1 - y0;
        lcd_data(&fb[y0 * W], n * W * 2u);
        gfx_poll();
        lcd_sync();
        y0 += n;
    }
}

/* ---------------------------------------------------------------- drawing --- */
static void gfx_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t i, j;
    uint16_t s = SWAP16(c);
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > (int32_t)W) w = (int32_t)W - x;
    if (y + h > (int32_t)H) h = (int32_t)H - y;
    for (j = 0; j < h; j++) {
        uint16_t *p = &fb[(uint32_t)(y + j) * W + (uint32_t)x];
        for (i = 0; i < w; i++)
            p[i] = s;
    }
}

static inline void gfx_blend(uint16_t *p, uint16_t c, uint32_t a)   /* a: 0..15 coverage of colour c */
{
    uint32_t d = SWAP16(*p), k = a * 17u;                            /* 0..255 */
    int32_t dr = (int32_t)(d >> 11), dg = (int32_t)((d >> 5) & 63u), db = (int32_t)(d & 31u);
    int32_t cr = (int32_t)(c >> 11), cg = (int32_t)((c >> 5) & 63u), cb = (int32_t)(c & 31u);
    dr += ((cr - dr) * (int32_t)k + 128) >> 8;
    dg += ((cg - dg) * (int32_t)k + 128) >> 8;
    db += ((cb - db) * (int32_t)k + 128) >> 8;
    *p = SWAP16((uint16_t)(dr << 11 | dg << 5 | db));
}

static const ab_glyph_t *gfx_glyph(const ab_font_t *f, char ch)
{
    uint32_t c = (uint8_t)ch;
    if (c < 32u || c > 126u)
        c = '?';
    return &f->g[c - 32u];
}

static int32_t gfx_text_w(const ab_font_t *f, const char *s)
{
    int32_t w = 0;
    while (*s)
        w += gfx_glyph(f, *s++)->adv;
    return w;
}

/* text with its ascent box's top-left at (x, y); returns the x after it */
static int32_t gfx_text(int32_t x, int32_t y, const ab_font_t *f, const char *s, uint16_t c)
{
    for (; *s; s++) {
        const ab_glyph_t *g = gfx_glyph(f, *s);
        const uint8_t *d = f->d + ((uint32_t)g->hi << 16 | g->off);
        uint32_t bw = (g->w + 1u) >> 1, i, j;
        for (j = 0; j < g->h; j++) {
            int32_t py = y + g->y + (int32_t)j;
            if (py < 0 || py >= (int32_t)H)
                continue;
            for (i = 0; i < g->w; i++) {
                int32_t px = x + g->x + (int32_t)i;
                uint32_t a = d[j * bw + (i >> 1)];
                a = i & 1u ? a & 15u : a >> 4;
                if (a && px >= 0 && px < (int32_t)W)
                    gfx_blend(&fb[(uint32_t)py * W + (uint32_t)px], c, a);
            }
        }
        x += g->adv;
    }
    return x;
}

/* a square brush of side t along a line: the waveform's stroke */
static void gfx_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t t, uint16_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int32_t sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy, e2, h = t / 2;
    for (;;) {
        gfx_fill(x0 - h, y0 - h, t, t, c);
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* ---------------------------------------------------------------- line art (v1.1: the neon screens) --- */
/* blended pixels, 1 px lines clipped to a rectangle, ellipses, trails (fade), glitch slices, scanlines */
static int32_t gfx_cx0, gfx_cy0, gfx_cx1 = (int32_t)W, gfx_cy1 = (int32_t)H;   /* the clip rectangle */
static void gfx_clip(int32_t x0, int32_t y0, int32_t x1, int32_t y1) { gfx_cx0 = x0; gfx_cy0 = y0; gfx_cx1 = x1; gfx_cy1 = y1; }
static void gfx_noclip(void) { gfx_clip(0, 0, (int32_t)W, (int32_t)H); }

static inline void gfx_pix(int32_t x, int32_t y, uint16_t c, uint32_t a)   /* a: 0..15 */
{
    if (x >= gfx_cx0 && x < gfx_cx1 && y >= gfx_cy0 && y < gfx_cy1 && a)
        gfx_blend(&fb[(uint32_t)y * W + (uint32_t)x], c, a > 15u ? 15u : a);
}

static void gfx_aline(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c, uint32_t a)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int32_t sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy, e2, n = 0;
    if (x0 < -600 || x0 > 840 || y0 < -600 || y0 > 840 || x1 < -600 || x1 > 840 || y1 < -600 || y1 > 840)
        return;
    for (;;) {
        gfx_pix(x0, y0, c, a);
        if ((x0 == x1 && y0 == y1) || ++n > 1500)
            break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* a neon line: a faint halo either side of a bright core */
static void gfx_glow(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c, uint32_t a)
{
    int32_t vert = (x1 > x0 ? x1 - x0 : x0 - x1) < (y1 > y0 ? y1 - y0 : y0 - y1);
    uint32_t h = a / 4u;
    if (vert) {
        gfx_aline(x0 - 1, y0, x1 - 1, y1, c, h);
        gfx_aline(x0 + 1, y0, x1 + 1, y1, c, h);
    } else {
        gfx_aline(x0, y0 - 1, x1, y1 - 1, c, h);
        gfx_aline(x0, y0 + 1, x1, y1 + 1, c, h);
    }
    gfx_aline(x0, y0, x1, y1, c, a);
}

/* an ellipse (rx, ry) around (cx, cy) in n segments (a power of two), rotated by rot (1024 = a turn) */
static void gfx_ellipse(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t n, uint32_t rot, uint16_t c, uint32_t a)
{
    uint32_t k, step = 1024u / n;
    int32_t px = 0, py = 0;
    for (k = 0; k <= n; k++) {
        uint32_t ph = (k * step + rot) & 1023u;
        int32_t x = cx + ((AB_SINE[(ph + 256u) & 1023u] * rx) >> 15), y = cy - ((AB_SINE[ph] * ry) >> 15);
        if (k)
            gfx_aline(px, py, x, y, c, a);
        px = x;
        py = y;
    }
}

/* rows y0..y1-1 (columns x0..x1-1) faded towards black, keeping k / 256: light trails */
static void gfx_fade(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t k)
{
    int32_t x, y;
    for (y = y0; y < y1; y++) {
        uint16_t *p = &fb[(uint32_t)y * W];
        for (x = x0; x < x1; x++) {
            uint32_t d = p[x];
            if (!d)
                continue;
            d = SWAP16(d);
            {
                uint32_t r = ((d >> 11) * k) >> 8, g = (((d >> 5) & 63u) * k) >> 8, b = ((d & 31u) * k) >> 8;
                p[x] = SWAP16((uint16_t)(r << 11 | g << 5 | b));
            }
        }
    }
}

/* a few rows shifted sideways: the glitch */
static void gfx_slice(int32_t y, int32_t h, int32_t dx)
{
    int32_t j, x;
    for (j = 0; j < h; j++) {
        uint16_t *p;
        if (y + j < 0 || y + j >= (int32_t)H)
            continue;
        p = &fb[(uint32_t)(y + j) * W];
        if (dx > 0)
            for (x = (int32_t)W - 1; x >= dx; x--)
                p[x] = p[x - dx];
        else if (dx < 0)
            for (x = 0; x < (int32_t)W + dx; x++)
                p[x] = p[x - dx];
    }
}

/* every third row of a rectangle a little darker: the screen's scanlines */
static void gfx_scan(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    int32_t x, y;
    for (y = y0 + (y0 % 3 ? 3 - y0 % 3 : 0); y < y1; y += 3) {
        uint16_t *p = &fb[(uint32_t)y * W];
        for (x = x0; x < x1; x++)
            if (p[x]) {
                uint32_t d = SWAP16(p[x]);
                p[x] = SWAP16((uint16_t)(((d >> 1) & 0x7BEFu) + ((d >> 2) & 0x39E7u)));
            }
    }
}
