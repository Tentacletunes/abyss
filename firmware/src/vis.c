/* ABYSS v1.1 screens: the neon art. Every page has a picture drawn live from the sound and the page's values
 * (left panel, or the whole body while a value is shown big), every preset a living scene of its own, and the
 * start an intro. Integer only; AB_SINE for the angles (1024 = a full turn). Each function draws into the
 * rectangle it is given, already cleared or faded, clipped to it. vis_a (0..16) scales every alpha: the art dims
 * behind a big value. */

typedef struct { int32_t x, y, w, h; } rect_t;

#define C_MAG RGB(0xFF, 0x2B, 0xD6)       /* magenta */
#define C_MAGD RGB(0x5A, 0x10, 0x52)
#define C_CYN RGB(0x22, 0xE8, 0xF2)       /* cyan */
#define C_CYND RGB(0x0A, 0x4A, 0x55)
#define C_VIO RGB(0x9B, 0x5C, 0xFF)       /* violet: depth */
#define C_WHT RGB(0xF2, 0xF0, 0xF8)

static uint32_t vis_a = 16;
#define VA(a) ((uint32_t)(a) * vis_a >> 4)

static inline int32_t sn(int32_t a) { return AB_SINE[a & 1023]; }          /* Q15 */
static inline int32_t cs(int32_t a) { return AB_SINE[(a + 256) & 1023]; }
static uint32_t vh(uint32_t x)
{
    x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
    return x;
}
static inline int32_t vclamp(int32_t x, int32_t lo, int32_t hi) { return x < lo ? lo : x > hi ? hi : x; }

static void vline(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c, uint32_t a) { gfx_aline(x0, y0, x1, y1, c, VA(a)); }
static void vglow(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c, uint32_t a) { gfx_glow(x0, y0, x1, y1, c, VA(a)); }
static void vpix(int32_t x, int32_t y, uint16_t c, uint32_t a) { gfx_pix(x, y, c, VA(a)); }

/* the output, n samples back (every other one), and a gain that fits the recent peak into +-1 (Q15) */
static int32_t scope_at(uint32_t back) { return ab_scope[(ab_scope_w - 1u - back) & (AB_SCOPE_N - 1u)]; }
static int32_t scope_gain(void)
{
    uint32_t k;
    int32_t pk = 2500;
    for (k = 0; k < 256u; k += 2u) {
        int32_t v = scope_at(k);
        if (v < 0) v = -v;
        if (v > pk) pk = v;
    }
    return (32767 << 8) / pk;                         /* Q8 */
}

/* an oscillator's shape at phase ph (0..1023), Q15 */
static int32_t wave_at(uint32_t w, uint32_t ph)
{
    ph &= 1023u;
    switch (w) {
    case W_SINE: return sn((int32_t)ph);
    case W_TRI: return ph < 512u ? (int32_t)ph * 128 - 32767 : 32767 - (int32_t)(ph - 512u) * 128;
    case W_SAW: return (int32_t)ph * 64 - 32767;
    default: return ph < 512u ? 26000 : -26000;
    }
}
static int32_t lfo_at(uint32_t w, uint32_t ph, uint32_t seed)       /* the LFO shapes, ph 0..1023 */
{
    ph &= 1023u;
    switch (w) {
    case LW_SINE: return sn((int32_t)ph);
    case LW_TRI: return ph < 512u ? (int32_t)ph * 128 - 32767 : 32767 - (int32_t)(ph - 512u) * 128;
    case LW_SQR: return ph < 512u ? 30000 : -30000;
    case LW_SAW: return 32767 - (int32_t)ph * 64;
    default: return (int32_t)(vh(seed + (ph >> 7)) >> 16) - 32768;
    }
}

/* the frame's cyan corner brackets and a few "+" marks: the instrument's panel look */
static void vis_frame(const rect_t *r, uint32_t a)
{
    int32_t x0 = r->x, y0 = r->y, x1 = r->x + r->w - 1, y1 = r->y + r->h - 1, L = 10;
    vline(x0, y0, x0 + L, y0, C_CYN, a); vline(x0, y0, x0, y0 + L, C_CYN, a);
    vline(x1 - L, y0, x1, y0, C_CYN, a); vline(x1, y0, x1, y0 + L, C_CYN, a);
    vline(x0, y1, x0 + L, y1, C_CYN, a); vline(x0, y1 - L, x0, y1, C_CYN, a);
    vline(x1 - L, y1, x1, y1, C_CYN, a); vline(x1, y1 - L, x1, y1, C_CYN, a);
}
static void vis_plus(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    vline(x - 3, y, x + 3, y, c, a);
    vline(x, y - 3, x, y + 3, c, a);
}
/* small glitch blocks in a corner, changing now and then */
static void vis_blocks(int32_t x, int32_t y, uint32_t seed, uint32_t t)
{
    uint32_t k, s = vh(seed + (t / 400u));
    for (k = 0; k < 6u; k++) {
        uint32_t h = vh(s + k);
        int32_t bx = x + (int32_t)(h % 22u), by = y + (int32_t)((h >> 8) % 10u), bw = 2 + (int32_t)((h >> 16) % 7u);
        if (vis_a >= 12u)
            gfx_fill(bx, by, bw, 2, (h >> 24) & 1u ? C_MAG : C_CYN);
    }
}

/* ---------------------------------------------------------------- page art --- */
/* OSC 1-3: wire mountains raised by the sound, a striped cyan sun, the oscillator's wave along the bottom */
static void art_mount(const rect_t *r, uint32_t t, int32_t lvl, int32_t wave)
{
    int32_t g = scope_gain(), sx = r->x + r->w * 62 / 100, sy = r->y + r->h * 30 / 100, sr = r->w / 4 + lvl / 40;
    int32_t layer, j, base = r->y + r->h * 78 / 100;
    for (j = -sr; j <= sr; j += 2) {                  /* the sun: stripes, thinning towards its foot */
        int32_t hw, yy = sy + j;
        int32_t q = sr * sr - j * j;
        if (q <= 0) continue;
        for (hw = 0; hw * hw < q; hw++)
            ;
        if (j > 0 && ((j / 2) % 3) == 0)
            continue;
        vline(sx - hw, yy, sx + hw, yy, C_CYN, j < 0 ? 11 : 7);
    }
    for (layer = 2; layer >= 0; layer--) {            /* three ranges: far (violet) .. near (white) */
        int32_t px = 0, py = 0, x, n = 18, amp = r->h * (22 + layer * 9) / 100;
        int32_t b = base - layer * r->h / 14;
        uint16_t c = layer == 0 ? C_WHT : layer == 1 ? C_VIO : C_MAGD;
        for (j = 0; j <= n; j++) {
            int32_t v = scope_at((uint32_t)(j * 9 + layer * 61)), y;
            v = vclamp((v * g) >> 8, -32767, 32767);
            v = (v < 0 ? -v : v) / 2 + (int32_t)(vh((uint32_t)(j * 7 + layer * 131)) >> 18);   /* a ridge + the sound */
            x = r->x + j * r->w / n;
            y = b - ((v * amp) >> 15) * (j % 2 ? 1 : 2) / 2;
            if (j) {
                int32_t xx;
                vglow(px, py, x, y, c, layer == 0 ? 15 : 10);
                for (xx = px; xx < x; xx += 3)        /* the wire under the ridge */
                    vline(xx, py + (y - py) * (xx - px) / (x - px), xx, base + 8, c, layer == 0 ? 3 : 2);
            }
            px = x;
            py = y;
        }
    }
    {                                                 /* the wave along the bottom */
        int32_t px = 0, py = 0, x, yb = r->y + r->h - 12;
        for (x = 0; x <= r->w; x += 2) {
            int32_t y = yb - ((wave_at((uint32_t)wave, (uint32_t)(x * 1024 / 22) + t / 4u) * 7) >> 15);
            if (x)
                vglow(r->x + px, py, r->x + x, y, C_CYN, 14);
            px = x;
            py = y;
        }
    }
}

/* NOISE: a sphere of static with the sound through its middle */
static void art_sphere(const rect_t *r, uint32_t t, int32_t lvl, uint32_t type, int32_t amount)
{
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h * 42 / 100, rad = (r->w < r->h ? r->w : r->h) * 38 / 100;
    int32_t g = scope_gain(), x, px = 0, py = 0, k;
    uint32_t n = 40u + (uint32_t)amount * 3u;
    gfx_ellipse(cx, cy, rad, rad, 64, 0, C_CYN, VA(13));
    gfx_ellipse(cx, cy, rad - 3, rad - 3, 64, 0, C_CYND, VA(10));
    gfx_ellipse(cx, cy, rad * 6 / 10, rad / 5, 32, t / 8u, C_VIO, VA(5));
    for (k = 0; k < (int32_t)n; k++) {                /* the dust inside */
        uint32_t h = vh((uint32_t)k * 2654435761u + (type == N_CRACKLE ? t / 300u : t / 60u));
        int32_t dx = (int32_t)(h % (uint32_t)(2 * rad)) - rad, dy = (int32_t)((h >> 12) % (uint32_t)(2 * rad)) - rad;
        if (dx * dx + dy * dy < rad * rad) {
            if (type == N_DIGI || type == N_METAL)
                gfx_fill(cx + dx, cy + dy, 2, 2, (h >> 28) & 1u ? C_MAG : C_WHT);
            else
                vpix(cx + dx, cy + dy, (h >> 28) & 1u ? C_MAG : C_WHT, 8 + (h >> 29));
        }
    }
    for (x = -rad + 2; x <= rad - 2; x += 2) {        /* the sound across */
        int32_t v = vclamp((scope_at((uint32_t)(x + rad) * 2u) * g) >> 8, -32767, 32767), y;
        int32_t lim = rad * rad - x * x, hh = 0;
        while (hh * hh < lim) hh++;
        y = cy - ((v * (hh - 2)) >> 15);
        if (x > -rad + 2)
            vglow(cx + px, py, cx + x, y, C_CYN, 15);
        px = x;
        py = y;
    }
    for (x = r->x; x < r->x + r->w; x += 2) {         /* a strip of grit below */
        uint32_t h = vh((uint32_t)x * 31u + t / 50u);
        int32_t y = r->y + r->h - 6 - (int32_t)(h % (uint32_t)(6 + lvl / 30));
        vpix(x, y, (h >> 20) & 1u ? C_MAG : C_WHT, 9);
    }
}

/* CROSS: the figure OSC 1 and OSC 2 draw against each other, turning in space */
static const uint16_t SEMI_Q8[12] = {256, 271, 287, 304, 323, 342, 362, 384, 406, 431, 456, 483};
static void art_liss(const rect_t *r, uint32_t t, int32_t lvl)
{
    int32_t st2 = ab.p[P_OSC2], o = 0, ratio, k, px = 0, py = 0, px2 = 0, py2 = 0;
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h / 2, ax = r->w * 42 / 100, ay = r->h * 30 / 100;
    int32_t fm = ab.p[P_FM] * 80, rot = (int32_t)(t / 6u), xm = ab.p[P_XMOD];
    while (st2 < 0) { st2 += 12; o--; }
    while (st2 >= 12) { st2 -= 12; o++; }
    ratio = SEMI_Q8[st2];
    ratio = o >= 0 ? ratio << (o > 3 ? 3 : o) : ratio >> (-o > 3 ? 3 : -o);   /* osc 2 / osc 1, Q8 */
    ax += lvl / 16;
    for (k = 0; k <= 256; k++) {
        int32_t a = k * 8, b = (a * ratio) >> 8;            /* two turns of OSC 1 */
        int32_t y0 = sn(b + ((sn(a * 3) * fm) >> 15)), x0 = sn(a + 256 + ((xm * sn(b)) >> 9));
        int32_t x = cx + ((((x0 * cs(rot)) >> 15) * ax) >> 15), y = cy + ((y0 * ay) >> 15);
        int32_t x2 = cx + ((((x0 * cs(rot + 300)) >> 15) * ax) >> 15), y2 = cy + ((y0 * ay) >> 15) + ((sn(a) * 6) >> 15);
        if (k) {
            vline(px2, py2, x2, y2, C_VIO, 6);
            vglow(px, py, x, y, C_MAG, 15);
        }
        px = x; py = y; px2 = x2; py2 = y2;
    }
}

/* FILTER: the filter's own curve over a floor; the sound's energy as spikes under it */
static void art_filter(const rect_t *r, uint32_t t, int32_t lvl)
{
    int32_t typ = ab.p[P_FTYPE], rs = (ab.p[P_RES] + 5) / 10, cut = ab.p[P_CUTOFF], x, px = 0, py = 0;
    int32_t base = r->y + r->h - 10, top = r->y + 14, hgt = base - top;
    const uint8_t *tab = &AB_FRESP[(typ * 11 + rs) * 97];
    for (x = 0; x < 6; x++)                            /* the floor */
        vline(r->x, base - x * x * 2, r->x + r->w, base - x * x * 2, C_CYND, 6);
    for (x = 0; x <= r->w; x++) {
        int32_t oct12 = (x * 10 * 12) / r->w - (cut * 120) / 127 + 48, v, y;   /* 10 octaves across */
        v = oct12 < 0 ? tab[0] : oct12 > 96 ? tab[96] : tab[oct12];
        y = base - v * hgt / 100;
        if (x && (x % 3) == 0) {                       /* the spikes */
            uint32_t h = vh((uint32_t)x * 977u + t / 70u);
            int32_t sp = (int32_t)(h % (uint32_t)(base - y + 1)) * (64 + lvl / 2) / 192;
            vline(r->x + x, base, r->x + x, base - sp, (h >> 30) ? C_MAG : C_CYN, 7);
        }
        if (x)
            vglow(r->x + px, py, r->x + x, y, C_MAG, 15);
        px = x;
        py = y;
    }
    {                                                  /* where the cutoff sits */
        int32_t cxp = r->x + cut * r->w / 127;
        vline(cxp, top - 6, cxp, base, C_CYN, 6);
    }
}

/* ENVELOPE: its shape, the voice riding it */
static void art_env(const rect_t *r, uint32_t t, int32_t lvl)
{
    int32_t a = ab.p[P_ATK], d = ab.p[P_DEC], s = ab.p[P_SUS], rl = ab.p[P_REL];
    int32_t tot = a + d + rl + 40, x0 = r->x + 4, w = r->w - 8, base = r->y + r->h - 14, top = r->y + 16;
    int32_t xa = x0 + a * w / tot, xd = xa + d * w / tot, xs = xd + 40 * w / tot, xr = x0 + w;
    int32_t ys = base - s * (base - top) / 100, xx;
    (void)t; (void)lvl;
    for (xx = x0; xx < xr; xx += 3) {                  /* the area under, as wire */
        int32_t y = xx < xa ? base - (xx - x0) * (base - top) / (xa - x0 + 1)
                  : xx < xd ? top + (xx - xa) * (ys - top) / (xd - xa + 1)
                  : xx < xs ? ys : ys + (xx - xs) * (base - ys) / (xr - xs + 1);
        vline(xx, base, xx, y, C_MAGD, 8);
    }
    vglow(x0, base, xa, top, C_MAG, 15);
    vglow(xa, top, xd, ys, C_MAG, 15);
    vglow(xd, ys, xs, ys, C_MAG, 15);
    vglow(xs, ys, xr, base, C_MAG, 15);
    {                                                  /* the voice started last: its level, a dot on the curve */
        ab_voice_t *v = &st.v[ab.vlead < AB_NV ? ab.vlead : 0];
        int32_t e = v->env >> 9, y = base - (e * (base - top) >> 15), x;
        x = v->stage == 1 ? x0 + (xa - x0) * e / 32767 : v->stage == 2 ? (xd + xs) / 2 : v->stage == 3 ? xs + (xr - xs) * (32767 - e) / 32767 : x0;
        if (v->stage) {
            gfx_ellipse(x, y, 4, 4, 16, 0, C_CYN, VA(15));
            vline(x, y, x, base, C_CYN, 6);
        }
    }
}

/* DRIVE: the drive's curve (in across, out up), a sine through it */
static int32_t drive_curve(int32_t v, int32_t typ, int32_t drv)
{
    int32_t g = AB_DRIVE_G[vclamp(drv, 0, 100)], y = (v * g) >> 8, sh = drv * 14 / 100;
    switch (typ) {
    case X_SOFT: return ab_softclip(y);
    case X_HARD: return vclamp(y, -32767, 32767);
    case X_FOLD: { int32_t u = (y + 32768) & 0x1FFFF; return u < 65536 ? u - 32768 : 98304 - u; }
    case X_FUZZ: return y > 0 ? ab_softclip(y) : (y < -22000 ? -22000 : y);
    case X_CRUSH: return (vclamp(v, -32767, 32767) >> sh) * (1 << sh);
    default: return (v / (2048 + drv * 60)) * (2048 + drv * 60);
    }
}
static void art_drive(const rect_t *r, uint32_t t, int32_t lvl)
{
    int32_t typ = ab.p[P_DTYPE], drv = ab.p[P_DRIVE], x, px = 0, py = 0;
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h * 40 / 100, ax = r->w / 2 - 6, ay = r->h * 30 / 100;
    (void)lvl;
    vline(r->x + 4, cy, r->x + r->w - 4, cy, C_CYND, 9);
    vline(cx, cy - ay - 4, cx, cy + ay + 4, C_CYND, 9);
    for (x = -ax; x <= ax; x++) {
        int32_t v = x * 32767 / ax, y = cy - ((vclamp(drive_curve(v, typ, drv), -40000, 40000) * ay) >> 15);
        if (x > -ax)
            vglow(cx + px, py, cx + x, y, C_MAG, 15);
        px = x;
        py = y;
    }
    {                                                  /* a sine in, what comes out */
        int32_t yb = r->y + r->h - 22;
        px = 0; py = 0;
        for (x = 0; x <= r->w - 8; x += 2) {
            int32_t s = sn(x * 1024 / 40 + (int32_t)(t / 3u)), y = yb - ((vclamp(drive_curve(s, typ, drv), -40000, 40000) * 12) >> 15);
            if (x)
                vglow(r->x + 4 + px, py, r->x + 4 + x, y, C_CYN, 13);
            px = x;
            py = y;
        }
    }
}

/* DELAY 1 / 2: a tunnel of echoes, as deep as the feedback, as long as the time, leaning to the pan */
static void art_tunnel(const rect_t *r, uint32_t t, int32_t lvl, int32_t time, int32_t fb, int32_t pan, uint16_t c)
{
    int32_t n = 3 + fb / 12, k, cx = r->x + r->w / 2 + pan * r->w / 400, cy = r->y + r->h / 2;
    uint32_t ph = (t * (uint32_t)(140 - time)) / 64u;
    for (k = 0; k < n; k++) {
        int32_t z = ((k * 256 + (int32_t)(ph % 256u)) * 100) / (n * 256);   /* 0 (far) .. 100 (near) */
        int32_t w = r->w * (8 + z * z / 110) / 100, h = r->h * (8 + z * z / 110) / 100, a = 3 + z / 9;
        int32_t x0 = cx - w / 2 + ((r->x + r->w / 2 - cx) * z) / 100, y0 = cy - h / 2;
        if (w > r->w || h > r->h)
            continue;
        vline(x0, y0, x0 + w, y0, c, (uint32_t)a);
        vline(x0, y0 + h, x0 + w, y0 + h, c, (uint32_t)a);
        vline(x0, y0, x0, y0 + h, c, (uint32_t)a);
        vline(x0 + w, y0, x0 + w, y0 + h, c, (uint32_t)a);
    }
    vline(r->x, r->y, cx, cy, C_CYND, 5); vline(r->x + r->w, r->y, cx, cy, C_CYND, 5);
    vline(r->x, r->y + r->h, cx, cy, C_CYND, 5); vline(r->x + r->w, r->y + r->h, cx, cy, C_CYND, 5);
    gfx_ellipse(cx, cy, 2 + lvl / 40, 2 + lvl / 40, 16, 0, C_WHT, VA(15));
}

/* REVERB: rings spreading over a floor; FREEZE holds them and grows a crystal; SHIMMER sparks rise */
static void art_rings(const rect_t *r, uint32_t t, int32_t lvl, int32_t size, int32_t shim, uint16_t c1, uint16_t c2)
{
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h * 55 / 100, k, frz = size >= 100;
    uint32_t sp = frz ? 0u : t * (uint32_t)(110 - size) / 40u;
    for (k = 0; k < 7; k++) {
        int32_t z = (int32_t)((uint32_t)(k * 150) + sp) % 1050, rx = 4 + z * r->w / 2 / 1050, ry = rx * 35 / 100;
        int32_t a = 15 - z / 80;
        if (a > 0)
            gfx_ellipse(cx, cy, rx, ry, 48, 0, k & 1 ? c2 : c1, VA(a));
    }
    if (frz) {                                         /* the crystal */
        for (k = 0; k < 6; k++) {
            int32_t a = k * 171, l = r->h / 3;
            vglow(cx, cy - l / 2, cx + ((cs(a) * l / 2) >> 15), cy - l / 2 + ((sn(a) * l / 2) >> 15), C_CYN, 14);
        }
    }
    for (k = 0; k < shim / 6; k++) {                   /* shimmer */
        uint32_t h = vh((uint32_t)k * 7919u);
        int32_t x = r->x + (int32_t)(h % (uint32_t)r->w), y = r->y + r->h - (int32_t)((t / 8u + (h >> 10)) % (uint32_t)r->h);
        vpix(x, y, C_WHT, 12);
        vpix(x, y + 1, C_MAG, 6);
    }
    gfx_ellipse(cx, cy, 3 + lvl / 32, 1 + lvl / 90, 16, 0, C_WHT, VA(14));
}

/* LFO 1 / 2, RANDOM: ribbons flowing with the shape, the phase as a bright dot */
static void art_ribbons(const rect_t *r, uint32_t t, uint32_t wave, uint32_t ph, int32_t depth, uint32_t seed)
{
    int32_t k, x, amp = r->h / 10 + depth * r->h / 400;
    for (k = 0; k < 5; k++) {
        int32_t yb = r->y + r->h * (16 + k * 15) / 100, px = 0, py = 0;
        uint16_t c = k & 1 ? C_CYN : C_MAG;
        for (x = 0; x <= r->w; x += 3) {
            int32_t y = yb + ((lfo_at(wave, (uint32_t)(x * 1024 / r->w) + (ph >> 22) + (uint32_t)k * 90u, seed) * amp) >> 15)
                        + ((sn(x * 9 + (int32_t)(t / 9u) + k * 200) * 3) >> 15);
            if (x)
                vglow(r->x + px, py, r->x + x, y, c, k == 2 ? 15 : 9);
            px = x;
            py = y;
        }
    }
    {
        int32_t x0 = r->x + (int32_t)((ph >> 22) * (uint32_t)r->w / 1024u), y0 = r->y + r->h * 46 / 100
                     + ((lfo_at(wave, (ph >> 22) + 180u, seed) * amp) >> 15);
        gfx_ellipse(x0, y0, 4, 4, 16, 0, C_WHT, VA(15));
    }
}

/* VOICE: four lanes, a voice's light as tall as its envelope */
static void art_voices(const rect_t *r, uint32_t t, int32_t lvl)
{
    int32_t nv = ab.p[P_VOICES] < 1 ? 1 : ab.p[P_VOICES], k, lw = r->w / 4;
    (void)t; (void)lvl;
    for (k = 0; k < (int32_t)AB_NV; k++) {
        int32_t x = r->x + k * lw + lw / 2, e = st.v[k].env >> 9, hgt = e * (r->h - 30) >> 15, j;
        uint16_t c = k < nv ? (k & 1 ? C_CYN : C_MAG) : C_CYND;
        vline(x, r->y + 8, x, r->y + r->h - 10, C_CYND, 6);
        for (j = 0; j < hgt; j += 2)
            vline(x - lw / 3, r->y + r->h - 12 - j, x + lw / 3, r->y + r->h - 12 - j, c, 4 + (uint32_t)j * 10u / (uint32_t)(hgt + 1));
        if (k < nv)
            gfx_ellipse(x, r->y + r->h - 12 - hgt, lw / 3, 2, 16, 0, C_WHT, VA(14));
    }
}

/* OUTPUT: the sound against itself a moment later, turned 45 degrees: a goniometer, as wide as WIDTH */
static void art_gonio(const rect_t *r, uint32_t t, int32_t lvl)
{
    int32_t g = scope_gain(), k, cx = r->x + r->w / 2, cy = r->y + r->h / 2, sc = r->h * 40 / 100, wd = ab.p[P_WIDTH];
    (void)t; (void)lvl;
    vline(cx, r->y + 6, cx, r->y + r->h - 6, C_CYND, 7);
    vline(r->x + 6, cy, r->x + r->w - 6, cy, C_CYND, 7);
    for (k = 0; k < 220; k++) {
        int32_t a = vclamp((scope_at((uint32_t)k) * g) >> 8, -32767, 32767), b = vclamp((scope_at((uint32_t)k + 9u) * g) >> 8, -32767, 32767);
        int32_t m = (a + b) >> 1, s = ((a - b) >> 1) * (wd + 10) / 40;
        vpix(cx + ((s * sc) >> 15), cy - ((m * sc) >> 15), k & 1 ? C_MAG : C_CYN, 13);
    }
}

/* MIDI: a DIN socket, its pins lit by what comes in */
static void art_midi(const rect_t *r, uint32_t t, int32_t act)
{
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h * 45 / 100, rad = r->w * 36 / 100, k;
    (void)t;
    gfx_ellipse(cx, cy, rad, rad, 48, 0, C_CYN, VA(14));
    gfx_ellipse(cx, cy, rad - 4, rad - 4, 48, 0, C_CYND, VA(10));
    for (k = 0; k < 5; k++) {
        int32_t a = 512 + 64 + k * 96, x = cx + ((cs(a) * rad * 6 / 10) >> 15), y = cy - ((sn(a) * rad * 6 / 10) >> 15);
        uint32_t lit = act > k * 10;
        gfx_ellipse(x, y, 3, 3, 16, 0, lit ? C_MAG : C_WHT, VA(lit ? 15 : 7));
        if (lit)
            gfx_ellipse(x, y, 5, 5, 16, 0, C_MAG, VA(6));
    }
    vline(cx - 5, cy + rad - 3, cx + 5, cy + rad - 3, C_CYN, 12);
}

/* FX CHAIN: the three in their order, a pulse running through */
static void art_chain(const rect_t *r, uint32_t t)
{
    static const char *const N[3] = {"DRIVE", "DELAYS", "REVERB"};
    int32_t k, ord = vclamp(ab.p[P_FXORDER], 0, 5), bh = r->h / 5, gap = (r->h - 3 * bh) / 4;
    for (k = 0; k < 3; k++) {
        int32_t y = r->y + gap + k * (bh + gap), x0 = r->x + 8, x1 = r->x + r->w - 8;
        uint16_t c = k == 1 ? C_CYN : C_MAG;
        vline(x0, y, x1, y, c, 14); vline(x0, y + bh, x1, y + bh, c, 14);
        vline(x0, y, x0, y + bh, c, 14); vline(x1, y, x1, y + bh, c, 14);
        if (vis_a >= 12u)
            gfx_text(r->x + (r->w - gfx_text_w(&F_LABEL, N[AB_FXORD[ord][k]])) / 2, y + (bh - 14) / 2, &F_LABEL, N[AB_FXORD[ord][k]], C_WHT);
        if (k < 2) {
            int32_t ax = r->x + r->w / 2;
            vline(ax, y + bh + 2, ax, y + bh + gap - 2, C_CYND, 12);
            vline(ax - 3, y + bh + gap - 5, ax, y + bh + gap - 2, C_CYND, 12);
            vline(ax + 3, y + bh + gap - 5, ax, y + bh + gap - 2, C_CYND, 12);
        }
    }
    {
        int32_t y = r->y + (int32_t)((t / 4u) % (uint32_t)r->h);
        gfx_ellipse(r->x + r->w / 2, y, 3, 3, 16, 0, C_WHT, VA(15));
    }
}

static void sc_wall(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2);
/* TEXTURE: FEEDBACK - the tones that ring now, as lines across at their pitch (brighter = louder), over the bed's
 * static; SHRED - the torn wall */
static void art_texture(const rect_t *r, uint32_t t, int32_t lvl)
{
    int32_t k, on = ab.p[P_TXLVL] > 0;
    if (ab.p[P_TXTYPE] == TX_HOWL) {                     /* one piercing line, as thick as it is loud */
        int32_t a = on ? tx.hw_a : 12000, p = on && tx.hw_p ? tx.hw_p / 64 : 88, y, j, th = 1 + a / 6000;
        y = r->y + r->h - 10 - (vclamp(p, 60, 108) - 60) * (r->h - 20) / 48;
        for (j = 0; j < r->w; j += 4) {
            int32_t dy = (sn(j * 23 + (int32_t)(t / 2u)) * th) >> 15;
            vglow(r->x + j, y + dy, r->x + j + 4, y - dy, C_WHT, 6u + (uint32_t)(a >> 12));
            vline(r->x + j, y + dy + th, r->x + j + 4, y - dy + th, C_MAG, 10);
        }
        for (k = 0; k < 3; k++)                            /* rings from the speaker */
            gfx_ellipse(r->x + r->w / 2, y, 8 + (int32_t)((t / 6u + (uint32_t)k * 20u) % 60u), 4 + (int32_t)((t / 12u + (uint32_t)k * 10u) % 30u),
                        32, 0, C_CYN, VA(5));
        return;
    }
    if (ab.p[P_TXTYPE] == TX_HUM) {                      /* the hum's own wave, spiky with TONE; shaking when touched */
        int32_t cy = r->y + r->h / 2, amp = r->h / 4, px = 0, py = cy, x, sh = on && tx.hm_touch ? 6 : 0;
        for (x = 0; x <= r->w; x += 2) {
            int32_t ph = x * 1024 * 3 / r->w, s1 = sn(ph), q = (s1 * s1) >> 15, y;
            q = (q * q) >> 15;
            q = (q * q) >> 15;
            y = cy - ((((s1 * (100 - ab.p[P_TXTONE])) / 100) + ((q - 8900) * ab.p[P_TXTONE] / 50)) * amp >> 15);
            if (sh)
                y += (int32_t)(vh((uint32_t)x + t) % (uint32_t)(2 * sh + 1)) - sh;
            if (x)
                vglow(r->x + px, py, r->x + x, y, C_MAG, 14);
            px = x;
            py = y;
        }
        vline(r->x + 4, cy, r->x + r->w - 4, cy, C_CYND, 8);
        return;
    }
    if (ab.p[P_TXTYPE] == TX_CABLE) {                    /* a wire; it breaks and sparks when the cable acts up */
        int32_t cy = r->y + r->h / 2, x, bad = on && tx.cb_left, gap = r->x + r->w / 2 + (int32_t)(vh(t / 300u) % 30u) - 15;
        for (x = r->x + 4; x < r->x + r->w - 4; x += 4) {
            int32_t dy = (sn((x - r->x) * 6) * 6) >> 15;
            if (bad && x > gap - 8 && x < gap + 8)
                continue;
            vglow(x, cy + dy, x + 4, cy + ((sn((x + 4 - r->x) * 6) * 6) >> 15), C_CYN, 13);
        }
        for (k = 0; k < (bad ? 14 : 2); k++) {             /* sparks */
            uint32_t h = vh((uint32_t)k * 31u + t / 30u);
            int32_t a = (int32_t)(h & 1023u), l = 4 + (int32_t)((h >> 10) % 14u);
            vline(gap, cy, gap + ((cs(a) * l) >> 15), cy - ((sn(a) * l) >> 15), (h >> 30) ? C_WHT : C_MAG, 14);
        }
        return;
    }
    if (ab.p[P_TXTYPE] == TX_STATIC) {                   /* snow, and the dial's needle where the whistle is */
        int32_t x;
        for (k = 0; k < 160 + (on ? lvl : 0); k++) {
            uint32_t h = vh((uint32_t)k * 2654435761u + t / 25u);
            vpix(r->x + (int32_t)(h % (uint32_t)r->w), r->y + (int32_t)((h >> 9) % (uint32_t)r->h), (h >> 29) ? C_WHT : C_CYN, 6 + (h >> 28));
        }
        for (x = r->x + 6; x < r->x + r->w - 6; x += 6)    /* the dial */
            vline(x, r->y + r->h - 14, x, r->y + r->h - ((x / 6) % 5 ? 10 : 6), C_CYND, 12);
        x = r->x + 6 + (vclamp(on && tx.sx_p ? tx.sx_p / 64 : 78, 60, 100) - 60) * (r->w - 12) / 40;
        vglow(x, r->y + 8, x, r->y + r->h - 6, C_MAG, 15);
        return;
    }
    if (ab.p[P_TXTYPE] == TX_SCRAPE) {                   /* a steel plate; the stroke a streak of sparks across it */
        int32_t pr = on ? tx.sc_pr : 0, x0 = r->x + 8, y0 = r->y + r->h / 2, j;
        for (j = 0; j < 7; j++)                            /* the plate's grain */
            vline(r->x + 4, r->y + 14 + j * (r->h - 28) / 6, r->x + r->w - 4, r->y + 10 + j * (r->h - 28) / 6, C_CYND, 9);
        if (pr > 2000) {
            int32_t len = (int32_t)((tx.sc_len - tx.sc_stroke) * (uint32_t)(r->w - 16) / (tx.sc_len + 1u));
            vglow(x0, y0, x0 + len, y0 - len / 5, tx.sc_sq ? C_WHT : C_MAG, 15);
            for (k = 0; k < pr / 2500; k++) {
                uint32_t h = vh((uint32_t)k * 53u + t / 20u);
                int32_t a = 300 + (int32_t)(h % 420u), l = 6 + (int32_t)((h >> 10) % 22u), sx = x0 + len, sy = y0 - len / 5;
                vline(sx, sy, sx + ((cs(a) * l) >> 15), sy - ((sn(a) * l) >> 15), (h >> 30) ? C_WHT : C_MAG, 13);
            }
        }
        return;
    }
    if (ab.p[P_TXTYPE] == TX_MOTOR) {                    /* a grinding disc, turning as fast as the motor */
        int32_t cx = r->x + r->w / 2, cy = r->y + r->h * 45 / 100, rad = r->w * 38 / 100, j;
        int32_t sp = on ? tx.mo_amp >> 10 : 2, a0 = (int32_t)(t * (uint32_t)sp / 8u);
        gfx_ellipse(cx, cy, rad, rad, 48, 0, C_CYN, VA(13));
        gfx_ellipse(cx, cy, rad / 5, rad / 5, 16, 0, C_MAG, VA(14));
        for (j = 0; j < 6; j++) {
            int32_t a = a0 + j * 171;
            vline(cx + ((cs(a) * rad / 5) >> 15), cy - ((sn(a) * rad / 5) >> 15), cx + ((cs(a) * (rad - 2)) >> 15),
                  cy - ((sn(a) * (rad - 2)) >> 15), j & 1 ? C_MAG : C_CYN, 11);
        }
        if (on && tx.mo_load > 6000)                       /* grinding: sparks off the bottom */
            for (k = 0; k < tx.mo_load / 2500; k++) {
                uint32_t h = vh((uint32_t)k * 71u + t / 25u);
                int32_t a = 560 + (int32_t)(h % 300u), l = 8 + (int32_t)((h >> 10) % 30u);
                vline(cx, cy + rad, cx + ((cs(a) * l) >> 15), cy + rad - ((sn(a) * l) >> 15), (h >> 30) ? C_WHT : C_MAG, 14);
            }
        return;
    }
    if (ab.p[P_TXTYPE] == TX_SHRED) {
        sc_wall(r, t, on ? lvl : 0, C_MAG, C_CYN);
        for (k = 0; k < 4; k++) {                          /* the cuts */
            uint32_t h = vh((uint32_t)k * 131u + t / (on ? 70u : 400u));
            int32_t x = r->x + (int32_t)(h % (uint32_t)r->w);
            vline(x, r->y + 4, x, r->y + r->h - 4, (h >> 20) & 1u ? C_WHT : C_CYN, 13);
        }
        return;
    }
    for (k = 0; k < 90 + (on ? lvl / 2 : 0); k++) {       /* the bed */
        uint32_t h = vh((uint32_t)k * 2246822519u + t / 60u);
        vpix(r->x + (int32_t)(h % (uint32_t)r->w), r->y + (int32_t)((h >> 9) % (uint32_t)r->h), (h >> 30) ? C_VIO : C_CYND, 10);
    }
    for (k = 0; k < (int32_t)TX_NT; k++) {
        int32_t a = on ? tx.amp[k] : (k == 0 ? 9000 : 0), p = (on ? tx.pb[k] : 40 * 64) / 64, y, j;
        uint32_t al;
        if (a < 600)
            continue;
        y = r->y + r->h - 10 - (vclamp(p, 24, 96) - 24) * (r->h - 20) / 72;
        al = 5u + (uint32_t)(a >> 11);
        for (j = 0; j < r->w; j += 6) {                    /* a line that shivers */
            int32_t dy = (int32_t)(vh((uint32_t)(j + k * 7) + t / 40u) % 3u) - 1;
            vglow(r->x + j, y + dy, r->x + j + 6, y - dy, k == 1 ? C_CYN : k == 2 ? C_WHT : C_MAG, al > 15u ? 15u : al);
        }
    }
}

/* MIX: four faders - OSC, NOISE, TEXTURE, LOOP; LOOP glows with what goes round */
static void art_mix(const rect_t *r, uint32_t t, int32_t lvl)
{
    static const uint8_t P[4] = {P_OSCLVL, P_NOISE, P_TXLVL, P_LOOP};
    int32_t k, lw = r->w / 4, top = r->y + 10, bot = r->y + r->h - 12;
    (void)lvl;
    for (k = 0; k < 4; k++) {
        int32_t x = r->x + k * lw + lw / 2, v = ab.p[P[k]], hgt = v * (bot - top) / 100, j;
        uint16_t c = k == 3 ? C_MAG : (k & 1) ? C_CYN : C_MAG;
        vline(x, top, x, bot, C_CYND, 8);
        for (j = 0; j < hgt; j += 3)
            vline(x - lw / 3, bot - j, x + lw / 3, bot - j, c, 4u + (uint32_t)(j * 9 / (bot - top + 1)));
        gfx_fill(x - lw / 3 - 1, bot - hgt - 1, 2 * (lw / 3) + 3, 3, C_WHT);   /* the cap */
        if (k == 3 && v) {                                 /* LOOP: rings going round */
            int32_t e = lo.env >> 9, ph = (int32_t)(t / 3u) & 1023;
            gfx_ellipse(x, bot - hgt / 2, 6 + e / 4, 4 + e / 8, 24, ph, C_MAG, VA(8u + (uint32_t)(e > 56 ? 7 : e / 8)));
        }
    }
}

/* TAPE: two reels turning, the tape between them over the head: wavy with WOBBLE, dimmer with WEAR, specks with
 * DAMAGE, a thicker glow with SATURATE */
static void art_tape(const rect_t *r, uint32_t t, int32_t lvl)
{
    int32_t sat = ab.p[P_TSAT], wob = ab.p[P_TWOB], wear = ab.p[P_TTONE], dmg = ab.p[P_TDMG];
    int32_t rr = r->w / 5, cy = r->y + r->h * 32 / 100, xl = r->x + r->w / 4, xr = r->x + r->w * 3 / 4, k;
    int32_t spin = (int32_t)(t / 4u) + ((sn((int32_t)(t / 3u)) * wob) >> 17);
    uint16_t c = wear > 60 ? C_VIO : C_CYN;
    (void)lvl;
    for (k = 0; k < 2; k++) {
        int32_t x = k ? xr : xl, j;
        gfx_ellipse(x, cy, rr, rr, 40, 0, c, VA(13));
        gfx_ellipse(x, cy, rr / 3, rr / 3, 20, 0, C_MAG, VA(12));
        for (j = 0; j < 3; j++) {                          /* spokes */
            int32_t a = spin + j * 341 + k * 100;
            vline(x + ((cs(a) * rr / 3) >> 15), cy - ((sn(a) * rr / 3) >> 15), x + ((cs(a) * (rr - 3)) >> 15),
                  cy - ((sn(a) * (rr - 3)) >> 15), c, 10);
        }
    }
    {                                                      /* the tape: down to the head and back up */
        int32_t hy = r->y + r->h * 78 / 100, hx = r->x + r->w / 2, px = xl, py = cy + rr, x;
        for (x = xl; x <= xr; x += 4) {
            int32_t y = x < hx ? cy + rr + (hy - cy - rr) * (x - xl) / (hx - xl) : hy - (hy - cy - rr) * (x - hx) / (xr - hx);
            y += (sn(x * 9 + (int32_t)(t / 2u)) * wob) >> 18;
            if ((vh((uint32_t)x + t / 90u) & 1023u) >= (uint32_t)dmg * 2u && x > xl)
                (sat > 40 ? vglow : vline)(px, py, x, y, C_MAG, 14);
            px = x;
            py = y;
        }
        gfx_fill(hx - 8, hy + 3, 16, 6, C_WHT);              /* the head */
        for (k = 0; k < dmg / 8; k++) {                    /* specks */
            uint32_t h = vh((uint32_t)k * 977u + t / 50u);
            vpix(r->x + (int32_t)(h % (uint32_t)r->w), r->y + (int32_t)((h >> 10) % (uint32_t)r->h), C_WHT, 12);
        }
    }
}

/* ---------------------------------------------------------------- the presets' scenes --- */
/* a living picture for each sound, moving slowly, breathing with it (lvl 0..255) */
static void sc_vortex(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h * 62 / 100, k;
    for (k = 0; k < 40; k++) {                        /* rays drawn into the hole */
        int32_t a = k * 26 + (int32_t)(t / 20u), l0 = r->h / 9 + lvl / 30, l1 = r->h;
        vline(cx + ((cs(a) * l0) >> 15), cy + ((sn(a) * l0 / 3) >> 15), cx + ((cs(a + 30) * l1) >> 15),
              cy + ((sn(a + 30) * l1 / 3) >> 15), k & 1 ? c1 : c2, 5 + (uint32_t)(k % 3) * 3u);
    }
    for (k = 1; k < 6; k++)
        gfx_ellipse(cx, cy, r->h * k / 12 + lvl / 40, r->h * k / 34 + 2, 48, (uint32_t)(t / 30u) * (uint32_t)k, k & 1 ? c2 : c1, VA(6 + k));
    gfx_ellipse(cx, cy, r->h / 10, r->h / 30, 24, 0, C_WHT, VA(15));
}
static void sc_horizon(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2, int32_t moon)
{
    int32_t k, x, hz = r->y + r->h * 45 / 100;
    if (moon)
        gfx_ellipse(r->x + r->w * 70 / 100, r->y + r->h / 5, r->w / 10, r->w / 10, 32, 0, c2, VA(12));
    for (k = 0; k < 9; k++) {
        int32_t y0 = hz + k * k * (r->h - (hz - r->y)) / 81, px = 0, py = 0, amp = 2 + k + lvl / 50;
        for (x = 0; x <= r->w; x += 4) {
            int32_t y = y0 + ((sn(x * (6 + k) + (int32_t)(t / (uint32_t)(20 + k * 4)) + k * 140) * amp) >> 15);
            if (x)
                vline(r->x + px, py, r->x + x, y, k & 1 ? c2 : c1, 5 + (uint32_t)k);
            px = x;
            py = y;
        }
    }
}
static void sc_gear(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h / 2, R = r->h / 3 + lvl / 40, k, rot = (int32_t)(t / 12u);
    int32_t px = 0, py = 0;
    for (k = 0; k <= 96; k++) {                       /* teeth */
        int32_t a = k * 1024 / 96 + rot, rr = (k / 4) & 1 ? R : R * 82 / 100;
        int32_t x = cx + ((cs(a) * rr) >> 15), y = cy + ((sn(a) * rr) >> 15);
        if (k)
            vglow(px, py, x, y, c1, 14);
        px = x;
        py = y;
    }
    gfx_ellipse(cx, cy, R / 3, R / 3, 32, 0, c2, VA(14));
    for (k = 0; k < 6; k++)
        vline(cx + ((cs(k * 171 + rot) * R / 3) >> 15), cy + ((sn(k * 171 + rot) * R / 3) >> 15),
              cx + ((cs(k * 171 + rot) * R * 7 / 10) >> 15), cy + ((sn(k * 171 + rot) * R * 7 / 10) >> 15), c2, 9);
    for (k = 0; k < 14; k++) {                        /* sparks */
        uint32_t h = vh((uint32_t)k + t / 90u * 31u);
        int32_t a = (int32_t)(h & 1023u), d = R + (int32_t)((t / 3u + (h >> 12)) % 40u);
        vpix(cx + ((cs(a) * d) >> 15), cy + ((sn(a) * d) >> 15), C_WHT, 13);
    }
}
static void sc_glitchsine(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t x, px = 0, py = 0, cy = r->y + r->h / 2, amp = r->h / 4 + lvl / 10;
    for (x = 0; x <= r->w; x += 2) {
        uint32_t h = vh((uint32_t)(x / 12) + t / 160u);
        int32_t y = cy + ((sn(x * 14 + (int32_t)(t / 3u)) * amp) >> 15) + ((h & 7u) == 0 ? (int32_t)(h >> 27) * 3 - 24 : 0);
        if (x)
            vglow(r->x + px, py, r->x + x, y, (h & 15u) == 1 ? c2 : c1, 15);
        px = x;
        py = y;
    }
    for (x = 0; x < 8; x++) {
        uint32_t h = vh((uint32_t)x * 77u + t / 120u);
        gfx_fill(r->x + (int32_t)(h % (uint32_t)r->w), r->y + (int32_t)((h >> 9) % (uint32_t)r->h), 4 + (int32_t)(h >> 28), 2, (h >> 20) & 1u ? c2 : C_CYN);
    }
}
static void sc_pixelrain(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t k;
    for (k = 0; k < 46 + lvl / 6; k++) {
        uint32_t h = vh((uint32_t)k * 2246822519u);
        int32_t x = r->x + (int32_t)(h % (uint32_t)(r->w / 4)) * 4, sp = 1 + (int32_t)((h >> 8) & 3u);
        int32_t y = r->y + (int32_t)((t / 6u * (uint32_t)sp + (h >> 12)) % (uint32_t)(r->h + 30)) - 30, j;
        for (j = 0; j < 5; j++)
            if (y + j * 6 >= r->y && y + j * 6 < r->y + r->h - 3)
                gfx_fill(x, y + j * 6, 3, 3, j == 4 ? C_WHT : (h >> 30) ? c1 : c2);
    }
    for (k = 0; k < r->w; k += 8)
        vline(r->x + k, r->y + r->h - 3, r->x + k + 5, r->y + r->h - 3, c2, 12);
}
static void sc_burst(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h / 2, k;
    for (k = 0; k < 64; k++) {
        uint32_t h = vh((uint32_t)k * 911u + t / 140u);
        int32_t a = k * 16 + (int32_t)(h % 12u), l = r->h / 6 + (int32_t)(h % (uint32_t)(r->h / 3 + lvl / 6));
        vline(cx, cy, cx + ((cs(a) * l) >> 15), cy + ((sn(a) * l) >> 15), (h >> 31) ? c1 : c2, 6 + (h >> 29));
    }
    gfx_ellipse(cx, cy, r->h / 9, r->h / 9, 24, 0, C_WHT, VA(15));
}
static void sc_bars(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t x, g = scope_gain();
    for (x = 0; x < r->w; x += 3) {
        int32_t v = vclamp((scope_at((uint32_t)x * 2u) * g) >> 8, -32767, 32767);
        uint32_t h = vh((uint32_t)x + t / 100u);
        int32_t l = ((v < 0 ? -v : v) * (r->h / 2 - 4) >> 15) + (int32_t)(h % 8u);
        vline(r->x + x, r->y + r->h / 2 - l, r->x + x, r->y + r->h / 2 + l, (h & 3u) ? c1 : c2, 9 + (h >> 30));
    }
    for (x = 1; x < 4; x++)                            /* antenna waves */
        gfx_ellipse(r->x + r->w - 18, r->y + 18, x * 7 + lvl / 60, x * 7 + lvl / 60, 16, 0, C_WHT, VA(5 + (uint32_t)x * 2u));
}
static void sc_attractor(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    /* a Lorenz-like loop in Q12, integrated a few hundred steps from a point that moves with time */
    int32_t x = 4096 + (int32_t)(t % 977u), y = 4096, z = 20 * 4096, k, px = 0, py = 0;
    int32_t cx = r->x + r->w / 2, cy = r->y + r->h * 62 / 100;
    (void)lvl;
    for (k = 0; k < 420; k++) {
        int32_t dx = (10 * (y - x)) >> 7, dy = ((x >> 6) * ((28 * 4096 - z) >> 6) >> 12) - (y >> 7), dz = ((x >> 6) * (y >> 6) >> 12) - ((8 * z / 3) >> 7);
        int32_t sxp, syp;
        x += dx; y += dy; z += dz;
        sxp = cx + x * r->w / (4096 * 50);
        syp = cy - (z - 25 * 4096) * r->h / (4096 * 60);
        if (k > 20)
            vline(px, py, sxp, syp, k & 64 ? c1 : c2, 9);
        px = sxp;
        py = syp;
    }
}
static void sc_aurora(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t k, x;
    for (k = 0; k < 4; k++) {                          /* four voices as curtains of light */
        int32_t px = 0, py = 0, yb = r->y + r->h * (25 + k * 14) / 100;
        int32_t e = st.v[k].env >> 9;
        for (x = 0; x <= r->w; x += 3) {
            int32_t y = yb + ((sn(x * 7 + (int32_t)(t / (uint32_t)(14 + k * 5)) + k * 250) * (8 + lvl / 30)) >> 15);
            if (x) {
                vline(r->x + px, py, r->x + x, y, k & 1 ? c2 : c1, 9 + (uint32_t)(e >> 13));
                vline(r->x + x, y, r->x + x, y + 10 + (e >> 11), k & 1 ? c2 : c1, 3);
            }
            px = x;
            py = y;
        }
    }
}
static void sc_shards(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t k;
    for (k = 0; k < 9; k++) {
        uint32_t h = vh((uint32_t)k * 4421u + t / 700u);
        int32_t cx = r->x + 12 + (int32_t)(h % (uint32_t)(r->w - 24)), cy = r->y + 12 + (int32_t)((h >> 10) % (uint32_t)(r->h - 24));
        int32_t s = 8 + (int32_t)((h >> 20) % 18u) + lvl / 30, a = (int32_t)(h >> 22) + (int32_t)(t / 25u);
        int32_t x0 = cx + ((cs(a) * s) >> 15), y0 = cy + ((sn(a) * s) >> 15);
        int32_t x1 = cx + ((cs(a + 341) * s) >> 15), y1 = cy + ((sn(a + 341) * s) >> 15);
        int32_t x2 = cx + ((cs(a + 682) * s) >> 15), y2 = cy + ((sn(a + 682) * s) >> 15);
        uint16_t c = k & 1 ? c1 : c2;
        vglow(x0, y0, x1, y1, c, 14); vglow(x1, y1, x2, y2, c, 14); vglow(x2, y2, x0, y0, c, 14);
    }
}

/* a wall of static, torn in bands that jump every so often (the harsh noise presets) */
static void sc_wall(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t x, y, band = (int32_t)(vh(t / 600u) % 5u);
    for (y = r->y; y < r->y + r->h; y += 2) {
        uint32_t row = vh((uint32_t)y * 2654435761u + t / 90u);
        int32_t tear = ((y - r->y) / 12) % 5 == band ? (int32_t)(row % 9u) - 4 : 0;
        for (x = r->x; x < r->x + r->w; x += 2) {
            uint32_t h = vh(row + (uint32_t)(x + tear) * 40503u);
            if ((h & 255u) < (uint32_t)(60 + lvl / 3))
                gfx_fill(x, y, 2, 2, (h >> 30) == 3u ? c2 : (h >> 29) & 1u ? c1 : RGB(0x30, 0x2C, 0x40));
        }
    }
    for (x = 0; x < 3; x++) {                         /* whistles: bright lines across */
        uint32_t h = vh((uint32_t)x * 97u + t / 1100u);
        y = r->y + (int32_t)(h % (uint32_t)r->h);
        vline(r->x, y, r->x + r->w, y, x ? C_WHT : c2, 12);
    }
}

/* INIT: a blank canvas - a dot grid and one clean line that only moves when the sound does */
static void sc_init(const rect_t *r, uint32_t t, int32_t lvl, uint16_t c1, uint16_t c2)
{
    int32_t x, y, px = 0, py = 0, cy = r->y + r->h / 2, amp = (lvl > 100 ? 100 : lvl) * (r->h / 3) / 100;
    for (y = r->y + 10; y < r->y + r->h; y += 16)
        for (x = r->x + 9; x < r->x + r->w; x += 16)
            gfx_fill(x, y, 1, 1, C_CYND);
    vis_plus(r->x + r->w / 2, cy, c2, 6);
    for (x = 0; x <= r->w; x += 2) {
        y = cy + ((sn(x * 9 + (int32_t)(t / 4u)) * amp) >> 15);
        if (x)
            vglow(r->x + px, py, r->x + x, y, c1, 15);
        px = x;
        py = y;
    }
}

enum { K_MOUNT, K_GEAR, K_GLITCH, K_VORTEX, K_HORIZON, K_RAIN, K_BURST, K_BARS, K_RINGS, K_ATTR, K_AURORA, K_TUNNEL,
       K_SHARDS, K_BELLS, K_WALL, K_INIT, K_TEX };
static const struct { uint8_t kind; uint16_t c1, c2; } SCENE[30] = {
    {K_MOUNT, RGB(0xF2, 0xF0, 0xF8), RGB(0xFF, 0x2B, 0xD6)},    /* INDUSTRIAL DRONE */
    {K_GEAR, RGB(0x22, 0xE8, 0xF2), RGB(0xFF, 0x2B, 0xD6)},     /* METALLIC MACHINE */
    {K_GLITCH, RGB(0xFF, 0x2B, 0xD6), RGB(0xF2, 0xF0, 0xF8)},   /* BROKEN OSC */
    {K_VORTEX, RGB(0xFF, 0x2B, 0xD6), RGB(0x22, 0xE8, 0xF2)},   /* FEEDBACK STORM */
    {K_HORIZON, RGB(0x9B, 0x5C, 0xFF), RGB(0x22, 0xE8, 0xF2)},  /* DARK AMBIENT */
    {K_RAIN, RGB(0x22, 0xE8, 0xF2), RGB(0xFF, 0x2B, 0xD6)},     /* DIGITAL COLLAPSE */
    {K_BURST, RGB(0xF2, 0xF0, 0xF8), RGB(0xFF, 0x2B, 0xD6)},    /* NOISE BURST */
    {K_BARS, RGB(0x22, 0xE8, 0xF2), RGB(0xFF, 0x2B, 0xD6)},     /* RADIO INT */
    {K_RINGS, RGB(0xFF, 0x2B, 0xD6), RGB(0x9B, 0x5C, 0xFF)},    /* SUBHARMONIC */
    {K_ATTR, RGB(0xFF, 0x2B, 0xD6), RGB(0x22, 0xE8, 0xF2)},     /* CHAOTIC MACHINE */
    {K_AURORA, RGB(0x22, 0xE8, 0xF2), RGB(0x9B, 0x5C, 0xFF)},   /* GHOST CHOIR */
    {K_TUNNEL, RGB(0x7F, 0xFF, 0x4A), RGB(0xFF, 0x2B, 0xD6)},   /* ACID TUNNEL */
    {K_SHARDS, RGB(0xFF, 0x2B, 0xD6), RGB(0x22, 0xE8, 0xF2)},   /* BROKEN CHORDS */
    {K_BELLS, RGB(0xFF, 0xD0, 0x60), RGB(0x22, 0xE8, 0xF2)},    /* FM BELLS */
    {K_WALL, RGB(0xF2, 0xF0, 0xF8), RGB(0xFF, 0x2B, 0xD6)},     /* STATIC WALL */
    {K_BARS, RGB(0xFF, 0x2B, 0xD6), RGB(0x22, 0xE8, 0xF2)},     /* SHORTWAVE */
    {K_GLITCH, RGB(0x22, 0xE8, 0xF2), RGB(0xFF, 0x2B, 0xD6)},   /* CIRCUIT BENT */
    {K_RAIN, RGB(0xFF, 0x2B, 0xD6), RGB(0xF2, 0xF0, 0xF8)},     /* BUZZ GATE */
    {K_VORTEX, RGB(0x22, 0xE8, 0xF2), RGB(0xF2, 0xF0, 0xF8)},   /* FEEDBACK WHISTLE */
    {K_WALL, RGB(0xFF, 0x2B, 0xD6), RGB(0x22, 0xE8, 0xF2)},     /* HARSH WALL */
    {K_TEX, 0, 0},                                              /* AMP FEEDBACK: the texture's own picture */
    {K_VORTEX, RGB(0xFF, 0x2B, 0xD6), RGB(0xF2, 0xF0, 0xF8)},   /* NO INPUT */
    {K_TEX, 0, 0},                                              /* DEAD RADIO */
    {K_TEX, 0, 0},                                              /* GROUND LOOP */
    {K_TEX, 0, 0},                                              /* DYING CABLE */
    {K_TEX, 0, 0},                                              /* STEEL SCRAPE */
    {K_TEX, 0, 0},                                              /* POWER DRILL */
    {K_TEX, 0, 0},                                              /* SHRED WALL */
    {K_TEX, 0, 0},                                              /* HOWLROUND */
    {K_INIT, RGB(0x22, 0xE8, 0xF2), RGB(0xFF, 0x2B, 0xD6)},     /* INIT */
};
static void scene_draw(uint32_t entry, const rect_t *r, uint32_t t, int32_t lvl)
{
    uint32_t i = entry < 100u ? entry % 30u : (entry * 7u + 3u) % 21u;   /* (a user sound: one of the scenes) */
    uint16_t c1 = SCENE[i].c1, c2 = SCENE[i].c2;
    switch (SCENE[i].kind) {
    case K_MOUNT: art_mount(r, t, lvl, W_SAW); break;
    case K_GEAR: sc_gear(r, t, lvl, c1, c2); break;
    case K_GLITCH: sc_glitchsine(r, t, lvl, c1, c2); break;
    case K_VORTEX: sc_vortex(r, t, lvl, c1, c2); break;
    case K_HORIZON: sc_horizon(r, t, lvl, c1, c2, 1); break;
    case K_RAIN: sc_pixelrain(r, t, lvl, c1, c2); break;
    case K_BURST: sc_burst(r, t, lvl, c1, c2); break;
    case K_BARS: sc_bars(r, t, lvl, c1, c2); break;
    case K_RINGS: art_rings(r, t, lvl, 70, 0, c1, c2); break;
    case K_ATTR: sc_attractor(r, t, lvl, c1, c2); break;
    case K_AURORA: sc_aurora(r, t, lvl, c1, c2); break;
    case K_TUNNEL: art_tunnel(r, t, lvl, 30, 100, 0, c1); break;
    case K_SHARDS: sc_shards(r, t, lvl, c1, c2); break;
    case K_WALL: sc_wall(r, t, lvl, c1, c2); break;
    case K_INIT: sc_init(r, t, lvl, c1, c2); break;
    case K_TEX: art_texture(r, t, lvl); break;
    default: art_rings(r, t, lvl, 40, 60, c1, c2); break;
    }
}

/* ---------------------------------------------------------------- the intro --- */
/* a V of magenta spikes rising out of the dark, A B Y S S assembling in glitches, the subtitle; any button skips */
static void vis_intro(uint32_t tm, const char *build)
{
    static const char *const L[5] = {"A", "B", "Y", "S", "S"};
    rect_t r = {0, 0, 240, 240};
    int32_t x, k, rise = (int32_t)(tm > 1400u ? 1400u : tm);
    gfx_fill(0, 0, 240, 240, 0);
    vis_a = 16;
    for (x = 4; x < 236; x += 2) {                     /* the V: spikes along two slopes into the middle */
        int32_t d = x < 120 ? 120 - x : x - 120, yb = 200 - (120 - d) * 2 / 3;
        uint32_t h = vh((uint32_t)x * 131u + tm / 60u);
        int32_t l = (int32_t)(h % 40u + 6u) * rise / 1400 * (130 - d) / 120;
        vline(x, yb - l, x, yb + l / 3, (h >> 30) ? C_MAG : C_VIO, 9 + (h >> 29));
    }
    sc_horizon(&(rect_t){0, 150, 240, 90}, tm, 40, C_MAGD, C_CYND, 0);
    for (k = 0; k < 5; k++) {                          /* the letters, one by one */
        uint32_t at = 500u + (uint32_t)k * 160u;
        if (tm >= at) {
            int32_t lx = 24 + k * 42;
            gfx_text(lx + 2, 52, &F_BIG, L[k], C_MAG);
            gfx_text(lx, 50, &F_BIG, L[k], C_WHT);
            if (tm - at < 120u)
                gfx_slice(50 + (int32_t)(vh(tm) % 40u), 6, (int32_t)(vh(tm + 1u) % 13u) - 6);
        }
    }
    if (tm > 1400u) {
        gfx_text(16, 196, &F_LABEL, "EXPERIMENTAL", C_WHT);
        gfx_text(16, 212, &F_LABEL, "NOISE SYNTH", C_WHT);
        gfx_text(224 - gfx_text_w(&F_LABEL, "FM-1"), 212, &F_LABEL, "FM-1", C_CYN);
        gfx_text(224 - gfx_text_w(&F_LABEL, build), 20, &F_LABEL, build, RGB(0x50, 0x4C, 0x60));
    }
    vis_frame(&(rect_t){6, 6, 228, 228}, 13);
    vis_blocks(10, 12, 7u, tm);
    vis_plus(120, 120, C_WHT, 6);
    (void)r;
}
