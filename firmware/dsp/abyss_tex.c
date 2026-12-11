/* ABYSS v1.3: TEXTURE, LOOP, MASTER TAPE. Part of abyss_dsp.c's translation unit (included from it).
 *
 *   TEXTURE   a second sound source beside the voices, stereo, not played by the keys (FEEDBACK follows them):
 *             FEEDBACK  a guitar amp howling: a distorted bed with two or three feedback tones that bloom, hold for
 *                       seconds, jump to another harmonic, now and then swoop; on the note played, else wandering
 *             SHRED     a harsh wall cut into random slices: white, rumble, crushed, buzz, scream, gaps
 *             HOWL      a mic too near its speaker: one piercing tone that swells till it clips, jumps to another
 *                       of the room's modes, beats against a second one, now and then collapses and comes back
 *             HUM       a grounding fault: 50 Hz hum (TONE: from the round hum to the spiky buzz); a loose jack
 *                       touched now and then (MOTION): the buzz jumps, scratches, crackles
 *             CABLE     a bad cable: crackle, pops, a scratchy pot - and the whole sound cutting out (LEVEL: how
 *                       loud the crackle and how deep the cuts; MOTION: how bad)
 *             STATIC    a radio between stations: hiss that fades, heterodyne whistles gliding, tuning sweeps,
 *                       garbled voices, crashes
 *             SCRAPE    metal on metal, a contact mic on steel: stick-slip friction ringing a plate's modes, in
 *                       strokes that swell and fade; now and then it locks into a screech (MOTION: how busy the hand)
 *             MOTOR     a drill or grinder: the motor's whine and brushes, a gear, a loose rattle; it bogs down under
 *                       load and grinds, lets go, spins down and up again. On a key: its speed follows the note
 *   LOOP      the output fed back into the input (the FM-1's out patched into its in): through its own copy of the
 *             filter (CUTOFF / RESONANCE pick where it howls), the drive, delays, reverb and tape again. A limiter in
 *             the loop keeps a runaway bounded; 0 = no loop.
 *   TAPE      the very end, after everything: SATURATE, WOBBLE (wow + flutter), TONE (worn: the highs go), DAMAGE
 *             (hiss, crinkle, dropouts). Each at 0 is a straight wire.
 * All of it has its own random generator: with TEXTURE, LOOP and TAPE at 0 a sound is bit for bit as before. */

static uint32_t tx_rng = 0x2545F491u;
static inline uint32_t tx_rand(void)
{
    uint32_t x = tx_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return tx_rng = x;
}
static inline int32_t tx_rnd(int32_t lo, int32_t hi) { return lo + (int32_t)(tx_rand() % (uint32_t)(hi - lo + 1)); }
static inline int32_t tx_sin(uint32_t ph)
{
    uint32_t i = ph >> 22;
    int32_t a = AB_SINE[i], b = AB_SINE[i + 1u];
    return a + (((b - a) * (int32_t)((ph >> 7) & 0x7FFFu)) >> 15);
}
/* a one-pole low-pass coefficient (Q14) from the cutoff knob's scale (0..127: 20 Hz .. 18 kHz) */
static int32_t tx_lpk(int32_t idx)
{
    int32_t k = 4 * (int32_t)AB_CUT_F[ab_clamp(idx, 0, 127)];
    return k > 16384 ? 16384 : k;
}

/* ---------------------------------------------------------------- TEXTURE --- */
/* harmonic h above a root, in 1/64 semitone */
static const int16_t AB_HARM64[16] = {0,0,768,1217,1536,1783,1985,2156,2304,2435,2551,2657,2753,2842,2924,3000};
#define TX_NT 3u                       /* FEEDBACK: tones at once */
#define TX_BLK_MS(ms) ((uint32_t)((ms) * 44117u / 32000u))   /* milliseconds in blocks */
static struct {
    /* FEEDBACK */
    uint32_t ph[TX_NT];
    int32_t amp[TX_NT], tamp[TX_NT];   /* Q15 */
    int32_t rate[TX_NT];               /* the bloom / fade speed: Q15 per block */
    uint32_t hold[TX_NT];              /* blocks left before the tone lets go */
    uint8_t harm[TX_NT], live[TX_NT];
    int32_t drift[TX_NT];              /* 1/64 semitone: a slow wander */
    int32_t pb[TX_NT];                 /* each tone's pitch (free: kept from its birth; on a key: follows it) */
    uint32_t sw_t, sw_n;               /* the swoop (tone 2): where in it, how long (blocks) */
    int32_t sw_a;                      /* its depth, 1/64 semitone */
    int32_t f0, f0_tgt;                /* the root, 1/64 semitone */
    uint32_t f0_hold;
    int32_t bed[2], bed2[2];           /* the bed's low-passes */
    int32_t lp[2][2], dc[2], lo[2];    /* the output's two poles, the fuzz's DC blocker (Q8), the presence split */
    int32_t breath;                    /* a slow swell over everything */
    /* SHRED */
    uint32_t sl_left, sl_len;
    uint8_t sl_kind;
    int32_t sl_amp, sl_gl, sl_gr, sl_k, sl_drv;
    uint32_t sl_ph, sl_inc, sl_hn, sl_hlen;
    int32_t sl_hold, sl_brown, sl_f[2];
    /* HOWL */
    uint32_t hw_ph[2], hw_hold;
    int32_t hw_p, hw_pt, hw_a, hw_at, hw_det, hw_wob;
    /* HUM */
    uint32_t hm_ph, hm_touch, hm_sh;
    int32_t hm_g, hm_gt, hm_crk[2];
    /* CABLE */
    uint32_t cb_left, cb_len, cb_kind;
    int32_t cb_cut, cb_pop, cb_crk[2], cb_lp, cb_bp, cb_f;
    /* STATIC */
    uint32_t sx_ph, sx_hold, sx_frag, sx_sweep, sx_swn;
    int32_t sx_p, sx_pt, sx_wa, sx_wat, sx_fade, sx_fadet, sx_syl, sx_sylt, sx_lp[2], sx_hp[2], sx_bl, sx_bb, sx_crash;
    /* SCRAPE */
    uint32_t sc_ph, sc_inc, sc_stroke, sc_gap, sc_sq, sc_sqph, sc_len;
    int32_t sc_rate, sc_ratet, sc_pr, sc_f[4], sc_lp[4], sc_bp[4], sc_sqp, sc_sqa;
    /* MOTOR */
    uint32_t mo_ph, mo_ev, mo_state;
    int32_t mo_p, mo_pt, mo_load, mo_loadt, mo_amp, mo_bl, mo_bb, mo_rat;
    int32_t g;                         /* the level, smoothed */
} tx;

static uint32_t tx_keyed(void)         /* a key is held (any voice) */
{
    uint32_t k;
    if (ab.gate)
        return 1;
    for (k = 0; k < AB_NV; k++)
        if (ab.vgate[k])
            return 1;
    return 0;
}

/* FEEDBACK, once a block: the root, each tone's life, the swoop */
static void tx_fb_ctl(int32_t motion, uint32_t *inc)
{
    static const uint8_t HK[6] = {1, 1, 2, 2, 3, 4}, HW[8] = {2, 2, 3, 3, 4, 4, 5, 6};
    static const uint8_t ROOT[9] = {28, 31, 33, 35, 36, 38, 40, 43, 45};   /* E1 .. A2: wandering */
    uint32_t k, keyed = tx_keyed();
    int32_t hmin = TX_BLK_MS(9000 - motion * 85), hmax = TX_BLK_MS(22000 - motion * 190);   /* 9..0.5 s, 22..3 s */
    if (keyed)
        tx.f0_tgt = (int32_t)ab.note * 64;
    else if (!tx.f0_hold--) {
        tx.f0_tgt = (int32_t)ROOT[tx_rand() % 9u] * 64;
        tx.f0_hold = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(5000), (int32_t)TX_BLK_MS(14000));
    }
    if (!tx.f0)
        tx.f0 = tx.f0_tgt;
    tx.f0 += (tx.f0_tgt - tx.f0) >> 5;                 /* ~50 ms: it slides onto a new note */
    tx.breath += ((int32_t)(tx_rand() >> 18) - 8192 - tx.breath) >> 9;
    for (k = 0; k < TX_NT; k++) {
        int32_t p;
        if (tx.live[k]) {
            if (tx.hold[k])
                tx.hold[k]--;
            else
                tx.tamp[k] = 0;                         /* it lets go */
        } else if (tx.amp[k] < 300) {                   /* gone: a new tone blooms, on another harmonic */
            uint8_t h = keyed ? HK[tx_rand() % 6u] : !k ? (uint8_t)(1u + tx_rand() % 2u) : HW[tx_rand() % 8u];
            if (k && h == tx.harm[0])
                h++;
            tx.harm[k] = h;
            tx.tamp[k] = tx_rnd(14000, 30000) >> (k == 2u);   /* (the third one quieter) */
            tx.rate[k] = tx_rnd(25, 120);
            tx.hold[k] = (uint32_t)tx_rnd(hmin, hmax);
            tx.live[k] = 1;
            tx.pb[k] = tx.f0_tgt + AB_HARM64[h & 15u];
        }
        if (tx.live[k] && !tx.tamp[k] && tx.amp[k] < 300)
            tx.live[k] = 0;
        if (tx.amp[k] < tx.tamp[k])
            tx.amp[k] += ((tx.tamp[k] - tx.amp[k]) * tx.rate[k] >> 12) + 1;
        else
            tx.amp[k] -= ((tx.amp[k] - tx.tamp[k]) >> 4) + 1;   /* it lets go faster than it grows */
        if (tx.amp[k] < 0)
            tx.amp[k] = 0;
        tx.drift[k] += (tx_rnd(-12, 12) - (tx.drift[k] >> 3));
        if (keyed)
            tx.pb[k] = tx.f0 + AB_HARM64[tx.harm[k] & 15u];
        p = tx.pb[k] + (tx.drift[k] >> 3);
        if (k == 2u && tx.sw_n) {                       /* the swoop: up (or down) and back, a half sine */
            p += (tx.sw_a * tx_sin((0x80000000u / tx.sw_n) * tx.sw_t)) >> 15;
            if (++tx.sw_t >= tx.sw_n)
                tx.sw_n = 0;
        }
        inc[k] = ab_pitch_inc(ab_clamp(p, 0, 131 * 64));
    }
    if (!tx.sw_n && motion && (tx_rand() & 0xFFFFu) < (uint32_t)motion / 12u + 1u) {   /* a swoop: ~every 12 s at 50 */
        tx.sw_n = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(700), (int32_t)TX_BLK_MS(2200));
        tx.sw_t = 0;
        tx.sw_a = tx_rnd(128, 450) * (tx_rand() & 1u ? 1 : -1);
    }
}

/* SHRED: a new slice */
static void tx_slice(int32_t motion, int32_t tone)
{
    int32_t lmin = 3500 - motion * 33, lmax = 26000 - motion * 235;   /* 80..5 ms, 590..60 ms (samples) */
    int32_t pan = tx_rnd(-70, 70);
    tx.sl_len = tx.sl_left = (uint32_t)tx_rnd(lmin < 220 ? 220 : lmin, lmax < 2600 ? 2600 : lmax);
    tx.sl_kind = (uint8_t)(tx_rand() % 6u);
    if (tx.sl_kind == 5u && (int32_t)(tx_rand() % 100u) > 15 + motion / 3)
        tx.sl_kind = (uint8_t)(tx_rand() % 5u);         /* gaps: rare when slow, more when busy */
    tx.sl_amp = tx_rnd(13000, 23000);
    tx.sl_gl = (100 - pan) * 23170 / 100;
    tx.sl_gr = (100 + pan) * 23170 / 100;
    tx.sl_k = tx_lpk(tx_rnd(70, 96) + tone * 30 / 100);   /* its colour */
    tx.sl_drv = tx_rnd(2, 9);
    tx.sl_inc = ab_pitch_inc(tx_rnd(tx.sl_kind == 4u ? 76 : 28, tx.sl_kind == 4u ? 100 : 70) * 64);
    tx.sl_hlen = (uint32_t)tx_rnd(2, 60);               /* CRUSH: one sample kept of 2..60 */
}

/* the level ramped over the block */
#define TX_G(i) (g0 + (((g1 - g0) * (int32_t)(i)) >> 5))

/* HOWL */
static void tx_howl(int32_t *bl, int32_t *br, uint32_t n, int32_t motion, int32_t ok, int32_t g0, int32_t g1)
{
    uint32_t i, inc0, inc1;
    if (!tx.hw_hold) {                                   /* a new mode: jump there, or collapse first */
        int32_t lo_ = 4000 - motion * 32, hi = 16000 - motion * 120;   /* blocks/ms: 4..0.8 s, 16..4 s */
        tx.hw_hold = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(lo_), (int32_t)TX_BLK_MS(hi));
        if (tx.hw_a > 4000 && (tx_rand() % 100u) < 30u) {
            tx.hw_at = 0;                                /* it breaks off ... */
            tx.hw_hold = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(150), (int32_t)TX_BLK_MS(900));
        } else {
            tx.hw_pt = tx_rnd(79, 103) * 64 + tx_rnd(-32, 32);   /* 780 Hz .. 3.1 kHz */
            tx.hw_det = tx_rnd(10, 45) * (tx_rand() & 1u ? 1 : -1);
            tx.hw_at = tx_rnd(24000, 32767);
        }
    }
    tx.hw_hold--;
    if (!tx.hw_p)
        tx.hw_p = tx.hw_pt;
    tx.hw_p += (tx.hw_pt - tx.hw_p) >> 3;                /* a quick slide onto the new mode */
    if (tx.hw_a < tx.hw_at)
        tx.hw_a += (tx.hw_a >> 5) + 12;                  /* it swells: exponential, ~0.3 s */
    else
        tx.hw_a -= ((tx.hw_a - tx.hw_at) >> 2) + 1;      /* and breaks fast */
    if (tx.hw_a < 0)
        tx.hw_a = 0;
    tx.hw_wob += (tx_rnd(-6, 6) - (tx.hw_wob >> 4));      /* the mic moving: a wavering pitch */
    inc0 = ab_pitch_inc(tx.hw_p + (tx.hw_wob >> 2));
    inc1 = ab_pitch_inc(tx.hw_p + tx.hw_det);
    for (i = 0; i < n; i++) {
        int32_t a = tx_sin(tx.hw_ph[0]), b = tx_sin(tx.hw_ph[1]), w = (int32_t)tx_rand() >> 19, c;
        tx.hw_ph[0] += inc0;
        tx.hw_ph[1] += inc1;
        a = (a * (tx.hw_a >> 1)) >> 14;
        b = (b * (tx.hw_a >> 1)) >> 15;
        for (c = 0; c < 2; c++) {
            int32_t x = a + (c ? (b * 3) >> 2 : b >> 2) + w, y;
            y = ab_softclip(ab_clamp(x * 2, -40000, 40000));   /* the speaker at its limit */
            tx.lp[c][0] += ((y - tx.lp[c][0]) * ok) >> 14;
            y = (tx.lp[c][0] * TX_G(i)) >> 15;
            (c ? br : bl)[i] += (y * 5) >> 4;
        }
    }
}

/* HUM */
static void tx_hum(int32_t *bl, int32_t *br, uint32_t n, int32_t motion, int32_t tone, int32_t ok, int32_t g0, int32_t g1)
{
    uint32_t i, inc = 4867746u;                          /* 50 Hz */
    int32_t buzz = tone * 327, hum = 32767 - buzz;
    if (!tx.hm_touch && motion && (tx_rand() & 0xFFFFu) < (uint32_t)(motion * motion) / 300u + (uint32_t)motion / 4u) {
        tx.hm_touch = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(60), (int32_t)TX_BLK_MS(700));    /* the jack touched */
        tx.hm_sh = 0;
    }
    if (tx.hm_touch) {
        tx.hm_touch--;
        if (!tx.hm_sh--) {                               /* while touched: the buzz jumps about */
            tx.hm_gt = tx_rand() & 3u ? tx_rnd(0, 65535) : 0;
            tx.hm_sh = (uint32_t)tx_rnd(1, 12);
        }
    } else
        tx.hm_gt = 32767;
    if (!tx.hm_g)
        tx.hm_g = 32767;
    for (i = 0; i < n; i++) {
        uint32_t ph = tx.hm_ph, c;
        int32_t s1 = tx_sin(ph), s2 = tx_sin(ph * 2u), s3 = tx_sin(ph * 3u), q, x;
        tx.hm_ph += inc;
        q = (s1 * s1) >> 15;                             /* sin^8: a sharp spike every half cycle, 100 Hz */
        q = (q * q) >> 15;
        q = ((q * q) >> 15) - 8900;
        x = (((s1 + (s2 >> 1) + (s3 >> 2)) >> 1) * hum >> 15) + ((q * 3 * (buzz >> 1)) >> 14);
        tx.hm_g += (tx.hm_gt - tx.hm_g) >> 5;
        x = ((x >> 2) * (tx.hm_g >> 1)) >> 12;
        for (c = 0; c < 2u; c++) {
            int32_t y;
            if (tx.hm_touch && (tx_rand() & 127u) == 0u) /* crackle while it is touched */
                tx.hm_crk[c] = (int32_t)(tx_rand() & 1u ? 16000 : -16000);
            tx.hm_crk[c] -= tx.hm_crk[c] >> 2;
            y = ab_softclip(x + tx.hm_crk[c]);
            tx.lp[c][0] += ((y - tx.lp[c][0]) * ok) >> 14;
            y = (tx.lp[c][0] * TX_G(i)) >> 15;
            (c ? br : bl)[i] += y >> 1;
        }
    }
}

/* CABLE: it also cuts the sound already in bl / br */
static void tx_cable(int32_t *bl, int32_t *br, uint32_t n, int32_t motion, int32_t tone, int32_t ok, int32_t g0, int32_t g1)
{
    uint32_t i;
    int32_t depth = g1, cut_t = 32767, fk;
    if (!tx.cb_left && (tx_rand() & 0xFFFFu) < (uint32_t)(motion * motion) / 120u + 2u) {
        tx.cb_kind = tx_rand() % 4u;                     /* 0 crackle burst, 1 a cut, 2 a pop, 3 the pot scratched */
        tx.cb_len = tx.cb_left = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(30), (int32_t)TX_BLK_MS(tx.cb_kind == 1u ? 450 : 700));
        if (tx.cb_kind == 2u) {
            tx.cb_pop = (int32_t)(tx_rand() & 1u ? 30000 : -30000);
            tx.cb_left = 1;
        }
    }
    if (tx.cb_left) {
        tx.cb_left--;
        if (tx.cb_kind == 1u)
            cut_t = 32767 - depth;
    }
    fk = 2000 + (int32_t)((tx.cb_len - tx.cb_left) * 9000u / (tx.cb_len + 1u));   /* the pot: a sweep */
    for (i = 0; i < n; i++) {
        uint32_t r = tx_rand(), c;
        int32_t w = (int32_t)r >> 16, x = 0, hp;
        tx.cb_cut += (cut_t - tx.cb_cut) >> 4;           /* (0.4 ms: abrupt, not a click) */
        if (!tx.cb_cut && cut_t)
            tx.cb_cut = 1;
        if (tx.cb_cut < 32767) {
            bl[i] = (bl[i] * tx.cb_cut) >> 15;
            br[i] = (br[i] * tx.cb_cut) >> 15;
        }
        if (tx.cb_left && tx.cb_kind == 3u) {            /* the pot: noise through a moving band-pass */
            hp = w - tx.cb_lp - (tx.cb_bp >> 2);
            tx.cb_bp = ab_clamp(tx.cb_bp + ((fk * hp) >> 14), -65535, 65535);
            tx.cb_lp = ab_clamp(tx.cb_lp + ((fk * tx.cb_bp) >> 14), -65535, 65535);
            x = (tx.cb_bp * ((r >> 8) & 1u ? 3 : 1)) >> 1;   /* scratchy */
        }
        x += tx.cb_pop;
        tx.cb_pop -= tx.cb_pop >> 7;
        for (c = 0; c < 2u; c++) {
            uint32_t dens = tx.cb_left && (tx.cb_kind == 0u || tx.cb_kind == 1u) ? 7u : 1023u;
            int32_t y;
            if (((r >> (8u + c * 10u)) & 1023u) < (dens == 7u ? 140u : 2u + (uint32_t)motion / 30u))
                tx.cb_crk[c] = (int32_t)((r >> (20u + c)) & 1u ? 26000 : -26000) * (dens == 7u ? 1 : 2) / 2;
            tx.cb_crk[c] -= tx.cb_crk[c] >> (1 + tone / 30);   /* TONE: sharp ticks .. duller pops */
            y = ab_softclip(x + tx.cb_crk[c]);
            tx.lp[c][0] += ((y - tx.lp[c][0]) * ok) >> 14;
            y = (tx.lp[c][0] * TX_G(i)) >> 15;
            (c ? br : bl)[i] += y >> 1;
        }
    }
}

/* STATIC */
static void tx_static(int32_t *bl, int32_t *br, uint32_t n, int32_t motion, int32_t tone, int32_t ok, int32_t g0, int32_t g1)
{
    uint32_t i, inc;
    int32_t bk = tx_lpk(96 + tone / 4), hk = tx_lpk(60), sk = tx_lpk(88);
    if (!tx.sx_hold--) {                                 /* a new whistle, or none */
        tx.sx_pt = tx_rnd(62, 96) * 64;
        tx.sx_wat = tx_rand() % 3u ? tx_rnd(3000, 12000) : 0;
        tx.sx_hold = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(800), (int32_t)TX_BLK_MS(5000 - motion * 30));
        tx.sx_fadet = tx_rnd(9000, 32767);              /* the band fades in and out */
        if (!tx.sx_swn && (tx_rand() % 100u) < (uint32_t)(10 + motion / 2)) {   /* the dial turned: a sweep */
            tx.sx_swn = tx.sx_sweep = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(250), (int32_t)TX_BLK_MS(1100));
        }
        if (!tx.sx_frag && (tx_rand() % 100u) < (uint32_t)(15 + motion / 4))   /* a station, almost */
            tx.sx_frag = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(500), (int32_t)TX_BLK_MS(2200));
    }
    if (tx.sx_swn) {                                     /* sweeping: the whistle races, the noise swells */
        uint32_t k = tx.sx_sweep - tx.sx_swn--;
        tx.sx_pt = 60 * 64 + (int32_t)(k * 40u * 64u / tx.sx_sweep);
        tx.sx_wat = 14000;
    }
    if (tx.sx_frag)
        tx.sx_frag--;
    if ((tx_rand() & 31u) == 0u)                         /* the syllables of a voice that is not there */
        tx.sx_sylt = tx.sx_frag ? tx_rnd(0, 32767) : 0;
    tx.sx_syl += (tx.sx_sylt - tx.sx_syl) >> 2;
    if (!tx.sx_p)
        tx.sx_p = tx.sx_pt;
    tx.sx_p += (tx.sx_pt - tx.sx_p) >> (tx.sx_swn ? 1 : 5);
    tx.sx_wa += (tx.sx_wat - tx.sx_wa) >> 6;
    tx.sx_fade += (tx.sx_fadet - tx.sx_fade) >> 7;
    inc = ab_pitch_inc(tx.sx_p);
    if (motion && (tx_rand() & 0xFFFFu) < (uint32_t)motion / 3u)   /* a crash */
        tx.sx_crash = 32767;
    for (i = 0; i < n; i++) {
        uint32_t c, r = tx_rand();
        int32_t wh = (tx_sin(tx.sx_ph) * tx.sx_wa) >> 15, v, hp;
        tx.sx_ph += inc;
        {                                                /* the voice: noise in a wandering band, chopped */
            int32_t w = (int32_t)(int16_t)(r >> 16);
            hp = w - tx.sx_bl - (tx.sx_bb >> 1);
            tx.sx_bb = ab_clamp(tx.sx_bb + ((sk * hp) >> 14), -65535, 65535);
            tx.sx_bl = ab_clamp(tx.sx_bl + ((sk * tx.sx_bb) >> 14), -65535, 65535);
            v = (tx.sx_bb * tx.sx_syl) >> 15;
        }
        tx.sx_crash -= tx.sx_crash >> 9;
        for (c = 0; c < 2u; c++) {
            int32_t w = (int32_t)(int16_t)(c ? r : r >> 8), x, y;
            tx.sx_lp[c] += ((w - tx.sx_lp[c]) * bk) >> 14;   /* the hiss: band-limited, without the lows */
            tx.sx_hp[c] += ((tx.sx_lp[c] - tx.sx_hp[c]) * hk) >> 14;
            x = ((tx.sx_lp[c] - tx.sx_hp[c]) * (tx.sx_fade + (tx.sx_swn ? 12000 : 0))) >> 15;
            x += wh + v + ((w * (tx.sx_crash >> 1)) >> 14);
            y = ab_softclip(x);
            tx.lp[c][0] += ((y - tx.lp[c][0]) * ok) >> 14;
            y = (tx.lp[c][0] * TX_G(i)) >> 15;
            (c ? br : bl)[i] += y;
        }
    }
}

/* SCRAPE */
static void tx_scrape(int32_t *bl, int32_t *br, uint32_t n, int32_t motion, int32_t tone, int32_t ok, int32_t g0, int32_t g1)
{
    static const int16_t MODE[4] = {100, 276, 540, 893};   /* a plate's modes, x / 100 of the lowest */
    uint32_t i, k;
    int32_t prt = 0;
    if (tx.sc_stroke) {                                  /* a stroke: pressure swells, holds, fades */
        uint32_t at = tx.sc_len - tx.sc_stroke--;
        prt = at < tx.sc_len / 4u ? (int32_t)(at * 4u * 32767u / (tx.sc_len + 1u))
            : tx.sc_stroke < tx.sc_len / 3u ? (int32_t)(tx.sc_stroke * 3u * 32767u / (tx.sc_len + 1u)) : 32767;
        if (!tx.sc_stroke)
            tx.sc_gap = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(60), (int32_t)TX_BLK_MS(1600 - motion * 15));
    } else if (tx.sc_gap)
        tx.sc_gap--;
    else {                                               /* a new stroke, on a new spot of the metal */
        int32_t base = tx_rnd(300, 1400) + tone * 8;     /* Hz */
        tx.sc_len = tx.sc_stroke = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(250), (int32_t)TX_BLK_MS(2400 - motion * 18));
        for (k = 0; k < 4u; k++) {
            int32_t fc = base * MODE[k] / 100;
            if (fc > 6000)
                fc = 6000 - (int32_t)k * 300;
            tx.sc_f[k] = fc * 47 / 16;                   /* ~ 2 pi fc / FS, Q14 (2.92 = 2 pi 16384 / FS) */
        }
        tx.sc_ratet = tx_rnd(40, 700);                   /* stick-slips a second */
        if ((tx_rand() % 100u) < (uint32_t)(15 + motion / 3)) {   /* this one screeches */
            tx.sc_sq = 1;
            tx.sc_sqp = (int32_t)(tx.sc_f[1] * 16 / 47) * 64;      /* (Hz, not the pitch: kept as Hz x 64) */
        } else
            tx.sc_sq = 0;
    }
    tx.sc_pr += (prt - tx.sc_pr) >> 3;
    tx.sc_rate += (tx.sc_ratet + tx_rnd(-60, 60) - tx.sc_rate) >> 4;   /* the hand never steady */
    if (tx.sc_rate < 20)
        tx.sc_rate = 20;
    tx.sc_inc = (uint32_t)tx.sc_rate * 97355u;           /* Hz -> phase a sample (2^32 / FS) */
    if (tx.sc_sq)
        tx.sc_sqp += tx_rnd(-200, 200);
    tx.sc_sqa += ((tx.sc_sq ? tx.sc_pr : 0) - tx.sc_sqa) >> 5;
    for (i = 0; i < n; i++) {
        uint32_t ph = tx.sc_ph, c;
        int32_t e = ((int32_t)tx_rand() >> 20) * (tx.sc_pr >> 9) >> 6, sq, sum[2] = {0, 0};   /* friction grain */
        tx.sc_ph += tx.sc_inc + (tx_rand() >> 22) * (uint32_t)tx.sc_rate;   /* jittered */
        if (tx.sc_ph < ph)                               /* a slip: a kick */
            e += (tx.sc_pr * (int32_t)(16 + (tx_rand() >> 28))) >> 4;
        for (k = 0; k < 4u; k++) {                       /* the modes ring (SVF band-pass, Q ~ 40) */
            int32_t hp = e - tx.sc_lp[k] - ((tx.sc_bp[k] * 410) >> 14);
            tx.sc_bp[k] = ab_clamp(tx.sc_bp[k] + ((tx.sc_f[k] * hp) >> 14), -98304, 98304);
            tx.sc_lp[k] = ab_clamp(tx.sc_lp[k] + ((tx.sc_f[k] * tx.sc_bp[k]) >> 14), -98304, 98304);
            sum[k & 1u] += tx.sc_bp[k] >> 2;
        }
        sq = (tx_sin(tx.sc_sqph) * tx.sc_sqa) >> 15;     /* the screech */
        tx.sc_sqph += (uint32_t)(tx.sc_sqp >> 6) * 97355u;
        for (c = 0; c < 2u; c++) {
            int32_t x = sum[c] + (sum[c ^ 1u] >> 1) + sq, y;
            y = ab_softclip(x * 2);
            tx.lp[c][0] += ((y - tx.lp[c][0]) * ok) >> 14;
            y = (tx.lp[c][0] * TX_G(i)) >> 15;
            (c ? br : bl)[i] += (y * 3) >> 2;
        }
    }
}

/* MOTOR */
static void tx_motor(int32_t *bl, int32_t *br, uint32_t n, int32_t motion, int32_t ok, int32_t g0, int32_t g1)
{
    uint32_t i, inc, keyed = tx_keyed();
    int32_t gk = tx_lpk(112);
    if (keyed) {                                         /* on a key: the speed is the note, running */
        tx.mo_pt = (int32_t)ab.note * 64;
        tx.mo_state = 0;
    } else if (!tx.mo_ev--) {                            /* free: the trigger, the load */
        uint32_t r = tx_rand() % 100u;
        tx.mo_ev = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(400), (int32_t)TX_BLK_MS(4200 - motion * 36));
        if (tx.mo_state == 1u || !tx.mo_pt) {            /* off -> on: spins up */
            tx.mo_state = 0;
            tx.mo_pt = tx_rnd(45, 56) * 64;              /* 110 .. 208 Hz */
        } else if (r < 18u) {                            /* let go: spins down */
            tx.mo_state = 1;
            tx.mo_ev = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(900), (int32_t)TX_BLK_MS(2500));
        } else if (r < 65u)                              /* pressed into the work: it bogs down and grinds */
            tx.mo_loadt = tx_rnd(14000, 32767);
        else
            tx.mo_loadt = 0;
    }
    tx.mo_load += (tx.mo_loadt - tx.mo_load) >> 4;
    {
        int32_t tgt = tx.mo_state == 1u ? 0 : 32767;     /* spin: quick up, slow down */
        tx.mo_amp += (tgt - tx.mo_amp) >> (tgt > tx.mo_amp ? 5 : 8);
    }
    if (!tx.mo_p)
        tx.mo_p = tx.mo_pt;
    tx.mo_p += (tx.mo_pt - (tx.mo_load * 7 >> 9) - (32767 - tx.mo_amp) / 20 - tx.mo_p) >> 4;   /* load: -7 st */
    tx.mo_rat += (tx_rnd(-4000, 4000) - (tx.mo_rat >> 3));
    inc = ab_pitch_inc(ab_clamp(tx.mo_p, 12 * 64, 100 * 64));
    for (i = 0; i < n; i++) {
        uint32_t ph = tx.mo_ph, c;
        int32_t w = (int32_t)tx_rand() >> 16, x, s, b, rat, hp;
        tx.mo_ph += inc;
        s = (tx_sin(ph) >> 1) + (tx_sin(ph * 2u) * 10 >> 5) + (tx_sin(ph * 3u) >> 2);   /* the motor's hum */
        b = tx_sin(ph * 12u);                            /* the brushes: a raspy buzz, 12 per turn */
        b = ((b > 0 ? 20000 : -20000) * (16384 + (w >> 2))) >> 15;
        x = s + (b >> 1) + ((tx_sin(ph * 19u) * (6000 + (tx.mo_load >> 2))) >> 15);   /* + the gear's whine */
        rat = tx_sin(ph >> 1);                           /* a loose part: once every other turn */
        rat = rat > 26000 ? (rat - 26000) * 5 + (tx.mo_rat >> 4) : 0;
        x += rat;
        hp = w - tx.mo_bl - (tx.mo_bb >> 1);             /* grinding: bright noise when it is loaded */
        tx.mo_bb = ab_clamp(tx.mo_bb + ((gk * hp) >> 14), -65535, 65535);
        tx.mo_bl = ab_clamp(tx.mo_bl + ((gk * tx.mo_bb) >> 14), -65535, 65535);
        x += (tx.mo_bb * (tx.mo_load >> 1)) >> 14;
        x = (x * (tx.mo_amp >> 1)) >> 14;
        for (c = 0; c < 2u; c++) {
            int32_t y = ab_softclip(c ? x : x + (w >> 4));
            tx.lp[c][0] += ((y - tx.lp[c][0]) * ok) >> 14;
            y = (tx.lp[c][0] * TX_G(i)) >> 15;
            (c ? br : bl)[i] += y >> 1;
        }
    }
}

/* TEXTURE into bl / br */
static __attribute__((noinline)) void tx_render(int32_t *bl, int32_t *br, uint32_t n)
{
    uint32_t i, type = (uint32_t)ab.p[P_TXTYPE];
    int32_t motion = ab.p[P_TXMOT], tone = ab.p[P_TXTONE];
    int32_t g0 = tx.g, g1 = pct_q15(ab.p[P_TXLVL]);
    int32_t ok = tx_lpk(72 + tone * 55 / 100);          /* the output's low-pass: ~1.1 kHz .. 15 kHz */
    tx.g = g1;
    if (type == TX_FEEDBACK) {
        uint32_t inc[TX_NT], k;
        int32_t gtl[TX_NT], gtr[TX_NT], bk = tx_lpk(98), bk2 = tx_lpk(40), pk = tx_lpk(80);
        static const int16_t PAN[TX_NT] = {0, -60, 60};
        tx_fb_ctl(motion, inc);
        for (k = 0; k < TX_NT; k++) {
            int32_t a = (tx.amp[k] * (32767 + tx.breath)) >> 15;
            gtl[k] = (a * (100 - PAN[k])) / 100;
            gtr[k] = (a * (100 + PAN[k])) / 100;
        }
        for (i = 0; i < n; i++) {
            uint32_t ch;
            int32_t s[TX_NT];
            for (k = 0; k < TX_NT; k++) {
                s[k] = tx_sin(tx.ph[k]);
                tx.ph[k] += inc[k];
            }
            for (ch = 0; ch < 2u; ch++) {
                int32_t w = (int32_t)tx_rand() >> 16, x, y, *gt = ch ? gtr : gtl;
                tx.bed[ch] += ((w - tx.bed[ch]) * bk) >> 14;           /* the bed: dark noise, a low rumble under */
                tx.bed2[ch] += ((w - tx.bed2[ch]) * bk2) >> 14;
                x = (tx.bed[ch] >> 2) + tx.bed2[ch] * 2;
                x += ((s[0] * (gt[0] >> 2)) >> 12) + ((s[1] * (gt[1] >> 2)) >> 12) + ((s[2] * (gt[2] >> 2)) >> 12);
                y = ab_softclip(x * 5 + 5000);                          /* the amp, pushed: asymmetric fuzz */
                y -= tx.dc[ch] >> 8;
                tx.dc[ch] += (y * 256 - tx.dc[ch]) >> 9;
                y = ab_softclip(y * 2);
                tx.lp[ch][0] += ((y - tx.lp[ch][0]) * ok) >> 14;        /* the cabinet: two poles */
                tx.lp[ch][1] += ((tx.lp[ch][0] - tx.lp[ch][1]) * ok) >> 14;
                y = tx.lp[ch][1];
                tx.lo[ch] += ((y - tx.lo[ch]) * pk) >> 14;              /* presence: +6 dB above ~800 Hz */
                y = ab_clamp(y + (y - tx.lo[ch]), -65535, 65535);
                y = (y * (g0 + (((g1 - g0) * (int32_t)i) >> 5))) >> 15;
                (ch ? br : bl)[i] += (y * 3) >> 3;
            }
        }
    } else if (type == TX_HOWL)
        tx_howl(bl, br, n, motion, ok, g0, g1);
    else if (type == TX_HUM)
        tx_hum(bl, br, n, motion, tone, ok, g0, g1);
    else if (type == TX_CABLE)
        tx_cable(bl, br, n, motion, tone, ok, g0, g1);
    else if (type == TX_STATIC)
        tx_static(bl, br, n, motion, tone, ok, g0, g1);
    else if (type == TX_SCRAPE)
        tx_scrape(bl, br, n, motion, tone, ok, g0, g1);
    else if (type == TX_MOTOR)
        tx_motor(bl, br, n, motion, ok, g0, g1);
    else {                                               /* SHRED */
        for (i = 0; i < n; i++) {
            int32_t w = (int32_t)tx_rand() >> 16, x, e, y;
            uint32_t left;
            if (!tx.sl_left)
                tx_slice(motion, tone);
            left = --tx.sl_left;
            switch (tx.sl_kind) {
            case 0: x = w; break;                                        /* white, hot */
            case 1:                                                      /* rumble: brown noise overdriven */
                tx.sl_brown += (w >> 3) - (tx.sl_brown >> 6);
                x = tx.sl_brown * 2;
                break;
            case 2:                                                      /* crushed: held noise */
                if (++tx.sl_hn >= tx.sl_hlen) {
                    tx.sl_hn = 0;
                    tx.sl_hold = w;
                }
                x = tx.sl_hold;
                break;
            case 3:                                                      /* buzz: a square through the noise */
                x = (tx.sl_ph & 0x80000000u ? 24000 : -24000) + (w >> 1);
                tx.sl_ph += tx.sl_inc;
                break;
            case 4:                                                      /* scream: a high tone torn by the noise */
                x = tx_sin(tx.sl_ph);
                tx.sl_ph += tx.sl_inc + (uint32_t)(w * 4000);
                break;
            default: x = 0; break;                                       /* a gap */
            }
            y = ab_softclip(x * tx.sl_drv);
            tx.sl_f[0] += ((y - tx.sl_f[0]) * tx.sl_k) >> 14;
            y = tx.sl_f[0];
            e = tx.sl_amp;                                               /* 1.5 ms in and out: cuts, not clicks */
            if (tx.sl_len - left < 64u)
                e = (e * (int32_t)(tx.sl_len - left)) >> 6;
            else if (left < 64u)
                e = (e * (int32_t)left) >> 6;
            y = (y * e) >> 15;
            tx.lp[0][0] += ((y - tx.lp[0][0]) * ok) >> 14;
            y = (tx.lp[0][0] * (g0 + (((g1 - g0) * (int32_t)i) >> 5))) >> 15;
            bl[i] += (y * tx.sl_gl) >> 15;
            br[i] += (y * tx.sl_gr) >> 15;
        }
    }
}

/* ---------------------------------------------------------------- LOOP --- */
#define LP_N 2048u                     /* 46 ms */
static int16_t ab_loop[LP_N] AB_POOL;
static struct {
    uint32_t w;                        /* samples written */
    int32_t d, d_tgt;                  /* the loop's extra length, samples Q8 (it glides) */
    uint32_t d_hold;
    int32_t lp, bp, f;                 /* its filter (SVF, as a voice's) */
    int32_t env, dc;                   /* the limiter's follower; the DC blocker (Q8) */
    int32_t g;                         /* the amount, smoothed */
} lo;

/* the loop's return into bl / br: what came out AB_BLOCK + d samples ago, through the filter, limited */
static __attribute__((noinline)) void loop_in(int32_t *bl, int32_t *br, uint32_t n, int32_t f_t, int32_t damp,
                                              uint32_t ftype)
{
    uint32_t i;
    int32_t g0 = lo.g, amt = ab.p[P_LOOP], g1 = amt * amt * 52 / 10;   /* 100: x 1.6 (Q15: 52000); past ~60 it runs away */
    lo.g = g1;
    if (!lo.d_hold--) {                                 /* the howl hunts: a new length every few seconds */
        lo.d_tgt = tx_rnd(90, 1100) << 8;
        lo.d_hold = (uint32_t)tx_rnd((int32_t)TX_BLK_MS(2500), (int32_t)TX_BLK_MS(9000));
    }
    lo.d += (lo.d_tgt - lo.d) >> 6;
    lo.f += (f_t - lo.f) >> 1;
    for (i = 0; i < n; i++) {
        uint32_t rp = lo.w + i - AB_BLOCK - (uint32_t)(lo.d >> 8), f2;
        int32_t a = ab_loop[rp & (LP_N - 1u)], b = ab_loop[(rp - 1u) & (LP_N - 1u)];
        int32_t x = a + (((b - a) * (lo.d & 255)) >> 8), hp = 0, y, m;
        x = ab_clamp(x, -65535, 65535);
        for (f2 = 0; f2 < 2u; f2++) {
            lo.lp += (lo.f * lo.bp) >> 14;
            hp = ab_clamp(x - lo.lp - ((damp * lo.bp) >> 14), -131071, 131071);
            lo.bp = ab_clamp(lo.bp + ((lo.f * hp) >> 14), -65535, 65535);
            lo.lp = ab_clamp(lo.lp, -65535, 65535);
        }
        y = ftype == F_LP ? lo.lp : ftype == F_BP ? lo.bp : ab_clamp(hp, -65535, 65535);
        y = ((y >> 1) * (g0 + (((g1 - g0) * (int32_t)i) >> 5))) >> 14;
        m = y < 0 ? -y : y;                             /* the limiter: fast down, slow back */
        lo.env += m > lo.env ? (m - lo.env) >> 3 : -((lo.env - m) >> 11);
        if (lo.env > 16000)
            y = ab_clamp(y, -131071, 131071) * 16000 / lo.env;
        y = ab_softclip(y);
        bl[i] += y;
        br[i] += y;
    }
}
/* the output into the loop (mono, DC-blocked) */
static inline void loop_out(int32_t L, int32_t R)
{
    int32_t x = (L + R) >> 1;
    x -= lo.dc >> 8;
    lo.dc += (x * 256 - lo.dc) >> 11;
    ab_loop[lo.w++ & (LP_N - 1u)] = (int16_t)ab_clamp(x, -32767, 32767);
}

/* ---------------------------------------------------------------- MASTER TAPE --- */
#define TP_N 2048u                     /* 46 ms of each channel */
static int16_t ab_tape[2][TP_N] AB_POOL;
static struct {
    uint32_t w;
    uint32_t wow_ph, flt_ph;
    int32_t wow_rnd, flt_rnd, x, d;    /* the wander of each; x: on the tape (4096) or straight (0), fading; d: the delay */
    int32_t lp[2][2], dc[2];
    int32_t hiss[2][2], crk;
    uint32_t drop_n, drop_len;         /* a dropout: samples left, its length */
    int32_t drop_d, gain;              /* its depth; the gain now (Q15) */
} tp;

static __attribute__((noinline)) void tape_block(int32_t *bl, int32_t *br, uint32_t n)
{
    int32_t sat = ab.p[P_TSAT], wob = ab.p[P_TWOB], ton = ab.p[P_TTONE], dmg = ab.p[P_TDMG];
    int32_t sg = 256 + sat * 8, sc = 32768 * 100 / (100 + sat * 2);   /* SATURATE: x1 .. x4.1 in, back down out */
    int32_t tk = ton ? tx_lpk(122 - ton * 32 / 100) : 16384;          /* TONE: 14 kHz .. 2.3 kHz */
    int32_t base, depth, fdep, xt = wob ? 4096 : 0, d0, d1;
    uint32_t i;
    if (!sat && !wob && !ton && !dmg && !tp.x && !tp.drop_n)
        return;
    tp.wow_ph += 1700000u + (uint32_t)(tp.wow_rnd * 4);      /* ~0.55 Hz, drifting */
    tp.flt_ph += 28000000u + (uint32_t)(tp.flt_rnd * 64);    /* ~9 Hz */
    tp.wow_rnd += (((int32_t)(tx_rand() >> 16) - 32768) - tp.wow_rnd) >> 6;
    tp.flt_rnd += (((int32_t)(tx_rand() >> 16) - 32768) - tp.flt_rnd) >> 3;
    depth = wob * wob / 6;                                    /* wow: 100 = +-4.7 ms */
    fdep = wob / 2;                                           /* flutter: 100 = +-0.15 ms */
    base = 300 << 8;                                          /* 6.8 ms behind (samples, Q8) */
    d0 = tp.d ? tp.d : base;
    d1 = base + ((tx_sin(tp.wow_ph) * depth) >> 10) + ((tx_sin(tp.flt_ph) * fdep) >> 10);
    tp.d = d1;
    for (i = 0; i < n; i++) {
        int32_t L = bl[i], R = br[i];
        if (tp.x || xt) {                                     /* WOBBLE: read the tape a little early or late */
            int32_t d = d0 + (((d1 - d0) * (int32_t)i) >> 5);
            uint32_t rp = tp.w - (uint32_t)(d >> 8), c;
            int32_t fr = d & 255;
            tp.x += xt > tp.x ? 2 : xt < tp.x ? -2 : 0;     /* 46 ms between straight and the tape */
            ab_tape[0][tp.w & (TP_N - 1u)] = (int16_t)ab_clamp(L >> 1, -32767, 32767);   /* (half: room) */
            ab_tape[1][tp.w & (TP_N - 1u)] = (int16_t)ab_clamp(R >> 1, -32767, 32767);
            tp.w++;
            for (c = 0; c < 2u; c++) {
                int32_t a = ab_tape[c][rp & (TP_N - 1u)], b = ab_tape[c][(rp - 1u) & (TP_N - 1u)];
                int32_t y = (a + (((b - a) * fr) >> 8)) * 2, *v = c ? &R : &L;
                *v += (ab_clamp(y - *v, -131071, 131071) * tp.x) >> 12;
            }
        }
        if (sat) {                                            /* SATURATE: compression, soft round top */
            L = (ab_softclip((ab_clamp(L, -65535, 65535) * sg) >> 8) * sc) >> 15;
            R = (ab_softclip((ab_clamp(R, -65535, 65535) * sg) >> 8) * sc) >> 15;
        }
        if (ton) {                                            /* TONE: worn, two poles */
            tp.lp[0][0] += ((L - tp.lp[0][0]) * tk) >> 14;
            tp.lp[0][1] += ((tp.lp[0][0] - tp.lp[0][1]) * tk) >> 14;
            tp.lp[1][0] += ((R - tp.lp[1][0]) * tk) >> 14;
            tp.lp[1][1] += ((tp.lp[1][0] - tp.lp[1][1]) * tk) >> 14;
            L = tp.lp[0][1];
            R = tp.lp[1][1];
        }
        if (dmg || tp.drop_n) {                               /* DAMAGE */
            uint32_t r = tx_rand();
            int32_t tg = 32767, h;
            if (tp.drop_n) {                                  /* a dropout: down, held, back */
                uint32_t at = tp.drop_len - tp.drop_n;
                tg = 32767 - tp.drop_d;
                if (at < 220u)
                    tg = 32767 - (int32_t)((tp.drop_d * (int32_t)at) / 220);
                else if (tp.drop_n < 440u)
                    tg = 32767 - (int32_t)((tp.drop_d * (int32_t)tp.drop_n) / 440);
                tp.drop_n--;
            } else if ((r & 0xFFFFFFu) < (uint32_t)(dmg * dmg) / 52u) {  /* 100: about one every 2 s */
                tp.drop_len = tp.drop_n = 880u + (r >> 20) * 4u;          /* 20 .. 390 ms */
                tp.drop_d = 18000 + (int32_t)((r >> 8) & 0x3FFFu);       /* -6 .. -30 dB */
            }
            tp.gain = tg;
            L = (L * tp.gain) >> 15;
            R = (R * tp.gain) >> 15;
            {                                                 /* hiss: bright (a first difference), quiet */
                uint32_t q = tx_rand(), c;
                for (c = 0; c < 2u; c++) {
                    h = (int32_t)(int16_t)(c ? q >> 16 : q & 0xFFFFu);
                    tp.hiss[c][0] = h - (tp.hiss[c][1] >> 1);
                    tp.hiss[c][1] = h;
                }
            }
            if ((r >> 20) < (uint32_t)dmg / 25u)              /* crinkle: tiny clicks, ~40 a second at 100 */
                tp.crk = (int32_t)(r & 0x400u ? 2500 : -2500) * dmg / 100;
            tp.crk -= tp.crk >> 3;
            L += ((tp.hiss[0][0] * dmg * dmg) >> 19) + tp.crk;   /* 100: about -32 dB */
            R += ((tp.hiss[1][0] * dmg * dmg) >> 19) + tp.crk;
        }
        bl[i] = L;
        br[i] = R;
    }
}

/* everything above back to silence (dsp_init) */
static void fx3_init(void)
{
    uint32_t i;
    uint8_t *z;
    z = (uint8_t *)&tx; for (i = 0; i < sizeof tx; i++) z[i] = 0;
    z = (uint8_t *)&lo; for (i = 0; i < sizeof lo; i++) z[i] = 0;
    z = (uint8_t *)&tp; for (i = 0; i < sizeof tp; i++) z[i] = 0;
    for (i = 0; i < LP_N; i++)
        ab_loop[i] = 0;
    for (i = 0; i < 2u * TP_N; i++)
        ab_tape[i / TP_N][i % TP_N] = 0;
    tx_rng = 0x2545F491u;
}
