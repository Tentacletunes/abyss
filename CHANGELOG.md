# Changelog

## 1.4
- USB audio (from NYMA): the FM-1 shows up on a computer as an audio input, ABYSS FM-1, next to its MIDI port (class
  compliant, no driver; 16-bit stereo, 44.1 or 48 kHz). It carries exactly what the FM-1 plays, after MASTER.
  Audio and MIDI are two USB functions (macOS 15 needs that); the USB serial console is no longer shown.

## 1.3
- TEXTURE (page after NOISE): a second, stereo noise source with eight types: FEEDBACK (a guitar amp howling,
  tuned against a live feedback recording; follows the note held), SHRED, HOWL, HUM, CABLE (also cuts the whole
  sound out), STATIC, SCRAPE, MOTOR (follows the note held). MOTION, TONE, LEVEL; each type has its own picture.
- LOOP: the output fed back into its own input, through its own filter (CUTOFF and RESONANCE pick the howl), the
  effects and the tape again; a limiter keeps a runaway bounded.
- MASTER TAPE (FX, after FX CHAIN), at the very end of everything: SATURATE, WOBBLE, WEAR, DAMAGE.
- MIX page: OSC, NOISE, TEXTURE, LOOP as four faders.
- Nine presets (21-29): AMP FEEDBACK, NO INPUT, DEAD RADIO, GROUND LOOP, DYING CABLE, STEEL SCRAPE, POWER DRILL,
  SHRED WALL, HOWLROUND. INIT stays the last sound (now 30), with no texture, loop, effects or tape. The 20 older
  presets sound exactly as before. Program change numbers of user sounds move up by nine (30+).
- MIDI CC 35-44 for the new parameters.
- Presets play four voices, except ACID TUNNEL, NOISE BURST, NO INPUT and POWER DRILL (MONO). Two to four voices
  keep more of their level (-3 dB at four instead of -6): a single note on a four-voice sound is close to MONO's.
- DRONE: the keys toggle their notes - a tap turns a note on (it keeps sounding, its key stays lit), a second tap
  turns it off. With every voice taken, turn one off before adding another. MONO: a new key replaces the note.

## 1.2
- New preset 21 INIT: a blank start to build your own sound (three oscillators on the note played, 4 voices,
  filter open; no noise, LFOs, drive, delays or reverb), with a clean scope scene. Program change numbers of user
  sounds move up by one (21+).

## 1.1.1
- The home page (OSC 1) shows the scene of the sound that is playing (it always showed preset 1's).

## 1.1
- New screens: magenta and cyan on black (Rajdhani). Every page has a live picture on the left (wire mountains and
  a sun for the oscillators, a sphere of static for NOISE, the OSC 1 x OSC 2 figure for CROSS, the filter's own
  curve, the envelope, the drive's curve, echo tunnels, reverb rings, LFO ribbons, the voices, a goniometer, a MIDI
  socket) and its four values on the right with bars. A value turned is shown big over its picture; GLO keeps it.
- Every preset has its own living scene that moves with the sound (PRESETS page and knob).
- An intro at power-on with the keys' light sweep; buttons with a job glow, SAVE breathes on the PRESETS page.
- REVERB (from NYMA): 0.8 s to 60 s, FREEZE, MOD, TONE, SHIMMER. FX CHAIN: drive, delays and reverb in any order.
  REVERB MIX as a modulation target. Every factory preset in a big reverb (75-95 % mix, longer and shimmering
  on DARK AMBIENT, GHOST CHOIR and FM BELLS).
- Six harsh noise presets (15-20): STATIC WALL, SHORTWAVE, CIRCUIT BENT, BUZZ GATE, FEEDBACK WHISTLE, HARSH WALL:
  dense and loud all the way, in sections that jump every second or so, metallic stacks, buzzing gates, whistles.
  Program change numbers of user sounds move up by six (20+).
- Every parameter on its own MIDI CC; CC OUT (MIDI page) sends knob turns over USB. MIDI CH, BEND, CLOCK moved to
  the new MIDI page, outside the page round: EDIT twice (FILTER, then MIDI).
- Saving fades the sound out and in around the flash erase (a soft dip, no click).
- SAVE held at power-on: erase the memory (user sounds, last sound, MIDI settings) after a second SAVE.

## 1.0.1
- Update mode by hand: hold OCT− and OCT+ at power-on through a 3 s countdown (for the rescue tool, backups).
- The install handshake as current felucca-bsp answers it: M-VAVE's updater sees `FM-1_130`, Felucca's and the
  hub's installers the whole `FM-1_1300` (backport of felucca-bsp's `ota.c` handshake;
  `tools/fm1_install.py` and the rescue tool updated to match).
- `fmhub.json` for The Firmware Hub; README: where ABYSS keeps its data.

## 1.0
- VOICES: MONO or 2–4 voices, with SPREAD and GLIDE (CC 5).
- MIDI clock sync for LFO 1, LFO 2, RANDOM and the delays; START restarts the LFOs.
- 4 new factory sounds: GHOST CHOIR, ACID TUNNEL, BROKEN CHORDS, FM BELLS.
- The boot log is written once per start; `docs/INSTALL.md`; the version on the splash.

## Milestone 6
- TRS MIDI IN; MIDI CCs, pitch bend, program change, sustain, velocity.
- ENV MOD and OUTPUT pages (stereo WIDTH, MIDI CH, BEND); the last sound and the MIDI settings kept over a
  power-off.
