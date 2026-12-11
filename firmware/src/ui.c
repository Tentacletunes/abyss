/* ABYSS user interface: pages of up to seven parameters on the seven encoders, one value large, three small, a
 * decorative waveform. Big type, few things on screen, one accent colour.
 *
 * Controls (matrix ids from felucca-bsp fm1_input.h; the printed labels as Felucca measured them):
 *   K1..K4, SELECT, ALGORITHM, PRESETS   the page's seven parameters, in that order
 *   MASTER pot                            output level
 *   HOME   MAIN (again: CROSS -> SHAPE -> LEVELS -> MAIN)     ENV   envelope        EDIT  FILTER
 *   LFO    LFO 1 -> LFO 2 -> RANDOM -> ENV MOD                 FX    DRIVE -> DELAY 1 -> DELAY 2 -> DELAYS    SAVE  PRESETS
 *   GLO    performance mode: the last touched value, huge
 *   PLAY   DRONE on / off: the voice sounds without a key
 *   REC    TAP: held, it plays the current note (APTBS's tap pad)
 *   OCT- / OCT+  octave of the keys (both: back to 0)
 *   keys   F3..G5, mono, last note wins; USB MIDI notes on any channel too */

/* ------------------------------------------------------------- palette --- */
/* v1.1: black, white, magenta and cyan (the neon screens) */
#define C_BG 0u
#define C_INK RGB(0xF2, 0xF0, 0xF8)
#define C_DIM RGB(0x7C, 0x78, 0x90)
#define C_RULE RGB(0x2A, 0x28, 0x38)
#define C_ACC RGB(0xFF, 0x2B, 0xD6)       /* magenta: the accent */

#define MX 14                             /* side margin */

/* ------------------------------------------------------------- pages --- */
/* One topic a page, four parameters on K1..K4. HOME steps through the pages, SELECT turns through them; the left
 * knobs keep one job each everywhere: SELECT the page, ALGORITHM the filter, PRESETS (Milestone 5) the presets */
enum { PG_OSC1, PG_OSC2, PG_OSC3, PG_NOISE, PG_TEXTURE, PG_CROSS, PG_FILTER, PG_ENV, PG_DRIVE, PG_DLY1, PG_DLY2, PG_DLYS,
       PG_REVERB, PG_CHAIN, PG_TAPE, PG_LFO1, PG_LFO2, PG_RAND, PG_ENVMOD, PG_VOICE, PG_MIX, PG_OUT, PG_PRESET, PG_MIDI,
       PG_COUNT };   /* (MIDI: outside the round, EDIT) */
#define PG_CYCLE PG_PRESET                /* HOME and SELECT go round the pages before this one */
typedef struct {
    const char *tag;                      /* the page's name, top right */
    int8_t slot[4];                       /* K1 K2 K3 K4 -> parameter, -1 none */
    const char *later;                    /* not built yet: what the page says */
} page_t;
#define NONE4 {-1, -1, -1, -1}
static const page_t PAGES[PG_COUNT] = {
    [PG_OSC1] = {"OSC 1", {P_OSC1, P_WAVE1, P_LVL1, P_SUB}, 0},
    [PG_OSC2] = {"OSC 2", {P_OSC2, P_WAVE2, P_LVL2, P_DETUNE}, 0},
    [PG_OSC3] = {"OSC 3", {P_OSC3, P_WAVE3, P_LVL3, P_PW}, 0},
    [PG_NOISE] = {"NOISE", {P_NOISE, P_NTYPE, P_CHAOS, -1}, 0},
    [PG_TEXTURE] = {"TEXTURE", {P_TXTYPE, P_TXMOT, P_TXTONE, P_TXLVL}, 0},
    [PG_CROSS] = {"CROSS", {P_FM, P_XMOD, P_RING, P_SYNC}, 0},
    [PG_FILTER] = {"FILTER", {P_CUTOFF, P_RES, P_ENVF, P_FTYPE}, 0},
    [PG_ENV] = {"ENVELOPE", {P_ATK, P_DEC, P_SUS, P_REL}, 0},
    [PG_DRIVE] = {"DRIVE", {P_DTYPE, P_DRIVE, P_DTONE, P_DMIX}, 0},
    [PG_DLY1] = {"DELAY 1", {P_T1, P_FB1, P_MOD1, P_PAN1}, 0},
    [PG_DLY2] = {"DELAY 2", {P_T2, P_FB2, P_MOD2, P_PAN2}, 0},
    [PG_DLYS] = {"DELAYS", {P_WET, P_XFB, P_DLTONE, P_DMODE}, 0},
    [PG_REVERB] = {"REVERB", {P_RSIZE, P_RTONE, P_RMOD, P_RMIX}, 0},
    [PG_CHAIN] = {"FX CHAIN", {P_FXORDER, P_RSHIM, -1, -1}, 0},
    [PG_TAPE] = {"TAPE", {P_TSAT, P_TWOB, P_TTONE, P_TDMG}, 0},
    [PG_LFO1] = {"LFO 1", {P_L1RATE, P_L1DEPTH, P_L1WAVE, P_L1DEST}, 0},
    [PG_LFO2] = {"LFO 2", {P_L2RATE, P_L2DEPTH, P_L2WAVE, P_L2DEST}, 0},
    [PG_RAND] = {"RANDOM", {P_RRATE, P_RDEPTH, P_RSMOOTH, P_RDEST}, 0},
    [PG_ENVMOD] = {"ENV MOD", {P_EDEST, P_EAMT, P_VELS, -1}, 0},
    [PG_VOICE] = {"VOICE", {P_VOICES, P_VSPREAD, P_GLIDE, -1}, 0},
    [PG_MIX] = {"MIX", {P_OSCLVL, P_NOISE, P_TXLVL, P_LOOP}, 0},
    [PG_OUT] = {"OUTPUT", {P_WIDTH, -1, -1, -1}, 0},
    [PG_MIDI] = {"MIDI", {P_MIDICH, P_BEND, P_CLOCK, P_CCOUT}, 0},
    [PG_PRESET] = {"PRESETS", NONE4, 0},   /* (its own drawing: the sound's name, SAVE TO) */
};

#define FOCUS_PRESET 100                  /* the big value shows the sound's name (PRESETS was turned) */
/* presets.c */
#define PR_USER 10u
static uint32_t pr_count(void);
static uint32_t pr_entry(uint32_t i);
static void pr_name(uint32_t e, char *b);
static void pr_apply(uint32_t e);
static int pr_save(uint32_t k, const int16_t *p);
static uint16_t pr_used(void);
static void set_mark(void);

/* matrix button ids (Felucca panel.c PANEL_DEFAULT, measured on hardware) */
enum { BT_OCTDN = 0, BT_OCTUP = 1, BT_FX = 2, BT_SCL = 3, BT_ENV = 4, BT_LFO = 5, BT_EDIT = 6, BT_GLO = 7,
       BT_HOME = 8, BT_SAVE = 9, BT_ARP = 10, BT_SEQ = 11, BT_PLAY = 12, BT_REC = 13 };
/* matrix encoders: SELECT 0, ALGORITHM 1, K1..K4 2..5, PRESETS 6 */
enum { EN_SELECT = 0, EN_ALGO = 1, EN_K1 = 2, EN_PRESETS = 6 };

static struct {
    uint8_t page, perf;
    int8_t focus[PG_COUNT];               /* the parameter shown large on each page */
    int8_t octave;
    uint32_t enc_ms[FM1_NENC];            /* last click: acceleration */
    uint32_t touched_ms;                  /* last value change (performance mode's highlight) */
    uint32_t keys;                        /* the note keys as last seen */
    uint8_t stack[16], nstack;            /* held notes, the last one sounds */
    uint8_t tap;                          /* REC held */
    uint8_t sus;                          /* sustain pedal down */
    uint32_t sus_bits[4];                 /* notes let go while it was down */
    uint8_t full;                         /* redraw and send everything */
    char sig[3][48];                      /* what each band last showed */
    uint32_t frames;
    uint8_t live;                         /* the main loop runs: the keys are read */
    uint32_t pr_cur;                      /* the sound loaded: an index in the PRESETS knob's list */
    uint8_t pr_edited;                    /* a knob moved since it loaded */
    uint8_t pr_slot;                      /* PRESETS page: the user slot SAVE stores in */
    uint32_t msg_ms;                      /* "SAVED": until when */
    int8_t msg_ok;
    int32_t wave_gain;                    /* waveform display gain, Q8 */
    uint32_t vage[AB_NV], vclock;         /* VOICES 2..4: when each voice was started */
    uint8_t nv;                           /* VOICES as last seen (a change lets every voice go) */
    uint32_t ck_ms[32], ck_n, ck_last;    /* MIDI clock: the last ticks' times */
    uint32_t edit_ms;                     /* a value turned: shown big until then */
    uint32_t glitch_ms;                   /* a knob turned: the screen glitches until then */
    int32_t lvl;                          /* the sound's level, 0..255: the art breathes with it */
    int32_t midi_act;                     /* MIDI coming in: the MIDI page's pins light */
    uint8_t view;                         /* what the body showed last frame (a change clears it) */
} ui;

/* ------------------------------------------------------------- notes --- */
static void voice_update(uint32_t retrig)
{
    if (ui.nstack) {
        ab.note = ui.stack[ui.nstack - 1u];
        if (retrig)
            ab.trig++;
        ab.gate = 1;
    } else {
        ab.gate = ui.tap;
    }
}
/* VOICES 2..4: a note gets the voice already on it, else the one let go longest ago, else the oldest */
static uint32_t nvoices(void) { return ab.p[P_VOICES] < 2 ? 1u : ab.p[P_VOICES] > (int)AB_NV ? AB_NV : (uint32_t)ab.p[P_VOICES]; }
static void poly_on(uint32_t n)
{
    uint32_t k, nv = nvoices(), best = AB_NV, bage = 0;
    for (k = 0; k < nv && best == AB_NV; k++)
        if (ab.vgate[k] && ab.vnote[k] == n)
            best = k;
    if (best == AB_NV) {                                   /* free: the one let go longest ago */
        for (k = 0; k < nv; k++)
            if (!ab.vgate[k] && (best == AB_NV || ui.vage[k] < bage)) {
                best = k;
                bage = ui.vage[k];
            }
    }
    if (best == AB_NV)                                     /* all held: the oldest note gives way */
        for (k = 0; k < nv; k++)
            if (best == AB_NV || ui.vage[k] < bage) {
                best = k;
                bage = ui.vage[k];
            }
    ab.vnote[best] = (uint8_t)n;
    ab.vvel[best] = ab.vel;
    ab.vtrig[best]++;
    ab.vgate[best] = 1;
    ab.vused |= (uint8_t)(1u << best);
    ab.vlead = (uint8_t)best;
    ab.note = (uint8_t)n;
    ui.vage[best] = ++ui.vclock;
}
static void poly_off(uint32_t n)
{
    uint32_t k;
    for (k = 0; k < AB_NV; k++)
        if (ab.vgate[k] && ab.vnote[k] == n) {
            ab.vgate[k] = 0;
            ui.vage[k] = ++ui.vclock;
        }
}
static void poly_all_off(void)
{
    uint32_t k;
    for (k = 0; k < AB_NV; k++)
        ab.vgate[k] = 0;
}
/* DRONE: a key toggles its note: on into a free voice (none free: nothing - let one go first), on again: off */
static void drone_toggle(uint32_t n)
{
    uint32_t k, nv = nvoices();
    if (nv == 1u) {
        if (ab.note == n && !ab.dsil)
            ab.dsil = 1;                           /* the same key: off */
        else {
            ab.note = (uint8_t)n;
            ab.trig++;
            ab.dsil = 0;
        }
        return;
    }
    for (k = 0; k < nv; k++)                       /* already on: off */
        if (((ab.dlatch >> k) & 1u) && ab.vnote[k] == n) {
            ab.dlatch &= (uint8_t)~(1u << k);
            ui.vage[k] = ++ui.vclock;
            if (!ab.dlatch)
                ab.dsil = 1;
            return;
        }
    for (k = 0; k < nv; k++)                       /* a free voice: the one let go longest ago */
        if (!((ab.dlatch >> k) & 1u) && !ab.vgate[k])
            break;
    if (k == nv)
        return;                                    /* all taken */
    {
        uint32_t j, best = k;
        for (j = k + 1u; j < nv; j++)
            if (!((ab.dlatch >> j) & 1u) && !ab.vgate[j] && ui.vage[j] < ui.vage[best])
                best = j;
        k = best;
    }
    ab.vnote[k] = (uint8_t)n;
    ab.vvel[k] = ab.vel;
    ab.vtrig[k]++;
    ab.vused |= (uint8_t)(1u << k);
    ab.vlead = (uint8_t)k;
    ab.note = (uint8_t)n;
    ab.dlatch |= (uint8_t)(1u << k);
    ab.dsil = 0;
    ui.vage[k] = ++ui.vclock;
}
static void note_on(uint32_t n)
{
    uint32_t i, j;
    if (ab.drone) {
        drone_toggle(n);
        return;
    }
    for (i = j = 0; i < ui.nstack; i++)            /* (again: to the top) */
        if (ui.stack[i] != n)
            ui.stack[j++] = ui.stack[i];
    ui.nstack = (uint8_t)j;
    if (ui.nstack == sizeof ui.stack) {            /* full: forget the oldest */
        for (i = 1; i < ui.nstack; i++)
            ui.stack[i - 1u] = ui.stack[i];
        ui.nstack--;
    }
    ui.stack[ui.nstack++] = (uint8_t)n;
    if (nvoices() > 1u)
        poly_on(n);
    else
        voice_update(1);
}
static void note_release(uint32_t n);
static void note_off(uint32_t n)                /* (sustain pedal down: kept until it comes up) */
{
    if (ui.sus && n < 128u) {
        ui.sus_bits[n >> 5] |= 1u << (n & 31u);
        return;
    }
    note_release(n);
}
static void note_release(uint32_t n)
{
    uint32_t i, j, top = ui.nstack && ui.stack[ui.nstack - 1u] == n;
    for (i = j = 0; i < ui.nstack; i++)
        if (ui.stack[i] != n)
            ui.stack[j++] = ui.stack[i];
    ui.nstack = (uint8_t)j;
    if (nvoices() > 1u)
        poly_off(n);
    else if (top)
        voice_update(0);                           /* legato back to the note still held */
}
static uint32_t key_note(uint32_t k) { return 53u + k + (uint32_t)(ui.octave * 12); }   /* key 0 = F3 */

/* ------------------------------------------------------------- input --- */
/* every parameter's own CC (v1.1; the old ones kept: 1, 5, 70-74, 91). CC OUT sends a knob's turn on it */
static const uint8_t CC_MAP[][2] = {
    {1, P_L1DEPTH}, {5, P_GLIDE},
    {20, P_OSC1}, {21, P_WAVE1}, {22, P_LVL1}, {23, P_SUB}, {24, P_OSC2}, {25, P_WAVE2}, {26, P_LVL2}, {27, P_DETUNE},
    {28, P_OSC3}, {29, P_WAVE3}, {30, P_LVL3}, {31, P_PW},
    {46, P_L1RATE}, {47, P_L1WAVE}, {48, P_L1DEST}, {49, P_L2RATE}, {50, P_L2DEPTH}, {51, P_L2WAVE}, {52, P_L2DEST},
    {53, P_RRATE}, {54, P_RDEPTH}, {55, P_RSMOOTH}, {56, P_RDEST}, {57, P_EDEST}, {58, P_EAMT}, {59, P_VELS},
    {60, P_VOICES}, {61, P_VSPREAD}, {62, P_WIDTH},
    {70, P_DRIVE}, {71, P_RES}, {72, P_REL}, {73, P_ATK}, {74, P_CUTOFF},
    {75, P_NOISE}, {76, P_NTYPE}, {77, P_CHAOS}, {78, P_MIX}, {79, P_FM}, {80, P_XMOD}, {81, P_RING}, {82, P_SYNC},
    {83, P_ENVF}, {84, P_FTYPE}, {85, P_DEC}, {86, P_SUS}, {87, P_DTYPE}, {88, P_DTONE}, {89, P_DMIX},
    {91, P_WET},
    {102, P_T1}, {103, P_FB1}, {104, P_MOD1}, {105, P_PAN1}, {106, P_T2}, {107, P_FB2}, {108, P_MOD2}, {109, P_PAN2},
    {110, P_XFB}, {111, P_DLTONE}, {112, P_DMODE},
    {113, P_RSIZE}, {114, P_RTONE}, {115, P_RMOD}, {116, P_RMIX}, {117, P_RSHIM}, {118, P_FXORDER},
    {35, P_OSCLVL}, {36, P_TXTYPE}, {37, P_TXMOT}, {38, P_TXTONE}, {39, P_TXLVL}, {40, P_LOOP},   /* v1.3 */
    {41, P_TSAT}, {42, P_TWOB}, {43, P_TTONE}, {44, P_TDMG},
};
#define CC_N (sizeof CC_MAP / sizeof CC_MAP[0])
static int32_t cc_param(uint32_t cc)
{
    uint32_t i;
    for (i = 0; i < CC_N; i++)
        if (CC_MAP[i][0] == cc)
            return CC_MAP[i][1];
    return -1;
}
static void cc_send(int32_t pi)                    /* CC OUT: the value as 0..127, on the MIDI CHANNEL (OMNI: 1) */
{
    const ab_param_t *p = &AB_P[pi];
    uint32_t i, ch = ab.p[P_MIDICH] ? (uint32_t)ab.p[P_MIDICH] - 1u : 0u, v;
    if (!ab.p[P_CCOUT])
        return;
    for (i = 0; i < CC_N; i++)
        if (CC_MAP[i][1] == pi)
            break;
    if (i == CC_N)
        return;
    v = (uint32_t)(((ab.p[pi] - p->min) * 127 + (p->max - p->min) / 2) / (p->max - p->min));
    midi_out_event(0x0Bu | (0xB0u | ch) << 8 | (uint32_t)CC_MAP[i][0] << 16 | (v & 0x7Fu) << 24);
}

static void param_step(int32_t pi, int32_t d)
{
    const ab_param_t *p = &AB_P[pi];
    int32_t v = ab.p[pi] + d;
    ab.p[pi] = (int16_t)(v < p->min ? p->min : v > p->max ? p->max : v);
    ui.touched_ms = fm1_ms;
    if (ab_is_setting((uint32_t)pi))
        set_mark();                                /* (MIDI CH, BEND: kept over a power-off) */
    else {
        ui.pr_edited = 1;
        cc_send(pi);
    }
}

static void page_go(uint32_t pg)
{
    ui.page = (uint8_t)pg;
}

static void button(uint32_t b)
{
    switch (b) {
    case BT_HOME: page_go(ui.page + 1u >= PG_CYCLE ? 0u : ui.page + 1u); break;   /* the next page, round */
    case BT_ENV: page_go(PG_ENV); break;
    case BT_EDIT: page_go(ui.page == PG_FILTER ? PG_MIDI : PG_FILTER); break;   /* FILTER -> MIDI (settings) */
    case BT_LFO:                                   /* LFO 1 -> LFO 2 -> RANDOM -> ENV MOD */
        page_go(ui.page == PG_LFO1 ? PG_LFO2 : ui.page == PG_LFO2 ? PG_RAND : ui.page == PG_RAND ? PG_ENVMOD : PG_LFO1);
        break;
    case BT_FX:                                    /* DRIVE -> DELAY 1 -> DELAY 2 -> DELAYS -> REVERB -> FX CHAIN -> TAPE */
        page_go(ui.page >= PG_DRIVE && ui.page < PG_TAPE ? ui.page + 1u : PG_DRIVE);
        break;
    case BT_SAVE:                                  /* PRESETS; on it, SAVE stores the sound in the slot chosen */
        if (ui.page != PG_PRESET) {
            page_go(PG_PRESET);
            break;
        }
        ui.msg_ok = (int8_t)(pr_save(ui.pr_slot, ab.p) == 0);
        ui.msg_ms = fm1_ms + 1500u;
        if (ui.msg_ok) {                           /* the sound is now that user slot */
            uint32_t i;
            for (i = 0; i < pr_count(); i++)
                if (pr_entry(i) == 100u + ui.pr_slot)
                    ui.pr_cur = i;
            ui.pr_edited = 0;
            set_mark();
        }
        break;
    case BT_GLO: ui.perf ^= 1u; ui.full = 1; break;
    case BT_PLAY:                                  /* DRONE: what was played keeps sounding; keys toggle notes */
        if (ab.drone && nvoices() > 1u)            /* (off: PLAY again brings back the notes chosen) */
            ab.vused = ab.dsil ? 0u : ab.dlatch ? ab.dlatch : ab.vused;
        ab.drone ^= 1u;
        ab.dsil = 0;
        ab.dlatch = ab.drone && nvoices() > 1u ? (uint8_t)(ab.vused & ((1u << nvoices()) - 1u)) : 0u;
        if (!ab.drone && nvoices() == 1u)
            voice_update(0);
        break;
    case BT_REC:
        ui.tap = 1;
        if (nvoices() > 1u)
            poly_on(ab.note);
        else {
            ab.trig++;
            voice_update(0);
        }
        break;
    case BT_OCTDN:
    case BT_OCTUP: {
        uint32_t both = (fm1_in.buttons & 3u) == 3u;
        int32_t o = both ? 0 : ui.octave + (b == BT_OCTUP ? 1 : -1);
        ui.octave = (int8_t)(o < -3 ? -3 : o > 3 ? 3 : o);
        break;
    }
    }
}

/* a CC (0..127) onto parameter pi's whole range */
static void cc_set(int32_t pi, uint32_t v)
{
    const ab_param_t *p;
    if (pi < 0)
        return;
    p = &AB_P[pi];
    ab.p[pi] = (int16_t)(p->min + ((int32_t)v * (p->max - p->min) + 63) / 127);
    if (!ab_is_setting((uint32_t)pi))
        ui.pr_edited = 1;
}

/* MIDI in, USB and the TRS jack alike (one queue, bsp usb.c). On the MIDI CHANNEL set on OUTPUT (OMNI: any):
 *   notes with velocity, sustain pedal (CC 64), pitch bend (BEND range), program change = preset 1..
 *   CC 1 LFO 1 depth, 16-19 the shown page's K1-K4, 70 drive, 71 resonance, 72 release, 73 attack, 74 cutoff,
 *   91 wet/dry, 120 / 123 all off */
static void midi_poll(void)
{
    if (midi_in_overflow) {                        /* a broken stream: drop it, silence its notes */
        mi_r = mi_w;
        midi_in_overflow = 0;
        ui.nstack = 0;
        ui.sus = 0;
        voice_update(0);
        poly_all_off();
        return;
    }
    while (mi_r != mi_w) {
        uint32_t pkt = midi_in_q[mi_r % MQ], st = (pkt >> 8) & 0xF0u, ch = (pkt >> 8) & 0x0Fu;
        uint32_t d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24 & 0x7Fu, t = midi_in_ms[mi_r % MQ];
        mi_r++;
        if (((pkt >> 8) & 0xFFu) == 0xF8u) {       /* MIDI clock, 24 a beat: the tempo over the last beat */
            ui.ck_ms[ui.ck_n++ & 31u] = t;
            ui.ck_last = t;
            if (ui.ck_n > 24u) {
                uint32_t dt = t - ui.ck_ms[(ui.ck_n - 25u) & 31u], q;
                if (dt >= 100u && dt <= 3000u) {   /* 20 .. 600 BPM */
                    q = dt * AB_FS / 1000u;
                    ab.spq = ab.spq && (q > ab.spq ? q - ab.spq : ab.spq - q) < ab.spq / 8u ? (ab.spq * 3u + q) / 4u : q;
                }
            }
            continue;
        }
        if (((pkt >> 8) & 0xFFu) == 0xFAu) {       /* START: the LFOs from the top */
            ab.clk_start++;
            continue;
        }
        if (st < 0x80u || st == 0xF0u || (ab.p[P_MIDICH] && ch != (uint32_t)ab.p[P_MIDICH] - 1u))
            continue;
        ui.midi_act = 50;
        switch (st) {
        case 0x90u:
            if (d2) {
                ab.vel = (uint8_t)d2;
                note_on(d1);
                break;
            }
            /* fall through: velocity 0 is a note off */
        case 0x80u:
            note_off(d1);
            break;
        case 0xE0u: {                              /* pitch bend, +-BEND semitones */
            int32_t b = (int32_t)(d1 | d2 << 7) - 8192;
            ab.bend = (int16_t)(b * ab.p[P_BEND] * 64 / 8192);
            break;
        }
        case 0xC0u:                                /* program change: preset d1 + 1 */
            if (d1 < pr_count()) {
                ui.pr_cur = d1;
                pr_apply(pr_entry(d1));
                ui.pr_edited = 0;
                set_mark();
            }
            break;
        case 0xB0u:
            switch (d1) {
            case 16u: case 17u: case 18u: case 19u:
                cc_set(PAGES[ui.page].slot[d1 - 16u], d2);
                break;
            case 64u:                              /* sustain pedal */
                if (d2 >= 64u)
                    ui.sus = 1;
                else if (ui.sus) {
                    uint32_t n;
                    ui.sus = 0;
                    for (n = 0; n < 128u; n++)
                        if ((ui.sus_bits[n >> 5] >> (n & 31u)) & 1u)
                            note_off(n);
                    ui.sus_bits[0] = ui.sus_bits[1] = ui.sus_bits[2] = ui.sus_bits[3] = 0;
                }
                break;
            case 120u: case 123u:                  /* all sound / notes off */
                ui.nstack = 0;
                ui.sus = 0;
                ui.sus_bits[0] = ui.sus_bits[1] = ui.sus_bits[2] = ui.sus_bits[3] = 0;
                voice_update(0);
                poly_all_off();
                break;
            default:
                cc_set(cc_param(d1), d2);
                break;
            }
            break;
        }
    }
}

static void ui_poll(void)                      /* keys, buttons, knobs, MIDI: often, also while the screen sends */
{
    uint32_t i, keys = fm1_in.notes, d = keys ^ ui.keys, rel = 0, pressed;
    for (i = 0; d && i < 27u; i++)
        if ((d >> i) & 1u) {
            if ((keys >> i) & 1u) {
                ab.vel = 100;                      /* (the keys: no velocity) */
                note_on(key_note(i));
            }
            else
                note_off(key_note(i));
        }
    ui.keys = keys;
    pressed = fm1_input_edges(&rel);
    for (i = 0; i < 14u; i++)
        if ((pressed >> i) & 1u)
            button(i);
    if (((rel >> BT_REC) & 1u) && ui.tap) {
        ui.tap = 0;
        if (nvoices() > 1u)
            poly_off(ab.note);
        else
            voice_update(0);
    }
    if (nvoices() != ui.nv) {                      /* VOICES changed (a knob, a preset): every voice let go */
        ui.nv = (uint8_t)nvoices();
        poly_all_off();
        ab.dlatch &= (uint8_t)((1u << ui.nv) - 1u);
        ab.gate = 0;
        if (ui.nv == 1u)
            voice_update(0);
    }
    if (ab.spq && fm1_ms - ui.ck_last > 600u) {    /* the clock stopped: free running again */
        ab.spq = 0;
        ui.ck_n = 0;
    }
    for (i = 0; i < FM1_NENC; i++) {
        int32_t s = fm1_enc_take(i), pi;
        uint32_t now = fm1_ms, dt;
        if (!s)
            continue;
        if (i == EN_SELECT) {                      /* SELECT: the pages, one a click */
            int32_t pg = ui.page >= PG_CYCLE ? (s > 0 ? -1 : PG_CYCLE) : (int32_t)ui.page;
            pg += s > 0 ? 1 : -1;
            page_go((uint32_t)(pg < 0 ? 0 : pg >= PG_CYCLE ? PG_CYCLE - 1 : pg));
            continue;
        }
        if (i == EN_PRESETS) {                     /* PRESETS: the sounds, loaded as they come */
            int32_t c = (int32_t)ui.pr_cur + (s > 0 ? 1 : -1), n = (int32_t)pr_count();
            c = c < 0 ? 0 : c >= n ? n - 1 : c;
            if ((uint32_t)c != ui.pr_cur || ui.pr_edited) {
                ui.pr_cur = (uint32_t)c;
                pr_apply(pr_entry(ui.pr_cur));
                ui.pr_edited = 0;
                set_mark();
            }
            ui.focus[ui.page] = FOCUS_PRESET;
            ui.edit_ms = fm1_ms + 1800u;
            ui.glitch_ms = fm1_ms + 160u;
            continue;
        }
        if (ui.page == PG_PRESET && i == EN_K1) {  /* PRESETS page, K1: the slot SAVE stores in */
            int32_t k = (int32_t)ui.pr_slot + (s > 0 ? 1 : -1);
            ui.pr_slot = (uint8_t)(k < 0 ? 0 : k >= (int32_t)PR_USER ? PR_USER - 1u : (uint32_t)k);
            continue;
        }
        pi = i == EN_ALGO ? P_CUTOFF : PAGES[ui.page].slot[i - EN_K1];   /* ALGORITHM: the filter, on every page */
        if (pi < 0)
            continue;
        dt = now - ui.enc_ms[i];
        ui.enc_ms[i] = now;
        if (!AB_P[pi].fine && AB_P[pi].max - AB_P[pi].min > 40)
            s *= dt < 30u ? 4 : dt < 70u ? 2 : 1;      /* turned fast: bigger steps */
        param_step(pi, s);
        ui.focus[ui.page] = (int8_t)pi;
        ui.edit_ms = fm1_ms + 1400u;
        ui.glitch_ms = fm1_ms + 110u;
    }
    midi_poll();
}
static void gfx_poll(void)                     /* (not before the main loop: the splash is sent before the scan runs) */
{
    if (ui.live)
        ui_poll();
}

/* an LED's level: 0 dark, 1 a dim glow (it has a job), 2 lit (it is on), 3 breathing (press me) */
enum { LED_OFF, LED_DIM, LED_ON, LED_BREATH };
static void led_set(uint32_t id, uint32_t m)
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                uint8_t bit = (uint8_t)(1u << r);
                fm1_led[p] = m == LED_ON ? (uint8_t)(fm1_led[p] | bit) : (uint8_t)(fm1_led[p] & ~bit);
                fm1_led_dim[p] = m == LED_DIM ? (uint8_t)(fm1_led_dim[p] | bit) : (uint8_t)(fm1_led_dim[p] & ~bit);
                fm1_led_mid[p] = m == LED_DIM ? (uint8_t)(fm1_led_mid[p] | bit) : (uint8_t)(fm1_led_mid[p] & ~bit);
                fm1_led_breath[p] = m == LED_BREATH ? (uint8_t)(fm1_led_breath[p] | bit) : (uint8_t)(fm1_led_breath[p] & ~bit);
            }
}

/* every button with a job glows; the one whose pages are shown (PLAY: the drone, GLO, REC, an octave) is lit;
 * SAVE breathes on the PRESETS page (press it to store); the keys light while held */
static void ui_leds(void)
{
    static const uint8_t PAGE_BTN[PG_COUNT] = {
        [PG_OSC1] = BT_HOME, [PG_OSC2] = BT_HOME, [PG_OSC3] = BT_HOME, [PG_NOISE] = BT_HOME, [PG_TEXTURE] = BT_HOME,
        [PG_CROSS] = BT_HOME, [PG_FILTER] = BT_EDIT, [PG_ENV] = BT_ENV, [PG_DRIVE] = BT_FX, [PG_DLY1] = BT_FX,
        [PG_DLY2] = BT_FX, [PG_DLYS] = BT_FX, [PG_REVERB] = BT_FX, [PG_CHAIN] = BT_FX, [PG_TAPE] = BT_FX,
        [PG_LFO1] = BT_LFO, [PG_LFO2] = BT_LFO, [PG_RAND] = BT_LFO, [PG_ENVMOD] = BT_LFO, [PG_VOICE] = BT_HOME,
        [PG_MIX] = BT_HOME, [PG_OUT] = BT_HOME, [PG_PRESET] = BT_SAVE, [PG_MIDI] = BT_EDIT};
    uint32_t i;
    for (i = 0; i < 14u; i++) {
        uint32_t m = LED_DIM;
        if (i == BT_SCL || i == BT_ARP || i == BT_SEQ)
            m = LED_OFF;                           /* (no job in ABYSS) */
        else if (i == BT_SAVE)
            m = ui.page == PG_PRESET ? LED_BREATH : LED_DIM;
        else if (i == PAGE_BTN[ui.page] || (i == BT_PLAY && ab.drone) || (i == BT_GLO && ui.perf) ||
                 (i == BT_REC && ui.tap) || (i == BT_OCTUP && ui.octave > 0) || (i == BT_OCTDN && ui.octave < 0))
            m = LED_ON;
        led_set(i, m);
    }
    {                                              /* the keys: held, and in DRONE the notes still sounding */
        uint32_t lit = ui.keys;
        if (ab.drone && !ab.dsil) {
            uint32_t nv = nvoices(), k;
            for (k = 0; k < nv; k++) {
                uint32_t used = (ab.vused >> k) & 1u, n;
                int32_t key;
                if (nv > 1u && (ab.dlatch ? !((ab.dlatch >> k) & 1u) : !used && k))
                    continue;                      /* (only the voices sounding) */
                n = nv > 1u && used ? ab.vnote[k] : ab.note;
                key = (int32_t)n - 53 - ui.octave * 12;
                if (key >= 0 && key < 27)
                    lit |= 1u << key;
            }
        }
        for (i = 0; i < 27u; i++)
            led_set(14u + i, (lit >> i) & 1u ? LED_ON : LED_OFF);
    }
}

/* ------------------------------------------------------------- values as text --- */
static char *put_u(char *b, uint32_t v)
{
    char t[10];
    uint32_t n = 0;
    do { t[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}
static char *put_s(char *b, const char *s) { while (*s) *b++ = *s++; *b = 0; return b; }
static char *put_fix(char *b, uint32_t v, uint32_t scale, uint32_t dec)   /* v / scale with dec decimals */
{
    uint32_t i, f, m = 1;
    for (i = 0; i < dec; i++)
        m *= 10u;
    v = (v * m + scale / 2u) / scale;
    b = put_u(b, v / m);
    if (dec) {
        *b++ = '.';
        f = v % m;
        for (i = dec; i--;) {
            uint32_t k = 1;
            uint32_t j;
            for (j = 0; j < i; j++)
                k *= 10u;
            *b++ = (char)('0' + f / k % 10u);
        }
        *b = 0;
    }
    return b;
}
static void hz_text(char *num, char *unit, uint32_t hz10, uint32_t brief)
{
    if (hz10 >= 10000u) {                          /* kHz */
        uint32_t hz = hz10 / 10u;
        put_fix(num, hz, 1000u, brief ? (hz >= 10000u ? 1u : 2u) : (hz >= 10000u ? 1u : 2u));
        put_s(unit, brief ? "kHz" : " kHz");
    } else {
        if (brief || hz10 >= 10000u)
            put_u(num, (hz10 + 5u) / 10u);
        else
            put_fix(num, hz10, 10u, 1u);
        put_s(unit, brief ? "Hz" : " Hz");
    }
}
/* the value of parameter pi as a number and a unit; brief: the small columns */
static void value_text(int32_t pi, char *num, char *unit, uint32_t brief)
{
    int32_t v = ab.p[pi];
    num[0] = unit[0] = 0;
    switch (AB_P[pi].fmt) {
    case FMT_PCT: put_u(num, (uint32_t)v); put_s(unit, "%"); break;
    case FMT_BIPCT:
        if (v > 0) *num++ = '+'; else if (v < 0) { *num++ = '-'; v = -v; }
        put_u(num, (uint32_t)v); put_s(unit, "%");
        break;
    case FMT_SEMI:
        if (v > 0) *num++ = '+'; else if (v < 0) { *num++ = '-'; v = -v; }
        put_u(num, (uint32_t)v);
        if (!brief) put_s(unit, " st");
        break;
    case FMT_OSC1HZ: hz_text(num, unit, dsp_osc1_hz10(), brief); break;
    case FMT_CUT: hz_text(num, unit, AB_CUT_HZ10[v], brief); break;
    case FMT_WAVE: put_s(num, brief ? AB_WAVE_BRIEF[v] : AB_WAVE_NAME[v]); break;
    case FMT_NOISE: put_s(num, brief ? AB_NOISE_BRIEF[v] : AB_NOISE_NAME[v]); break;
    case FMT_SYNC: put_s(num, brief ? AB_SYNC_BRIEF[v] : AB_SYNC_NAME[v]); break;
    case FMT_LWAVE: put_s(num, brief ? AB_LWAVE_BRIEF[v] : AB_LWAVE_NAME[v]); break;
    case FMT_DEST: put_s(num, brief ? AB_DEST_BRIEF[v] : AB_DEST_NAME[v]); break;
    case FMT_MIDICH:
        if (!v) put_s(num, "OMNI");
        else if (brief) put_u(num, (uint32_t)v);
        else put_u(put_s(num, "CH "), (uint32_t)v);
        break;
    case FMT_BEND: put_u(num, (uint32_t)v); put_s(unit, brief ? "st" : " st"); break;
    case FMT_VOICES: if (v <= 1) put_s(num, "MONO"); else put_u(num, (uint32_t)v); break;
    case FMT_ONOFF: put_s(num, v ? "ON" : "OFF"); break;
    case FMT_RSIZE:
        if (v >= 100) { put_s(num, "FREEZE"); break; }
        {
            uint32_t t10 = AB_RV_RT10[v];
            if (t10 < 100u) put_fix(num, t10, 10u, 1u); else put_u(num, (t10 + 5u) / 10u);
            put_s(unit, brief ? "s" : " s");
        }
        break;
    case FMT_RTONE:
        if (v >= 100) { put_s(num, "OPEN"); break; }
        hz_text(num, unit, AB_RV_DAMP_HZ[v] * 10u, brief);
        break;
    case FMT_ORDER: put_s(num, AB_FXORD_NAME[v]); break;
    case FMT_FTYPE: put_s(num, brief ? AB_FTYPE_BRIEF[v] : AB_FTYPE_NAME[v]); break;
    case FMT_DTYPE: put_s(num, brief ? AB_DTYPE_BRIEF[v] : AB_DTYPE_NAME[v]); break;
    case FMT_DMODE: put_s(num, AB_DMODE_NAME[v]); break;
    case FMT_TXTYPE: put_s(num, brief ? AB_TX_BRIEF[v] : AB_TX_NAME[v]); break;
    case FMT_PAN:
        if (!v) { put_s(num, "CENTER"); break; }
        put_u(put_s(num, v < 0 ? "L " : "R "), (uint32_t)(v < 0 ? -v : v));
        break;
    case FMT_DTIME: {
        uint32_t m10 = AB_DTIME_MS10[v];
        if (ab_synced()) {                         /* MIDI CLOCK: a note division */
            put_s(num, AB_DDIV_NAME[(uint32_t)v * AB_DDIV_N / 128u]);
            break;
        }
        if (m10 >= 10000u) { put_fix(num, m10, 10000u, 2u); put_s(unit, brief ? "s" : " s"); }
        else { put_u(num, (m10 + 5u) / 10u); put_s(unit, brief ? "ms" : " ms"); }
        break;
    }
    case FMT_LFOHZ: {
        uint32_t h = AB_LFO_HZ100[v];
        if (ab_synced()) {
            put_s(num, AB_LDIV_NAME[(uint32_t)v >> 3]);
            break;
        }
        if (h < 100u && !brief) put_fix(num, h, 100u, 2u);
        else if (h < 1000u) put_fix(num, h < 5u ? 5u : h, 100u, 1u);   /* (brief: "0.4", never "0.0") */
        else put_u(num, (h + 50u) / 100u);
        put_s(unit, brief ? "Hz" : " Hz");
        break;
    }
    case FMT_TIME: {
        uint32_t ms10 = AB_ENV_MS10[v];
        if (ms10 >= 10000u) { put_fix(num, ms10, 10000u, ms10 >= 100000u ? 0u : 1u); put_s(unit, brief ? "s" : " s"); }
        else if (ms10 >= 100u) { put_u(num, (ms10 + 5u) / 10u); put_s(unit, brief ? "ms" : " ms"); }
        else { put_fix(num, ms10, 10u, 1u); put_s(unit, brief ? "ms" : " ms"); }
        break;
    }
    case FMT_CENT: put_u(num, (uint32_t)v); put_s(unit, brief ? "ct" : " ct"); break;
    }
}

/* ------------------------------------------------------------- drawing --- */
/* v1.1, the neon screens. Header (y 0..31): ABYSS, a square (magenta; cyan while DRONE), the page's place and name.
 * Body (32..239), redrawn every frame (~12 a second, the art moves):
 *   the page: its live picture on the left (vis.c), its four values on the right, each a label, the value and a bar;
 *   a value turned: that value big over its picture (dimmed) for 1.4 s; GLO keeps it so (performance mode);
 *   PRESETS (the page, or the knob turned): the sound's own living scene, its name, SAVE TO.
 * A knob turned glitches the body for a moment. */
#include "vis.c"

#define Y_HEAD 32
enum { V_PAGE, V_FOCUS, V_PRESET };

static int32_t focus_of(uint32_t pg)
{
    int32_t f = ui.focus[pg];
    return f >= 0 ? f : PAGES[pg].slot[0];
}

static void draw_lines(int32_t x, int32_t y, const char *s, const ab_font_t *f, uint16_t c, int32_t lh)
{
    char line[48];
    while (*s) {
        uint32_t n = 0;
        while (*s && *s != '\n' && n < sizeof line - 1u)
            line[n++] = *s++;
        line[n] = 0;
        if (*s == '\n')
            s++;
        gfx_text(x, y, f, line, c);
        y += lh;
    }
}

static void draw_head(void)
{
    const char *tag = PAGES[ui.page].tag;
    int32_t x = gfx_text(10, 4, &F_TITLE, "ABYSS", C_INK), tx;
    gfx_fill(x + 3, 13, 7, 7, ab.drone ? C_CYN : C_MAG);
    tx = 232 - gfx_text_w(&F_LABEL, tag);
    gfx_text(tx, 10, &F_LABEL, tag, C_CYN);
    if (ui.page < PG_CYCLE) {                      /* where it is in the round: "3/20" */
        char n[8], *q = put_u(n, ui.page + 1u);
        *q++ = '/';
        put_u(q, PG_CYCLE);
        gfx_text(tx - 10 - gfx_text_w(&F_LABEL, n), 10, &F_LABEL, n, C_DIM);
    }
    gfx_fill(8, Y_HEAD - 2, 224, 1, C_RULE);
    gfx_fill(8, Y_HEAD - 2, 20, 1, C_CYN);
}

/* a label as a magenta chip (the value in focus) or plain */
static int32_t draw_chip(int32_t x, int32_t y, const char *s, int32_t on)
{
    int32_t w = gfx_text_w(&F_LABEL, s);
    if (on) {
        gfx_fill(x - 3, y - 1, w + 6, 16, C_MAG);
        gfx_text(x, y, &F_LABEL, s, 0);
    } else {
        gfx_text(x, y, &F_LABEL, s, C_DIM);
    }
    return w;
}

static int is_enum(uint32_t fmt)
{
    return fmt == FMT_WAVE || fmt == FMT_NOISE || fmt == FMT_SYNC || fmt == FMT_LWAVE || fmt == FMT_DEST ||
           fmt == FMT_FTYPE || fmt == FMT_DTYPE || fmt == FMT_DMODE || fmt == FMT_ONOFF || fmt == FMT_VOICES ||
           fmt == FMT_ORDER || fmt == FMT_MIDICH || fmt == FMT_TXTYPE;
}

/* a value's bar: cyan over a dark track (from the middle for +- values), or one pip lit of a choice's */
static void draw_bar(int32_t x, int32_t y, int32_t w, int32_t pi)
{
    const ab_param_t *p = &AB_P[pi];
    int32_t v = ab.p[pi], span = p->max - p->min;
    if (span <= 0)
        return;
    if (is_enum(p->fmt)) {
        int32_t n = span + 1, k, pw = (w - (n - 1) * 2) / n;
        if (pw < 2) pw = 2;
        for (k = 0; k < n && k * (pw + 2) < w; k++)
            gfx_fill(x + k * (pw + 2), y, pw, 4, k == v - p->min ? C_CYN : C_RULE);
        return;
    }
    gfx_fill(x, y, w, 4, C_RULE);
    if (p->min < 0) {                              /* +- values: from the middle */
        int32_t mid = x + w * (0 - p->min) / span, e = x + w * (v - p->min) / span;
        gfx_fill(e < mid ? e : mid, y, (e < mid ? mid - e : e - mid) + 1, 4, C_CYN);
        gfx_fill(mid, y - 2, 1, 8, C_DIM);
    } else {
        gfx_fill(x, y, w * (v - p->min) / span, 4, C_CYN);
    }
}

/* one of the page's values in the right column: label, value, bar */
static void draw_cell(int32_t x, int32_t y, int32_t pi, int32_t focus)
{
    char num[16], unit[8];
    const ab_font_t *f = &F_VAL;
    int32_t xe;
    value_text(pi, num, unit, 0);
    if (gfx_text_w(f, num) + gfx_text_w(&F_LABEL, unit) > 98)
        value_text(pi, num, unit, 1);
    if (gfx_text_w(f, num) + gfx_text_w(&F_LABEL, unit) > 98)
        f = &F_LABEL;
    draw_chip(x, y, ui.page == PG_MIX && pi == P_NOISE ? "NOISE" : ui.page == PG_TEXTURE && pi == P_TXLVL ? "LEVEL" : AB_P[pi].brief,
              pi == focus);
    xe = gfx_text(x - 1, y + 16, f, num, C_INK);
    gfx_text(xe + 2, y + 16 + f->asc - F_LABEL.asc, &F_LABEL, unit[0] == ' ' ? unit + 1 : unit, C_DIM);
    draw_bar(x, y + 41, 96, pi);
}

/* the page's picture into r */
static void art_page(uint32_t pg, const rect_t *r, uint32_t t, int32_t lvl)
{
    gfx_clip(r->x, r->y, r->x + r->w, r->y + r->h);
    switch (pg) {
    case PG_OSC1: scene_draw(pr_entry(ui.pr_cur), r, t, lvl); break;   /* home: the sound's own scene */
    case PG_OSC2: art_mount(r, t, lvl, ab.p[P_WAVE2]); break;
    case PG_OSC3: art_mount(r, t, lvl, ab.p[P_WAVE3]); break;
    case PG_NOISE: art_sphere(r, t, lvl, (uint32_t)ab.p[P_NTYPE], ab.p[P_NOISE]); break;
    case PG_TEXTURE: art_texture(r, t, lvl); break;
    case PG_CROSS: art_liss(r, t, lvl); break;
    case PG_FILTER: art_filter(r, t, lvl); break;
    case PG_ENV: case PG_ENVMOD: art_env(r, t, lvl); break;
    case PG_DRIVE: art_drive(r, t, lvl); break;
    case PG_DLY1: art_tunnel(r, t, lvl, ab.p[P_T1], ab.p[P_FB1], ab.p[P_PAN1], C_MAG); break;
    case PG_DLY2: art_tunnel(r, t, lvl, ab.p[P_T2], ab.p[P_FB2], ab.p[P_PAN2], C_CYN); break;
    case PG_DLYS: {
        rect_t a = {r->x, r->y, r->w / 2, r->h}, b = {r->x + r->w / 2, r->y, r->w - r->w / 2, r->h};
        art_tunnel(&a, t, lvl, ab.p[P_T1], ab.p[P_FB1], 0, C_MAG);
        art_tunnel(&b, t, lvl, ab.p[P_T2], ab.p[P_FB2], 0, C_CYN);
        break;
    }
    case PG_REVERB: art_rings(r, t, lvl, ab.p[P_RSIZE], ab.p[P_RSHIM], C_CYN, C_MAG); break;
    case PG_CHAIN: art_chain(r, t); break;
    case PG_TAPE: art_tape(r, t, lvl); break;
    case PG_LFO1: art_ribbons(r, t, (uint32_t)ab.p[P_L1WAVE], st.lfo_ph[0], ab.p[P_L1DEPTH], (uint32_t)st.lfo_hold[0]); break;
    case PG_LFO2: art_ribbons(r, t, (uint32_t)ab.p[P_L2WAVE], st.lfo_ph[1], ab.p[P_L2DEPTH], (uint32_t)st.lfo_hold[1]); break;
    case PG_RAND: art_ribbons(r, t, LW_RAND, st.rnd_ph, ab.p[P_RDEPTH], (uint32_t)st.rnd_tgt); break;
    case PG_VOICE: art_voices(r, t, lvl); break;
    case PG_MIX: art_mix(r, t, lvl); break;
    case PG_OUT: art_gonio(r, t, lvl); break;
    case PG_MIDI: art_midi(r, t, ui.midi_act); break;
    default: scene_draw(pr_entry(ui.pr_cur), r, t, lvl); break;
    }
    gfx_noclip();
}

static void draw_page(uint32_t t)
{
    static const rect_t A = {4, Y_HEAD + 4, 122, 240 - Y_HEAD - 8};
    const page_t *pg = &PAGES[ui.page];
    int32_t f = focus_of(ui.page), i;
    vis_a = 16;
    art_page(ui.page, &A, t, ui.lvl);
    gfx_scan(A.x, A.y, A.x + A.w, A.y + A.h);
    vis_frame(&A, 12);
    vis_blocks(A.x + 4, A.y + 4, ui.page, t);
    vis_plus(A.x + A.w - 9, A.y + A.h - 9, C_WHT, 7);
    gfx_fill(130, Y_HEAD + 6, 1, 240 - Y_HEAD - 12, C_RULE);
    for (i = 0; i < 4; i++)
        if (pg->slot[i] >= 0)
            draw_cell(138, Y_HEAD + 6 + i * 50, pg->slot[i], f);
}

/* a value big over its page's picture */
static void draw_focus(uint32_t t, int32_t pi)
{
    static const rect_t B = {0, Y_HEAD, 240, 240 - Y_HEAD};
    char num[16], unit[8];
    const char *c;
    const ab_font_t *f = &F_HUGE;
    int32_t ok = 1, w, x, y;
    vis_a = 6;
    art_page(ui.page, &B, t, ui.lvl);
    vis_a = 16;
    gfx_scan(B.x, B.y, B.x + B.w, B.y + B.h);
    vis_frame(&(rect_t){6, Y_HEAD + 6, 228, 240 - Y_HEAD - 12}, 13);
    draw_chip(16, Y_HEAD + 14, AB_P[pi].label, 1);
    value_text(pi, num, unit, 0);
    for (c = num; *c; c++)
        ok &= F_HUGE.g[(uint8_t)*c - 32u].adv != 0;
    if (!ok || gfx_text_w(&F_HUGE, num) + gfx_text_w(&F_MID, unit) > 212)
        f = gfx_text_w(&F_BIG, num) + gfx_text_w(&F_MID, unit) <= 212 ? &F_BIG : &F_MID;
    w = gfx_text_w(f, num) + gfx_text_w(&F_MID, unit);
    x = (240 - w) / 2;
    y = Y_HEAD + 40 + (150 - f->asc) / 2;
    gfx_text(x + 2, y + 2, f, num, C_MAGD);
    x = gfx_text(x, y, f, num, C_INK);
    gfx_text(x + 2, y + f->asc - F_MID.asc, &F_MID, unit[0] == ' ' ? unit + 1 : unit, C_CYN);
    draw_bar(24, 214, 192, pi);
}

/* the sound: its living scene, its number and name; on the PRESETS page also SAVE TO */
static void draw_preset(uint32_t t)
{
    static const rect_t S = {0, Y_HEAD, 240, 150};
    char lab[24], name[24], *q;
    int32_t w;
    gfx_fade(0, S.y, 240, S.y + S.h, 150);          /* light trails */
    vis_a = 16;
    gfx_clip(S.x, S.y, S.x + S.w, S.y + S.h);
    scene_draw(pr_entry(ui.pr_cur), &S, t, ui.lvl);
    gfx_noclip();
    gfx_fill(0, S.y + S.h, 240, 240 - S.y - S.h, 0);
    q = put_s(lab, pr_entry(ui.pr_cur) < 100u ? "PRESET " : "SOUND ");
    if (ui.pr_cur + 1u < 10u)
        *q++ = '0';
    q = put_u(q, ui.pr_cur + 1u);
    *q++ = '/';
    put_u(q, pr_count());
    w = draw_chip(14, S.y + 8, lab, 1);
    if (ui.pr_edited)
        gfx_text(14 + w + 10, S.y + 8, &F_LABEL, "EDITED", C_CYN);
    pr_name(pr_entry(ui.pr_cur), name);
    {
        const ab_font_t *f = gfx_text_w(&F_TITLE, name) <= 224 ? &F_TITLE : &F_LABEL;
        int32_t x = (240 - gfx_text_w(f, name)) / 2, y = S.y + S.h + 4;
        gfx_text(x + 2, y + 1, f, name, C_MAGD);
        gfx_text(x, y, f, name, C_INK);
    }
    if (ui.page == PG_PRESET) {                    /* SAVE TO: a user slot, K1 chooses; SAVE stores */
        char t2[32];
        int32_t y = 214;
        gfx_fill(8, y - 6, 224, 1, C_RULE);
        if (fm1_ms < ui.msg_ms) {
            gfx_text(14, y, &F_LABEL, ui.msg_ok ? "SAVED" : "NOT SAVED", ui.msg_ok ? C_CYN : C_MAG);
        } else {
            q = put_u(put_s(t2, "SAVE TO USER "), ui.pr_slot + 1u);
            put_s(q, (pr_used() >> ui.pr_slot) & 1u ? "  REPLACES" : "  EMPTY");
            gfx_text(14, y, &F_LABEL, t2, C_DIM);
        }
    }
}

/* the glitch: a few slices of the body shifted */
static void draw_glitch(uint32_t n)
{
    uint32_t k;
    for (k = 0; k < n; k++) {
        uint32_t h = vh(fm1_ms * 7u + k);
        gfx_slice(Y_HEAD + (int32_t)(h % (uint32_t)(240 - Y_HEAD - 8)), 2 + (int32_t)((h >> 8) % 7u), (int32_t)((h >> 16) % 15u) - 7);
    }
}

static void ui_frame(void)
{
    uint32_t now = fm1_ms, k, w = ab_scope_w, view;
    int32_t m = 0, f = focus_of(ui.page);
    char sig[8];
    ui_leds();
    for (k = 0; k < 64u; k++) {                    /* the level: the art breathes with it */
        int32_t v = ab_scope[(w - 1u - k * 2u) & (AB_SCOPE_N - 1u)];
        m += v < 0 ? -v : v;
    }
    m = vclamp(m / 64 / 40, 0, 255);
    ui.lvl += (m - ui.lvl) / 3;
    if (ui.midi_act > 0)
        ui.midi_act -= 4;
    sig[0] = (char)('A' + ui.page);                /* the header: redrawn when what it shows changes */
    sig[1] = (char)('0' + ab.drone);
    sig[2] = 0;
    if (ui.full || sig[0] != ui.sig[0][0] || sig[1] != ui.sig[0][1]) {
        ui.sig[0][0] = sig[0];
        ui.sig[0][1] = sig[1];
        gfx_fill(0, 0, 240, Y_HEAD, C_BG);
        draw_head();
        gfx_flush_rows(0, Y_HEAD);
    }
    view = ui.page == PG_PRESET || (f == FOCUS_PRESET && (now < ui.edit_ms || ui.perf)) ? V_PRESET
         : (now < ui.edit_ms || ui.perf) && f >= 0 ? V_FOCUS : V_PAGE;
    if (view != V_PRESET || ui.view != V_PRESET || ui.full)
        gfx_fill(0, Y_HEAD, 240, 240 - Y_HEAD, C_BG);
    ui.view = (uint8_t)view;
    if (view == V_PRESET)
        draw_preset(now);
    else if (view == V_FOCUS)
        draw_focus(now, f);
    else
        draw_page(now);
    if (now < ui.glitch_ms)
        draw_glitch(4);
    else if ((vh(now / 97u) & 63u) == 0 && ui.lvl > 60)   /* now and then, when it is loud */
        draw_glitch(1);
    gfx_flush_rows(Y_HEAD, 240);
    ui.full = 0;
    ui.frames++;
}

static void ui_init(void)
{
    uint32_t i;
    for (i = 0; i < PG_COUNT; i++)
        ui.focus[i] = -1;
    ui.full = 1;
    ui.wave_gain = 0;
}
