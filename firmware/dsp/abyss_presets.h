/* ABYSS factory presets: each is the default sound with these parameters changed. Portable (the host test renders
 * them). Values are in each parameter's own units (abyss_params.h): semitones, %, knob steps 0..127, enum indices. */
#pragma once
#include "abyss_params.h"

typedef struct { int8_t p; int16_t v; } ab_set_t;
typedef struct { const char *name; ab_set_t set[48]; } ab_preset_t;
#define END {-1, 0}

static const ab_preset_t AB_FACTORY[] = {
    {"INDUSTRIAL DRONE", {
        {P_OSC1, -12}, {P_WAVE1, W_SAW}, {P_OSC2, 7}, {P_WAVE2, W_SQR}, {P_OSC3, -12}, {P_WAVE3, W_SAW},
        {P_DETUNE, 18}, {P_SUB, 60}, {P_NOISE, 25}, {P_NTYPE, N_BROWN}, {P_CUTOFF, 72}, {P_RES, 55},
        {P_ATK, 70}, {P_DEC, 90}, {P_SUS, 90}, {P_REL, 105}, {P_CHAOS, 15}, {P_XMOD, 10},
        {P_L1RATE, 30}, {P_L1DEPTH, 35}, {P_L1WAVE, LW_TRI}, {P_L1DEST, D_CUTOFF}, {P_DTYPE, X_SOFT}, {P_DRIVE, 30}, {P_DTONE, 60}, {P_WET, 32}, {P_T1, 72}, {P_FB1, 50}, {P_T2, 95}, {P_FB2, 40}, {P_DLTONE, 45}, {P_MOD1, 20}, {P_LVL1, 50}, {P_LVL2, 40}, {P_LVL3, 40},
        {P_RSIZE, 80}, {P_RTONE, 45}, {P_RMOD, 30}, {P_RMIX, 80}, {P_VOICES, 4}, END}},
    {"METALLIC MACHINE", {
        {P_OSC1, -24}, {P_WAVE1, W_SQR}, {P_LVL1, 100}, {P_OSC2, 19}, {P_WAVE2, W_SINE}, {P_LVL2, 90}, {P_FM, 55}, {P_RING, 60}, {P_OSC3, 31}, {P_LVL3, 30},
        {P_NOISE, 65}, {P_NTYPE, N_METAL}, {P_CUTOFF, 105}, {P_RES, 40},
        {P_ATK, 100}, {P_DEC, 90}, {P_SUS, 90}, {P_REL, 110},
        {P_L1RATE, 85}, {P_L1DEPTH, 40}, {P_L1WAVE, LW_SQR}, {P_L1DEST, D_FM}, {P_DTYPE, X_FOLD}, {P_DRIVE, 70}, {P_DMIX, 100}, {P_WET, 28}, {P_DMODE, DM_PARALLEL}, {P_T1, 30}, {P_T2, 42}, {P_FB1, 45}, {P_FB2, 45}, {P_PAN1, -90}, {P_PAN2, 90},
        {P_RSIZE, 70}, {P_RTONE, 65}, {P_RMOD, 20}, {P_RMIX, 75}, {P_VOICES, 4}, END}},
    {"BROKEN OSC", {
        {P_SYNC, S_2}, {P_WAVE2, W_SAW}, {P_OSC2, 14}, {P_CHAOS, 55}, {P_LVL1, 40}, {P_LVL2, 90}, {P_LVL3, 0},
        {P_CUTOFF, 95}, {P_RES, 30}, {P_ATK, 5}, {P_SUS, 80},
        {P_RRATE, 80}, {P_RDEPTH, 50}, {P_RSMOOTH, 0}, {P_RDEST, D_OSC2}, {P_DTYPE, X_CRUSH}, {P_DRIVE, 45}, {P_DMIX, 70}, {P_WET, 22}, {P_T1, 55}, {P_FB1, 40}, {P_MOD1, 70},
        {P_RSIZE, 60}, {P_RTONE, 60}, {P_RMOD, 40}, {P_RMIX, 75}, {P_VOICES, 4}, END}},
    {"FEEDBACK STORM", {
        {P_XMOD, 85}, {P_FM, 40}, {P_RES, 85}, {P_CUTOFF, 80}, {P_NOISE, 30}, {P_NTYPE, N_PINK}, {P_CHAOS, 30},
        {P_SUS, 100}, {P_REL, 100},
        {P_L1RATE, 27}, {P_L1DEPTH, 100}, {P_L1WAVE, LW_SINE}, {P_L1DEST, D_RES}, {P_DTYPE, X_FUZZ}, {P_DRIVE, 100}, {P_DTONE, 95}, {P_WET, 65}, {P_T1, 50}, {P_T2, 66}, {P_FB1, 96}, {P_FB2, 92}, {P_XFB, 55}, {P_MOD1, 1}, {P_MOD2, 1}, {P_DLTONE, 50}, {P_LVL1, 50}, {P_LVL2, 45}, {P_LVL3, 45},
        {P_RSIZE, 85}, {P_RTONE, 50}, {P_RMOD, 50}, {P_RMIX, 80}, {P_VOICES, 4}, END}},
    {"DARK AMBIENT", {
        {P_WAVE1, W_TRI}, {P_OSC2, 12}, {P_WAVE2, W_SINE}, {P_OSC3, -12}, {P_WAVE3, W_TRI}, {P_DETUNE, 25},
        {P_CUTOFF, 52}, {P_RES, 35}, {P_NOISE, 15}, {P_NTYPE, N_PINK}, {P_CHAOS, 8},
        {P_ATK, 105}, {P_DEC, 110}, {P_SUS, 85}, {P_REL, 115},
        {P_L1RATE, 25}, {P_L1DEPTH, 40}, {P_L1WAVE, LW_SINE}, {P_L1DEST, D_CUTOFF},
        {P_L2RATE, 45}, {P_L2DEPTH, 3}, {P_L2WAVE, LW_SINE}, {P_L2DEST, D_PITCH}, {P_WET, 58}, {P_T1, 100}, {P_T2, 116}, {P_FB1, 72}, {P_FB2, 66}, {P_DLTONE, 30}, {P_MOD1, 30}, {P_MOD2, 35}, {P_PAN1, -80}, {P_PAN2, 80},
        {P_RSIZE, 95}, {P_RTONE, 35}, {P_RMOD, 60}, {P_RMIX, 95}, {P_RSHIM, 20}, {P_VOICES, 4}, END}},
    {"DIGITAL COLLAPSE", {
        {P_NOISE, 40}, {P_NTYPE, N_DIGI}, {P_WAVE1, W_SQR}, {P_PW, 15}, {P_SYNC, S_3}, {P_OSC3, 17}, {P_WAVE3, W_SQR},
        {P_FM, 30}, {P_CUTOFF, 110}, {P_RES, 20}, {P_ATK, 0}, {P_DEC, 45}, {P_SUS, 40}, {P_REL, 50},
        {P_RRATE, 105}, {P_RDEPTH, 70}, {P_RSMOOTH, 0}, {P_RDEST, D_FM}, {P_DTYPE, X_DECIM}, {P_DRIVE, 35}, {P_WET, 30}, {P_T1, 38}, {P_FB1, 60}, {P_DLTONE, 85},
        {P_RSIZE, 50}, {P_RTONE, 60}, {P_RMOD, 25}, {P_RMIX, 75}, {P_VOICES, 4}, END}},
    {"NOISE BURST", {
        {P_LVL1, 20}, {P_LVL2, 0}, {P_LVL3, 0}, {P_NOISE, 100}, {P_NTYPE, N_WHITE}, {P_CUTOFF, 95}, {P_RES, 60},
        {P_ENVF, 70}, {P_ATK, 0}, {P_DEC, 72}, {P_SUS, 0}, {P_REL, 62}, {P_DTYPE, X_HARD}, {P_DRIVE, 75}, {P_WET, 40}, {P_T1, 58}, {P_T2, 80}, {P_FB1, 50}, {P_FB2, 45},
        {P_RSIZE, 75}, {P_RTONE, 55}, {P_RMOD, 30}, {P_RMIX, 75}, END}},
    {"RADIO INT", {
        {P_RING, 70}, {P_NOISE, 60}, {P_NTYPE, N_CRACKLE}, {P_OSC2, 29}, {P_WAVE2, W_SINE}, {P_WAVE1, W_SINE},
        {P_LVL1, 30}, {P_CUTOFF, 100}, {P_RES, 50},
        {P_RRATE, 95}, {P_RDEPTH, 60}, {P_RSMOOTH, 40}, {P_RDEST, D_OSC2},
        {P_L1RATE, 95}, {P_L1DEPTH, 50}, {P_L1WAVE, LW_SQR}, {P_L1DEST, D_LEVEL}, {P_DTYPE, X_CRUSH}, {P_DRIVE, 30}, {P_DTONE, 55}, {P_WET, 35}, {P_T1, 64}, {P_FB1, 55}, {P_MOD1, 65}, {P_MOD2, 50},
        {P_RSIZE, 70}, {P_RTONE, 50}, {P_RMOD, 70}, {P_RMIX, 80}, {P_VOICES, 4}, END}},
    {"SUBHARMONIC", {
        {P_OSC1, -12}, {P_WAVE1, W_SINE}, {P_SUB, 100}, {P_OSC2, -24}, {P_WAVE2, W_TRI}, {P_LVL1, 55}, {P_LVL2, 40}, {P_LVL3, 0},
        {P_CUTOFF, 45}, {P_RES, 25}, {P_ENVF, 30}, {P_ATK, 10}, {P_DEC, 80}, {P_SUS, 70}, {P_REL, 80},
        {P_L1RATE, 20}, {P_L1DEPTH, 25}, {P_L1WAVE, LW_SINE}, {P_L1DEST, D_CUTOFF}, {P_DTYPE, X_SOFT}, {P_DRIVE, 25}, {P_DTONE, 40}, {P_WET, 15}, {P_T1, 90}, {P_FB1, 35}, {P_DLTONE, 35},
        {P_RSIZE, 85}, {P_RTONE, 30}, {P_RMOD, 20}, {P_RMIX, 75}, {P_VOICES, 4}, END}},
    {"CHAOTIC MACHINE", {
        {P_CHAOS, 80}, {P_XMOD, 50}, {P_FM, 35}, {P_SYNC, S_2}, {P_NOISE, 25}, {P_NTYPE, N_METAL},
        {P_CUTOFF, 85}, {P_RES, 60},
        {P_RRATE, 90}, {P_RDEPTH, 55}, {P_RSMOOTH, 20}, {P_RDEST, D_CUTOFF},
        {P_L1RATE, 75}, {P_L1DEPTH, 50}, {P_L1WAVE, LW_SQR}, {P_L1DEST, D_PITCH},
        {P_L2RATE, 60}, {P_L2DEPTH, 50}, {P_L2WAVE, LW_SAW}, {P_L2DEST, D_RES}, {P_DTYPE, X_FUZZ}, {P_DRIVE, 50}, {P_WET, 45}, {P_DMODE, DM_PARALLEL}, {P_XFB, 40}, {P_FB1, 70}, {P_FB2, 65}, {P_T1, 48}, {P_T2, 61}, {P_LVL1, 50}, {P_LVL2, 45}, {P_LVL3, 45},
        {P_RSIZE, 80}, {P_RTONE, 55}, {P_RMOD, 50}, {P_RMIX, 80}, {P_VOICES, 4}, END}},
    /* v1.0: VOICES, GLIDE, ENV MOD, WIDTH */
    {"GHOST CHOIR", {
        {P_VOICES, 4}, {P_VSPREAD, 30}, {P_WAVE1, W_SAW}, {P_OSC2, 12}, {P_WAVE2, W_TRI}, {P_OSC3, 7}, {P_WAVE3, W_SAW},
        {P_DETUNE, 14}, {P_LVL1, 55}, {P_LVL2, 45}, {P_LVL3, 35}, {P_NOISE, 12}, {P_NTYPE, N_PINK},
        {P_CUTOFF, 60}, {P_RES, 30}, {P_ENVF, 35}, {P_ATK, 95}, {P_DEC, 100}, {P_SUS, 80}, {P_REL, 108},
        {P_L1RATE, 22}, {P_L1DEPTH, 30}, {P_L1WAVE, LW_SINE}, {P_L1DEST, D_CUTOFF}, {P_CHAOS, 6},
        {P_WET, 55}, {P_DMODE, DM_PARALLEL}, {P_T1, 96}, {P_T2, 110}, {P_FB1, 62}, {P_FB2, 58}, {P_DLTONE, 35},
        {P_MOD1, 35}, {P_MOD2, 40}, {P_PAN1, -100}, {P_PAN2, 100}, {P_WIDTH, 95},
        {P_RSIZE, 95}, {P_RTONE, 45}, {P_RMOD, 60}, {P_RMIX, 90}, {P_RSHIM, 35}, END}},
    {"ACID TUNNEL", {
        {P_GLIDE, 40}, {P_OSC1, -12}, {P_WAVE1, W_SAW}, {P_LVL1, 90}, {P_LVL2, 0}, {P_LVL3, 0}, {P_SUB, 40},
        {P_CUTOFF, 38}, {P_RES, 82}, {P_ENVF, 75}, {P_ATK, 0}, {P_DEC, 55}, {P_SUS, 20}, {P_REL, 50},
        {P_EDEST, D_RES}, {P_EAMT, 30}, {P_VELS, 60},
        {P_DTYPE, X_FUZZ}, {P_DRIVE, 55}, {P_DTONE, 70}, {P_WET, 30}, {P_T1, 62}, {P_T2, 75}, {P_FB1, 55},
        {P_FB2, 40}, {P_MOD1, 15}, {P_WIDTH, 70},
        {P_RSIZE, 70}, {P_RTONE, 55}, {P_RMOD, 20}, {P_RMIX, 75}, END}},
    {"BROKEN CHORDS", {
        {P_VOICES, 4}, {P_VSPREAD, 60}, {P_WAVE1, W_SQR}, {P_PW, 30}, {P_OSC2, 12}, {P_WAVE2, W_SQR}, {P_LVL3, 0},
        {P_NOISE, 20}, {P_NTYPE, N_CRACKLE}, {P_CUTOFF, 92}, {P_RES, 35}, {P_ATK, 0}, {P_DEC, 70}, {P_SUS, 25}, {P_REL, 70},
        {P_EDEST, D_PITCH}, {P_EAMT, -25}, {P_RRATE, 70}, {P_RDEPTH, 25}, {P_RSMOOTH, 30}, {P_RDEST, D_CUTOFF},
        {P_DTYPE, X_CRUSH}, {P_DRIVE, 40}, {P_DMIX, 75}, {P_WET, 45}, {P_DMODE, DM_PARALLEL}, {P_T1, 58},
        {P_T2, 72}, {P_FB1, 55}, {P_FB2, 50}, {P_XFB, 25}, {P_MOD1, 55}, {P_MOD2, 45}, {P_PAN1, -100}, {P_PAN2, 100},
        {P_WIDTH, 90},
        {P_RSIZE, 80}, {P_RTONE, 60}, {P_RMOD, 40}, {P_RMIX, 85}, END}},
    {"FM BELLS", {
        {P_VOICES, 4}, {P_WAVE1, W_SINE}, {P_OSC2, 19}, {P_WAVE2, W_SINE}, {P_LVL1, 100}, {P_LVL2, 0}, {P_LVL3, 45},
        {P_WAVE3, W_SINE}, {P_OSC3, 24}, {P_FM, 20}, {P_CUTOFF, 118}, {P_RES, 10}, {P_ATK, 0}, {P_DEC, 98}, {P_SUS, 15}, {P_DTYPE, X_SOFT}, {P_DRIVE, 35},
        {P_REL, 100}, {P_EDEST, D_FM}, {P_EAMT, 70}, {P_VELS, 50}, {P_L2RATE, 60}, {P_L2DEPTH, 2}, {P_L2WAVE, LW_SINE},
        {P_L2DEST, D_PITCH}, {P_WET, 40}, {P_DMODE, DM_PARALLEL}, {P_T1, 80}, {P_T2, 98}, {P_FB1, 55}, {P_FB2, 50},
        {P_DLTONE, 60}, {P_PAN1, -70}, {P_PAN2, 70}, {P_WIDTH, 80},
        {P_RSIZE, 92}, {P_RTONE, 70}, {P_RMOD, 40}, {P_RMIX, 90}, {P_RSHIM, 25}, END}},
    /* v1.1: harsh noise, after a field recording the user sent (XV_0283): dense and loud all the way, broadband, in
     * sections that jump every second or so (RANDOM, no smoothing), metallic stacks, buzzing gates, feedback whistles */
    {"STATIC WALL", {
        {P_LVL1, 20}, {P_LVL2, 0}, {P_LVL3, 0}, {P_NOISE, 100}, {P_NTYPE, N_PINK}, {P_ATK, 0}, {P_SUS, 100}, {P_REL, 40},
        {P_FTYPE, F_BP}, {P_CUTOFF, 84}, {P_RES, 72},
        {P_RRATE, 72}, {P_RDEPTH, 75}, {P_RSMOOTH, 0}, {P_RDEST, D_CUTOFF},
        {P_L1RATE, 118}, {P_L1DEPTH, 20}, {P_L1WAVE, LW_RAND}, {P_L1DEST, D_LEVEL},
        {P_DTYPE, X_FUZZ}, {P_DRIVE, 90}, {P_DTONE, 80}, {P_WET, 20}, {P_T1, 10}, {P_FB1, 70},
        {P_RSIZE, 40}, {P_RTONE, 70}, {P_RMIX, 75}, {P_WIDTH, 20}, {P_VOICES, 4}, END}},
    {"SHORTWAVE", {
        {P_WAVE1, W_SINE}, {P_WAVE2, W_SINE}, {P_OSC1, 12}, {P_OSC2, 19}, {P_RING, 90}, {P_LVL1, 30}, {P_LVL2, 40},
        {P_LVL3, 0}, {P_SYNC, S_2}, {P_NOISE, 70}, {P_NTYPE, N_WHITE}, {P_CUTOFF, 120}, {P_RES, 80}, {P_ATK, 0},
        {P_SUS, 100}, {P_RRATE, 80}, {P_RDEPTH, 90}, {P_RSMOOTH, 15}, {P_RDEST, D_OSC2},
        {P_L1RATE, 38}, {P_L1DEPTH, 40}, {P_L1WAVE, LW_SINE}, {P_L1DEST, D_CUTOFF},
        {P_L2RATE, 112}, {P_L2DEPTH, 25}, {P_L2WAVE, LW_SQR}, {P_L2DEST, D_LEVEL},
        {P_DTYPE, X_CRUSH}, {P_DRIVE, 45}, {P_WET, 30}, {P_T1, 4}, {P_FB1, 100}, {P_DLTONE, 90},
        {P_RSIZE, 55}, {P_RMIX, 75}, {P_WIDTH, 25}, {P_VOICES, 4}, END}},
    {"CIRCUIT BENT", {
        {P_WAVE1, W_SQR}, {P_PW, 20}, {P_SYNC, S_23}, {P_OSC2, 31}, {P_OSC3, -5}, {P_FM, 75}, {P_XMOD, 60}, {P_CHAOS, 60},
        {P_NOISE, 45}, {P_NTYPE, N_METAL}, {P_CUTOFF, 112}, {P_RES, 30}, {P_ATK, 0}, {P_SUS, 100},
        {P_RRATE, 85}, {P_RDEPTH, 80}, {P_RSMOOTH, 0}, {P_RDEST, D_FM},
        {P_L1RATE, 90}, {P_L1DEPTH, 60}, {P_L1WAVE, LW_SQR}, {P_L1DEST, D_OSC2},
        {P_DTYPE, X_DECIM}, {P_DRIVE, 50}, {P_WET, 25}, {P_T1, 20}, {P_FB1, 80},
        {P_RSIZE, 35}, {P_RMIX, 75}, {P_WIDTH, 25}, {P_VOICES, 4}, END}},
    {"BUZZ GATE", {
        {P_OSC1, -24}, {P_WAVE1, W_SAW}, {P_WAVE2, W_SQR}, {P_OSC2, -12}, {P_LVL1, 80}, {P_LVL2, 70}, {P_SUB, 60},
        {P_NOISE, 60}, {P_NTYPE, N_METAL}, {P_CUTOFF, 112}, {P_RES, 40}, {P_ATK, 0}, {P_SUS, 100}, {P_REL, 30},
        {P_L1RATE, 121}, {P_L1DEPTH, 85}, {P_L1WAVE, LW_SQR}, {P_L1DEST, D_LEVEL},
        {P_RRATE, 68}, {P_RDEPTH, 60}, {P_RSMOOTH, 0}, {P_RDEST, D_CUTOFF},
        {P_L2RATE, 50}, {P_L2DEPTH, 50}, {P_L2WAVE, LW_SAW}, {P_L2DEST, D_NOISE},
        {P_DTYPE, X_HARD}, {P_DRIVE, 85}, {P_RSIZE, 30}, {P_RMIX, 75}, {P_WIDTH, 20}, {P_VOICES, 4}, END}},
    {"FEEDBACK WHISTLE", {
        {P_LVL1, 25}, {P_WAVE1, W_SINE}, {P_LVL2, 0}, {P_LVL3, 0}, {P_NOISE, 80}, {P_NTYPE, N_PINK}, {P_ATK, 0},
        {P_SUS, 100}, {P_FTYPE, F_BP}, {P_CUTOFF, 92}, {P_RES, 97},
        {P_T1, 40}, {P_FB1, 90}, {P_T2, 55}, {P_FB2, 85}, {P_XFB, 30}, {P_DMODE, DM_PARALLEL}, {P_DLTONE, 95},
        {P_WET, 45}, {P_MOD1, 40}, {P_MOD2, 60},
        {P_L1RATE, 30}, {P_L1DEPTH, 25}, {P_L1WAVE, LW_TRI}, {P_L1DEST, D_CUTOFF},
        {P_RRATE, 74}, {P_RDEPTH, 45}, {P_RSMOOTH, 0}, {P_RDEST, D_CUTOFF},
        {P_DTYPE, X_SOFT}, {P_DRIVE, 60}, {P_RSIZE, 45}, {P_RMIX, 75}, {P_WIDTH, 25}, {P_VOICES, 4}, END}},
    {"HARSH WALL", {
        {P_OSC1, -12}, {P_WAVE1, W_SAW}, {P_WAVE2, W_SAW}, {P_OSC2, 1}, {P_DETUNE, 60}, {P_FM, 90}, {P_XMOD, 90},
        {P_RING, 50}, {P_CHAOS, 100}, {P_NOISE, 85}, {P_NTYPE, N_PINK}, {P_CUTOFF, 116}, {P_RES, 60}, {P_ATK, 0},
        {P_SUS, 100}, {P_RRATE, 60}, {P_RDEPTH, 70}, {P_RSMOOTH, 0}, {P_RDEST, D_DRIVE},
        {P_L1RATE, 100}, {P_L1DEPTH, 35}, {P_L1WAVE, LW_RAND}, {P_L1DEST, D_CUTOFF},
        {P_DTYPE, X_FUZZ}, {P_DRIVE, 100}, {P_DTONE, 92},
        {P_WET, 35}, {P_DMODE, DM_SERIES}, {P_T1, 30}, {P_FB1, 95}, {P_T2, 45}, {P_FB2, 90}, {P_XFB, 40},
        {P_RSIZE, 50}, {P_RMIX, 75}, {P_WIDTH, 30}, {P_VOICES, 4}, END}},
    /* v1.3: TEXTURE, LOOP, MASTER TAPE */
    {"AMP FEEDBACK", {   /* a guitar left leaning on its amp */
        {P_OSC1, -12}, {P_WAVE1, W_SAW}, {P_OSC2, 7}, {P_WAVE2, W_SAW}, {P_OSC3, 0}, {P_LVL1, 45}, {P_LVL2, 35},
        {P_LVL3, 30}, {P_DETUNE, 12}, {P_CUTOFF, 92}, {P_RES, 25}, {P_ATK, 20}, {P_SUS, 100}, {P_REL, 95},
        {P_TXTYPE, TX_FEEDBACK}, {P_TXMOT, 55}, {P_TXTONE, 65}, {P_TXLVL, 85},
        {P_DTYPE, X_FUZZ}, {P_DRIVE, 55}, {P_DTONE, 70}, {P_WET, 20}, {P_T1, 80}, {P_FB1, 45},
        {P_RSIZE, 70}, {P_RTONE, 50}, {P_RMIX, 75}, {P_TSAT, 40}, {P_TWOB, 15}, {P_VOICES, 4}, END}},
    {"NO INPUT", {       /* the output patched back into the input, the filter swept */
        {P_OSCLVL, 15}, {P_WAVE1, W_SINE}, {P_FTYPE, F_BP}, {P_CUTOFF, 76}, {P_RES, 70}, {P_ATK, 0}, {P_SUS, 100},
        {P_LOOP, 85}, {P_L1RATE, 18}, {P_L1DEPTH, 45}, {P_L1WAVE, LW_TRI}, {P_L1DEST, D_CUTOFF},
        {P_RRATE, 40}, {P_RDEPTH, 30}, {P_RSMOOTH, 70}, {P_RDEST, D_RES},
        {P_DTYPE, X_HARD}, {P_DRIVE, 45}, {P_WET, 30}, {P_T1, 50}, {P_FB1, 60}, {P_T2, 72}, {P_FB2, 50},
        {P_RSIZE, 55}, {P_RMIX, 75}, {P_TWOB, 30}, {P_TSAT, 30}, END}},
    {"DEAD RADIO", {     /* a dark sine under a dial that never finds a station */
        {P_OSC1, -24}, {P_WAVE1, W_SINE}, {P_LVL1, 85}, {P_LVL2, 0}, {P_LVL3, 35}, {P_WAVE3, W_TRI}, {P_CUTOFF, 70},
        {P_ATK, 80}, {P_SUS, 100}, {P_REL, 110},
        {P_TXTYPE, TX_STATIC}, {P_TXMOT, 50}, {P_TXTONE, 55}, {P_TXLVL, 100},
        {P_RSIZE, 85}, {P_RTONE, 40}, {P_RMOD, 50}, {P_RMIX, 85}, {P_TWOB, 45}, {P_TTONE, 60}, {P_TDMG, 55}, {P_VOICES, 4}, END}},
    {"GROUND LOOP", {    /* the mains in the amp, a jack that will not sit */
        {P_OSCLVL, 40}, {P_OSC1, -12}, {P_WAVE1, W_SQR}, {P_LVL2, 0}, {P_LVL3, 0}, {P_CUTOFF, 80}, {P_RES, 40},
        {P_ATK, 0}, {P_SUS, 100},
        {P_TXTYPE, TX_HUM}, {P_TXMOT, 55}, {P_TXTONE, 75}, {P_TXLVL, 90},
        {P_DTYPE, X_FUZZ}, {P_DRIVE, 50}, {P_WET, 25}, {P_T1, 45}, {P_FB1, 55},
        {P_RSIZE, 40}, {P_RMIX, 75}, {P_TSAT, 50}, {P_VOICES, 4}, END}},
    {"DYING CABLE", {    /* a drone through a lead about to give up */
        {P_OSC1, -12}, {P_WAVE1, W_SAW}, {P_OSC2, 12}, {P_WAVE2, W_SQR}, {P_DETUNE, 20}, {P_SUB, 50}, {P_CUTOFF, 95},
        {P_RES, 35}, {P_ATK, 0}, {P_SUS, 100},
        {P_TXTYPE, TX_CABLE}, {P_TXMOT, 60}, {P_TXTONE, 40}, {P_TXLVL, 80},
        {P_DTYPE, X_SOFT}, {P_DRIVE, 40}, {P_RSIZE, 60}, {P_RMIX, 75}, {P_TWOB, 20}, {P_TTONE, 30}, {P_VOICES, 4}, END}},
    {"STEEL SCRAPE", {   /* a contact mic on a sheet of steel, in a big room */
        {P_OSCLVL, 50}, {P_OSC1, -24}, {P_WAVE1, W_TRI}, {P_LVL2, 0}, {P_LVL3, 0}, {P_NOISE, 20}, {P_NTYPE, N_BROWN},
        {P_CUTOFF, 75}, {P_ATK, 60}, {P_SUS, 100}, {P_REL, 100},
        {P_TXTYPE, TX_SCRAPE}, {P_TXMOT, 50}, {P_TXTONE, 50}, {P_TXLVL, 100}, {P_DTYPE, X_SOFT}, {P_DRIVE, 45},
        {P_RSIZE, 88}, {P_RTONE, 55}, {P_RMOD, 40}, {P_RMIX, 80}, {P_RSHIM, 15}, {P_TSAT, 30}, {P_VOICES, 4}, END}},
    {"POWER DRILL", {    /* the motor bogging down, crushed; play the keys to set its speed */
        {P_OSCLVL, 0}, {P_TXTYPE, TX_MOTOR}, {P_TXMOT, 60}, {P_TXTONE, 70}, {P_TXLVL, 95},
        {P_DTYPE, X_CRUSH}, {P_DRIVE, 40}, {P_DMIX, 60}, {P_WET, 20}, {P_T1, 35}, {P_FB1, 50},
        {P_RSIZE, 35}, {P_RMIX, 75}, {P_TDMG, 30}, END}},
    {"SHRED WALL", {     /* a wall torn to pieces and taped back together */
        {P_OSC1, -12}, {P_WAVE1, W_SQR}, {P_LVL1, 40}, {P_LVL2, 0}, {P_LVL3, 0}, {P_NOISE, 50}, {P_NTYPE, N_WHITE},
        {P_CUTOFF, 110}, {P_ATK, 0}, {P_SUS, 100},
        {P_TXTYPE, TX_SHRED}, {P_TXMOT, 70}, {P_TXTONE, 70}, {P_TXLVL, 100},
        {P_DTYPE, X_FUZZ}, {P_DRIVE, 80}, {P_DTONE, 85},
        {P_RSIZE, 30}, {P_RMIX, 75}, {P_TSAT, 80}, {P_TTONE, 30}, {P_VOICES, 4}, END}},
    {"HOWLROUND", {      /* a mic in front of the speaker, the room answering */
        {P_OSCLVL, 55}, {P_OSC1, -24}, {P_WAVE1, W_SINE}, {P_LVL2, 0}, {P_LVL3, 0}, {P_CUTOFF, 100}, {P_RES, 50},
        {P_ATK, 40}, {P_SUS, 100},
        {P_TXTYPE, TX_HOWL}, {P_TXMOT, 45}, {P_TXTONE, 60}, {P_TXLVL, 100}, {P_LOOP, 45},
        {P_WET, 35}, {P_T1, 60}, {P_FB1, 70}, {P_T2, 85}, {P_FB2, 60}, {P_DMODE, DM_PARALLEL},
        {P_RSIZE, 80}, {P_RMIX, 80}, {P_TWOB, 25}, {P_VOICES, 4}, END}},
    {"INIT", {   /* a blank start, the last sound: three oscillators on the note, four voices, filter open; no noise,
                  * modulation, texture, loop, drive, delays, reverb or tape */
        {P_OSC2, 0}, {P_OSC3, 0}, {P_DETUNE, 0}, {P_CUTOFF, 127}, {P_RES, 0}, {P_ATK, 0}, {P_SUS, 100}, {P_REL, 30},
        {P_VOICES, 4}, {P_NOISE, 0}, {P_TXLVL, 0}, {P_LOOP, 0}, {P_DRIVE, 0}, {P_WET, 0}, {P_RMIX, 0}, {P_RSHIM, 0},
        {P_TSAT, 0}, {P_TWOB, 0}, {P_TTONE, 0}, {P_TDMG, 0}, END}},
};
#define AB_NFACTORY ((uint32_t)(sizeof AB_FACTORY / sizeof AB_FACTORY[0]))

static void ab_preset_values(uint32_t k, int16_t *p)   /* factory preset k as a full parameter set */
{
    const ab_set_t *s;
    uint32_t i;
    for (i = 0; i < P_COUNT; i++)
        p[i] = AB_P[i].def;
    for (s = AB_FACTORY[k].set; s->p >= 0; s++)
        p[s->p] = s->v;
}
