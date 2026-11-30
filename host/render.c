/* ABYSS host test: render the engine to WAV files, check levels and stability.
 *   cc -O2 -Ibuild/gen -Ifirmware/dsp host/render.c -o build/render && build/render build/wav */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "abyss_tables.h"
#include "../firmware/dsp/abyss_dsp.c"
#include "../firmware/dsp/abyss_presets.h"

static FILE *wav_open(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fseek(f, 44, SEEK_SET);
    return f;
}
static void wav_close(FILE *f)
{
    uint32_t n = (uint32_t)ftell(f) - 44u, fs = AB_FS;
    uint8_t h[44];
    memcpy(h, "RIFF", 4); *(uint32_t *)(h + 4) = 36 + n; memcpy(h + 8, "WAVEfmt ", 8);
    *(uint32_t *)(h + 16) = 16; *(uint16_t *)(h + 20) = 1; *(uint16_t *)(h + 22) = 2;
    *(uint32_t *)(h + 24) = fs; *(uint32_t *)(h + 28) = fs * 4; *(uint16_t *)(h + 32) = 4; *(uint16_t *)(h + 34) = 16;
    memcpy(h + 36, "data", 4); *(uint32_t *)(h + 40) = n;
    fseek(f, 0, SEEK_SET); fwrite(h, 1, 44, f); fclose(f);
}

static int32_t peak_all;
static double sumsq; static long nsamp;
static void run(FILE *f, double sec)
{
    int32_t buf[2 * AB_BLOCK];
    long blocks = (long)(sec * AB_FS / AB_BLOCK), b;
    for (b = 0; b < blocks; b++) {
        uint32_t i;
        dsp_render(buf, AB_BLOCK);
        for (i = 0; i < 2 * AB_BLOCK; i++) {
            int32_t v = buf[i];
            int16_t s = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            if (v > 32767 || v < -32768) { fprintf(stderr, "overflow %d\n", v); exit(1); }
            if (abs(v) > peak_all) peak_all = abs(v);
            sumsq += (double)v * v; nsamp++;
            fwrite(&s, 2, 1, f);
        }
    }
}
static void note(int n, int on) { if (on) { ab.note = (uint8_t)n; ab.gate = 1; ab.trig++; } else ab.gate = 0; }
/* VOICES 2..4: the next voice round, like the UI's (simplified) */
static unsigned rr;
static void pnote(int n, int on)
{
    unsigned k, nv = ab.p[P_VOICES] < 2 ? 1u : (unsigned)ab.p[P_VOICES];
    if (nv == 1u) { note(n, on); return; }
    if (!on) { for (k = 0; k < AB_NV; k++) if (ab.vnote[k] == n) ab.vgate[k] = 0; return; }
    k = rr++ % nv;
    ab.vnote[k] = (uint8_t)n; ab.vvel[k] = 100; ab.vgate[k] = 1; ab.vtrig[k]++; ab.vused |= (uint8_t)(1u << k);
    ab.vlead = (uint8_t)k; ab.note = (uint8_t)n;
}
static void report(const char *name)
{
    printf("%-22s peak %6d (%5.1f dBFS)  rms %5.1f dBFS\n", name, peak_all, 20 * __builtin_log10(peak_all / 32768.0 + 1e-9),
           10 * __builtin_log10(sumsq / (nsamp ? nsamp : 1) / (32768.0 * 32768.0) + 1e-12));
    peak_all = 0; sumsq = 0; nsamp = 0;
}

int main(int argc, char **argv)
{
    char p[512];
    const char *dir = argc > 1 ? argv[1] : ".";
    FILE *f;
    int i, k;

    /* 1: the default sound, a phrase on the keys */
    dsp_init();
    snprintf(p, sizeof p, "%s/01_keys.wav", dir); f = wav_open(p);
    { static const int seq[] = {45, 48, 52, 45, 40, 57};
      for (i = 0; i < 6; i++) { note(seq[i], 1); run(f, 0.45); note(0, 0); run(f, 0.25); } }
    run(f, 1.0); wav_close(f); report("01 keys (default)");

    /* 2: each wave alone, A3, OSC 1 only */
    dsp_init();
    snprintf(p, sizeof p, "%s/02_waves.wav", dir); f = wav_open(p);
    ab.p[P_LVL2] = ab.p[P_LVL3] = 0; ab.p[P_CUTOFF] = 127; ab.p[P_RES] = 0; ab.p[P_DETUNE] = 0;
    for (k = 0; k < W_COUNT; k++) { ab.p[P_WAVE1] = (int16_t)k; note(57, 1); run(f, 0.6); note(0, 0); run(f, 0.4); }
    wav_close(f); report("02 waves");

    /* 3: drone, cutoff sweep with high resonance */
    dsp_init();
    snprintf(p, sizeof p, "%s/03_drone_sweep.wav", dir); f = wav_open(p);
    ab.drone = 1; ab.note = 33; ab.p[P_RES] = 92; ab.p[P_SUB] = 60;
    for (k = 0; k <= 127; k++) { ab.p[P_CUTOFF] = (int16_t)k; run(f, 0.03); }
    for (k = 127; k >= 20; k--) { ab.p[P_CUTOFF] = (int16_t)k; run(f, 0.03); }
    ab.drone = 0; run(f, 1.5); wav_close(f); report("03 drone sweep res 92");

    /* 4: noise colours, full level, all oscillators loud: the mixer's worst case */
    dsp_init();
    snprintf(p, sizeof p, "%s/04_noise.wav", dir); f = wav_open(p);
    ab.drone = 1; ab.p[P_LVL1] = ab.p[P_LVL2] = ab.p[P_LVL3] = 0; ab.p[P_CUTOFF] = 127; ab.p[P_RES] = 0;
    ab.p[P_NOISE] = 100; ab.p[P_NTYPE] = N_WHITE; run(f, 1.5); report("04a white noise");
    ab.p[P_NTYPE] = N_PINK; run(f, 1.5); report("04b pink noise");
    ab.p[P_LVL1] = ab.p[P_LVL2] = ab.p[P_LVL3] = ab.p[P_SUB] = 100; ab.p[P_WAVE1] = ab.p[P_WAVE2] = ab.p[P_WAVE3] = W_SQR;
    ab.p[P_RES] = 100; run(f, 1.5); report("04c everything at max");
    wav_close(f);

    /* 5: the user's mockup: OSC 2 +12, NOISE 68 %, MIX 75 % */
    dsp_init();
    snprintf(p, sizeof p, "%s/05_mockup.wav", dir); f = wav_open(p);
    ab.drone = 1; ab.note = 45; ab.p[P_NOISE] = 68; ab.p[P_MIX] = 75; ab.p[P_CUTOFF] = 90; ab.p[P_RES] = 60;
    run(f, 3.0); wav_close(f); report("05 mockup settings");

    /* 6: Milestone 3 - CROSS: FM sweep, cross mod, ring, sync sweep, chaos */
    dsp_init();
    snprintf(p, sizeof p, "%s/06_cross.wav", dir); f = wav_open(p);
    ab.drone = 1; ab.note = 45; ab.p[P_CUTOFF] = 120; ab.p[P_LVL2] = ab.p[P_LVL3] = 0; ab.p[P_WAVE2] = W_SINE;
    ab.p[P_OSC2] = 7;
    for (k = 0; k <= 100; k += 2) { ab.p[P_FM] = (int16_t)k; run(f, 0.04); }
    report("06a FM sweep");
    ab.p[P_FM] = 0; ab.p[P_LVL3] = 60; ab.p[P_OSC3] = -5;
    for (k = 0; k <= 100; k += 2) { ab.p[P_XMOD] = (int16_t)k; run(f, 0.04); }
    report("06b cross mod sweep");
    ab.p[P_XMOD] = 0; ab.p[P_LVL1] = ab.p[P_LVL3] = 0; ab.p[P_RING] = 100; ab.p[P_LVL2] = 0; run(f, 1.0);
    report("06c ring only");
    ab.p[P_RING] = 0; ab.p[P_LVL2] = 90; ab.p[P_WAVE2] = W_SAW; ab.p[P_SYNC] = S_2;
    for (k = 0; k <= 36; k++) { ab.p[P_OSC2] = (int16_t)k; run(f, 0.05); }
    report("06d sync sweep");
    ab.p[P_SYNC] = 0; ab.p[P_LVL1] = ab.p[P_LVL3] = 70; ab.p[P_CHAOS] = 100; run(f, 2.0);
    report("06e chaos 100");
    wav_close(f);

    /* 7: the six noise types, alone, 1 s each */
    dsp_init();
    snprintf(p, sizeof p, "%s/07_noises.wav", dir); f = wav_open(p);
    ab.drone = 1; ab.note = 45; ab.p[P_LVL1] = ab.p[P_LVL2] = ab.p[P_LVL3] = 0; ab.p[P_CUTOFF] = 127; ab.p[P_RES] = 0;
    ab.p[P_NOISE] = 100;
    for (k = 0; k < N_COUNT; k++) {
        char nm[32];
        ab.p[P_NTYPE] = (int16_t)k; run(f, 1.0);
        snprintf(nm, sizeof nm, "07 noise %s", AB_NOISE_NAME[k]); report(nm);
    }
    wav_close(f);

    /* 8: modulation: LFO 1 on the filter, LFO 2 on pitch, random on OSC 2 */
    dsp_init();
    snprintf(p, sizeof p, "%s/08_mod.wav", dir); f = wav_open(p);
    ab.drone = 1; ab.note = 40; ab.p[P_RES] = 70; ab.p[P_CUTOFF] = 70;
    ab.p[P_L1DEPTH] = 80; ab.p[P_L1RATE] = 60; ab.p[P_L1DEST] = D_CUTOFF; run(f, 2.5);
    ab.p[P_L2DEPTH] = 15; ab.p[P_L2RATE] = 75; ab.p[P_L2DEST] = D_PITCH; run(f, 2.0);
    ab.p[P_RDEPTH] = 60; ab.p[P_RRATE] = 85; ab.p[P_RDEST] = D_OSC2; ab.p[P_RSMOOTH] = 30; run(f, 2.5);
    ab.p[P_L1DEST] = D_LEVEL; ab.p[P_L1WAVE] = LW_SQR; ab.p[P_L1RATE] = 90; ab.p[P_L1DEPTH] = 100; run(f, 2.0);
    report("08 modulation");
    wav_close(f);

    /* 9: fuzz: every parameter random, every 50 ms, for 60 s (overflow and stability) */
    dsp_init();
    snprintf(p, sizeof p, "%s/09_fuzz.wav", dir); f = wav_open(p);
    srand(1234);
    for (i = 0; i < 1200; i++) {
        for (k = 0; k < P_COUNT; k++)
            if (rand() % 4 == 0)
                ab.p[k] = (int16_t)(AB_P[k].min + rand() % (AB_P[k].max - AB_P[k].min + 1));
        if (rand() % 10 == 0) { ab.note = (uint8_t)(rand() % 128); ab.trig++; }
        ab.drone = (uint8_t)(rand() % 3 != 0); ab.gate = (uint8_t)(rand() & 1);
        run(f, 0.05);
    }
    wav_close(f); report("09 fuzz 60 s");

    /* 10: the factory presets: a held drone, then a few keys (one file each) */
    for (k = 0; k < (int)AB_NFACTORY; k++) {
        static const int seq[] = {45, 52, 40, 57};
        char nm[64];
        dsp_init();
        ab_preset_values((uint32_t)k, ab.p);
        snprintf(p, sizeof p, "%s/preset_%02d.wav", dir, k + 1); f = wav_open(p);
        if (ab.p[P_VOICES] > 1) {                /* a chord, then the keys overlapping */
            pnote(45, 1); pnote(52, 1); pnote(57, 1); run(f, 3.5); pnote(45, 0); pnote(52, 0); pnote(57, 0); run(f, 0.6);
            for (i = 0; i < 4; i++) { pnote(seq[i], 1); run(f, 0.5); }
            for (i = 0; i < 4; i++) pnote(seq[i], 0);
            run(f, 0.3);
        } else {
            note(45, 1); run(f, 3.5); note(0, 0); run(f, 0.6);
            for (i = 0; i < 4; i++) { note(seq[i], 1); run(f, 0.5); note(0, 0); run(f, 0.3); }
        }
        run(f, 1.5);
        wav_close(f);
        snprintf(nm, sizeof nm, "P%02d %s", k + 1, AB_FACTORY[k].name); report(nm);
    }

    /* 11: Milestone 4 - drive types, delays, runaway feedback */
    dsp_init();
    snprintf(p, sizeof p, "%s/11_drive.wav", dir); f = wav_open(p);
    ab.drone = 1; ab.note = 45; ab.p[P_CUTOFF] = 100;
    for (k = 0; k < X_COUNT; k++) {
        char nm[40];
        int d;
        ab.p[P_DTYPE] = (int16_t)k;
        for (d = 0; d <= 100; d += 4) { ab.p[P_DRIVE] = (int16_t)d; run(f, 0.05); }
        snprintf(nm, sizeof nm, "11 drive %s", AB_DTYPE_NAME[k]); report(nm);
    }
    wav_close(f);
    for (k = 0; k < F_COUNT; k++) {               /* filter types */
        char nm[40];
        dsp_init(); ab.drone = 1; ab.note = 45; ab.p[P_FTYPE] = (int16_t)k; ab.p[P_RES] = 60; ab.p[P_CUTOFF] = 80;
        snprintf(p, sizeof p, "%s/12_filter_%d.wav", dir, k); f = wav_open(p); run(f, 1.0); wav_close(f);
        snprintf(nm, sizeof nm, "12 filter %s", AB_FTYPE_NAME[k]); report(nm);
    }
    dsp_init();
    snprintf(p, sizeof p, "%s/13_delays.wav", dir); f = wav_open(p);
    ab.p[P_WET] = 50; ab.p[P_DEC] = 40; ab.p[P_SUS] = 0; ab.p[P_REL] = 40;
    for (i = 0; i < 4; i++) { note(45 + i * 5, 1); run(f, 0.15); note(0, 0); run(f, 0.6); }
    run(f, 2.0); report("13a series echoes");
    ab.p[P_DMODE] = DM_PARALLEL; ab.p[P_PAN1] = -100; ab.p[P_PAN2] = 100; ab.p[P_XFB] = 60;
    note(52, 1); run(f, 0.15); note(0, 0); run(f, 3.0); report("13b parallel ping-pong");
    ab.p[P_FB1] = 110; ab.p[P_FB2] = 110; ab.p[P_XFB] = 100; ab.p[P_WET] = 100; ab.p[P_MOD1] = ab.p[P_MOD2] = 100;
    note(40, 1); run(f, 0.2); note(0, 0);
    for (k = 0; k < 40; k++) { ab.p[P_T1] = (int16_t)(40 + (k * 7) % 80); run(f, 0.15); }
    report("13c runaway, time moved");
    ab.p[P_FB1] = ab.p[P_FB2] = 0; ab.p[P_XFB] = 0; run(f, 3.0); report("13d after: decays to silence");
    wav_close(f);

    /* 14: Milestone 6 - width, envelope as a modulator, velocity, pitch bend */
    dsp_init();
    snprintf(p, sizeof p, "%s/14_m6.wav", dir); f = wav_open(p);
    ab.p[P_WET] = 40; ab.p[P_DMODE] = DM_PARALLEL; ab.p[P_PAN1] = -100; ab.p[P_PAN2] = 100;
    for (k = 0; k <= 100; k += 50) { ab.p[P_WIDTH] = (int16_t)k; note(45, 1); run(f, 0.6); note(0, 0); run(f, 0.6); }
    report("14a width 0 / 50 / 100");
    ab.p[P_WIDTH] = 50; ab.p[P_EDEST] = D_PITCH; ab.p[P_EAMT] = -60; ab.p[P_ATK] = 0; ab.p[P_DEC] = 80; ab.p[P_SUS] = 0;
    note(52, 1); run(f, 1.0); note(0, 0); run(f, 0.5);
    ab.p[P_EDEST] = D_LEVEL; ab.p[P_EAMT] = 100; note(52, 1); run(f, 1.0); note(0, 0); run(f, 0.5);
    report("14b envelope to pitch, level");
    ab.p[P_EAMT] = 0; ab.p[P_VELS] = 100; ab.p[P_SUS] = 80;
    for (k = 1; k <= 127; k += 42) { ab.vel = (uint8_t)k; note(57, 1); run(f, 0.3); note(0, 0); run(f, 0.3); }
    report("14c velocity 1 .. 127");
    ab.vel = 100; note(45, 1);
    for (k = -8192; k < 8192; k += 512) { ab.bend = (int16_t)(k * 2 * 64 / 8192); run(f, 0.03); }
    note(0, 0); ab.bend = 0; run(f, 0.5); report("14d pitch bend +-2");
    wav_close(f);

    /* 15: v1.0 - VOICES, SPREAD, GLIDE, MIDI clock sync */
    dsp_init();
    snprintf(p, sizeof p, "%s/15_poly.wav", dir); f = wav_open(p);
    ab.p[P_VOICES] = 4; ab.p[P_REL] = 90; ab.p[P_WET] = 30;
    { static const int ch[3][4] = {{45, 52, 57, 60}, {43, 50, 55, 59}, {41, 48, 53, 57}};
      for (i = 0; i < 3; i++) {
          for (k = 0; k < 4; k++) { ab.vnote[k] = (uint8_t)ch[i][k]; ab.vvel[k] = 100; ab.vgate[k] = 1; ab.vtrig[k]++;
                                    ab.vused |= (uint8_t)(1u << k); ab.vlead = (uint8_t)k; ab.note = ab.vnote[k]; run(f, 0.08); }
          run(f, 0.8); for (k = 0; k < 4; k++) ab.vgate[k] = 0; run(f, 0.4);
      } }
    run(f, 1.0); report("15a 4 voices, chords");
    ab.p[P_VSPREAD] = 100; ab.p[P_GLIDE] = 60;
    for (k = 0; k < 4; k++) { ab.vnote[k] = (uint8_t)(48 + 7 * k); ab.vgate[k] = 1; ab.vtrig[k]++; }
    run(f, 1.0); for (k = 0; k < 4; k++) ab.vnote[k] = (uint8_t)(36 + 5 * k); run(f, 1.5);
    for (k = 0; k < 4; k++) ab.vgate[k] = 0; run(f, 1.0); report("15b spread, glide");
    /* everything at the top, four voices: no overflow */
    for (k = 0; k < P_COUNT; k++) if (k != P_MIDICH && k != P_CLOCK) ab.p[k] = AB_P[k].max;
    ab.p[P_VOICES] = 4; ab.p[P_WIDTH] = 100;
    for (k = 0; k < 4; k++) { ab.vnote[k] = (uint8_t)(30 + 20 * k); ab.vvel[k] = 127; ab.vgate[k] = 1; ab.vtrig[k]++; }
    run(f, 3.0); for (k = 0; k < 4; k++) ab.vgate[k] = 0; run(f, 1.0); report("15c 4 voices, all at max");
    wav_close(f);
    dsp_init();
    snprintf(p, sizeof p, "%s/15_clock.wav", dir); f = wav_open(p);
    ab.p[P_CLOCK] = 1; ab.spq = AB_FS / 2u;     /* 120 BPM */
    ab.p[P_L1DEPTH] = 100; ab.p[P_L1DEST] = D_CUTOFF; ab.p[P_L1WAVE] = LW_SQR; ab.p[P_L1RATE] = 8 * 8;   /* 1/4 */
    ab.p[P_WET] = 50; ab.p[P_T1] = 64; ab.p[P_T2] = 100; ab.p[P_CUTOFF] = 70;
    ab.drone = 1; run(f, 3.0); ab.spq = AB_FS / 3u; ab.clk_start++; run(f, 3.0);
    for (k = 0; k < 128; k += 9) { ab.p[P_L1RATE] = (int16_t)k; ab.p[P_RRATE] = (int16_t)k; ab.p[P_T1] = (int16_t)k; run(f, 0.2); }
    ab.spq = 132354u; ab.p[P_L1RATE] = 0; run(f, 0.5); ab.spq = 2000u; ab.p[P_L1RATE] = 127; run(f, 0.5);
    ab.drone = 0; run(f, 1.0); report("15d clock sync 120 / 180 BPM");
    wav_close(f);
    /* 16: v1.1 - REVERB (sizes, FREEZE, SHIMMER) and every FX ORDER */
    dsp_init();
    snprintf(p, sizeof p, "%s/16_reverb.wav", dir); f = wav_open(p);
    ab.p[P_RMIX] = 50; ab.p[P_REL] = 70;
    for (k = 20; k <= 90; k += 35) { ab.p[P_RSIZE] = (int16_t)k; note(45, 1); run(f, 0.3); note(0, 0); run(f, 1.7); }
    report("16a reverb size 20 / 55 / 90");
    ab.p[P_RSIZE] = 80; note(52, 1); run(f, 0.5); ab.p[P_RSIZE] = 100; note(0, 0); run(f, 3.0);
    ab.p[P_RSIZE] = 70; run(f, 1.0); report("16b FREEZE then let go");
    ab.p[P_RSHIM] = 100; ab.p[P_RMOD] = 100; note(57, 1); run(f, 0.4); note(0, 0); run(f, 3.0); report("16c shimmer 100");
    ab.p[P_RSHIM] = 0; ab.p[P_DTYPE] = X_FUZZ; ab.p[P_DRIVE] = 80; ab.p[P_WET] = 40;
    for (k = 0; k < 6; k++) { ab.p[P_FXORDER] = (int16_t)k; note(45, 1); run(f, 0.4); note(0, 0); run(f, 0.6); }
    report("16d the six FX orders");
    for (k = 0; k < P_COUNT; k++) if (k != P_MIDICH && k != P_CLOCK) ab.p[k] = AB_P[k].max;
    ab.p[P_VOICES] = 4;
    for (k = 0; k < 4; k++) { ab.vnote[k] = (uint8_t)(30 + 20 * k); ab.vvel[k] = 127; ab.vgate[k] = 1; ab.vtrig[k]++; ab.vused |= (uint8_t)(1u << k); }
    for (k = 0; k < 6; k++) { ab.p[P_FXORDER] = (int16_t)k; run(f, 1.0); }
    report("16e all at max, each order");
    wav_close(f);
    return 0;
}
