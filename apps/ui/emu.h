// GBA emulation for the UI, on mGBA's library (libmgba).
//
// Every open game is its own emulator, fully loaded: switching games is
// instant. Only the game on screen runs. Games can be linked with an emulated
// link cable; linked games run together in one thread, in lockstep.
#ifndef COZ_EMU_H
#define COZ_EMU_H

#include <stddef.h>
#include <stdint.h>

#define EMU_W 240
#define EMU_H 160

typedef struct emu_game emu_game;

int emu_init(void); // 0 on success
int emu_available(void);

// Load a ROM. The battery save lives in sav_out; if that doesn't exist yet it
// starts as a copy of sav_in (e.g. the .sav next to the ROM), which is never
// written. Returns NULL on failure.
emu_game *emu_open(const char *rom, const char *sav_in, const char *sav_out);
void emu_close(emu_game *g); // flushes the battery save

void emu_reset(emu_game *g);
size_t emu_state_size(emu_game *g);
int emu_save_state(emu_game *g, void *buf, size_t size); // 0 on success
int emu_load_state(emu_game *g, const void *buf, size_t size);
// Snapshots: the state plus the battery save as it was, so a game that keeps
// numbered saves (Pokemon) doesn't continue from a save newer than the
// snapshot. Loading one also restores that save (written to the card at once).
size_t emu_snapshot_size(emu_game *g);
int emu_save_snapshot(emu_game *g, void *buf, size_t size); // 0 on success
int emu_load_snapshot(emu_game *g, const void *buf, size_t size);
// Loading it would change the battery save (so back the current one up first).
int emu_snapshot_changes_save(emu_game *g, const void *buf, size_t size);

// Run `frames` frames of g (and of the games linked with it), with these UI
// buttons (BTN_* mask) held on g. Audio is kept from g's first frame only.
void emu_run(emu_game *g, unsigned buttons, int frames);
// Same; heard = 0: none of these frames' sound is kept (fast-forward).
void emu_run_ex(emu_game *g, unsigned buttons, int frames, int heard);
const uint32_t *emu_frame(emu_game *g); // EMU_W x EMU_H XRGB

// Link cable: connect b to a's group (up to 4 games). Returns 0 on success.
int emu_link(emu_game *a, emu_game *b);
int emu_linked(emu_game *g); // games in g's group (1 = not linked, or g is NULL)
int emu_same_group(emu_game *a, emu_game *b); // linked together?
void emu_unlink(emu_game *g);
const uint32_t *emu_frame_peek(emu_game *g); // last converted frame (no update)

void emu_set_color_fix(int on); // GBA screen colour correction
void emu_set_volume(float v);
// Audio thread: add the emulator's audio (mono, 48 kHz) into out.
void emu_audio_mix(int16_t *out, int frames, int rate);
// How many emulated frames to run now, given dt seconds of real time: the
// GBA's 59.73 Hz, nudged by up to 0.5% to keep the sound buffer at its target
// (so sound never runs dry or overflows, whatever the screen's refresh rate).
int emu_frames_due(float dt);
// Rumble strength 0..100 the game asks for (rumble carts), as of the last emu_run.
int emu_rumble(const emu_game *g);
// Sound samples that were missing (buffer dry) while a game ran, since the
// last call; and the buffer's fill now. For the stutter log.
unsigned emu_audio_underruns(int *fill);

#endif
