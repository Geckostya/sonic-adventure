/* the hooks' bodies. a hook is a call made at a fixed place in a run. native.h
 * declares each, and prelude.h declares those the game's C calls. the bodies
 * down to native_hook_voice_request do nothing but serve the run's script
 * (debug.c): its option, a stage's step, and the voices and music it traces.
 * one that answers gives 0, but the opening's gives 1 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "native.h"

extern uint16_t character_current;
static int character_wanted = -1;

const char native_hook_usage[] = "[--script FILE] [--character N] ";

/* --script FILE, the run's script (debug.c) */
int native_hook_option(int argc, char **argv)
{
    if (argc > 2 && !strcmp(argv[1], "--script")) {
        native_debug_open(argv[2]);
        return 2;
    }
    /* --character N, who plays the target's act: 0 Sonic, 2 Tails,
     * 3 Knuckles, 5 Amy, 6 Gamma, 7 Big */
    if (argc > 2 && !strcmp(argv[1], "--character")) {
        character_wanted = atoi(argv[2]);
        return 2;
    }
    return 0;
}

/* a script gives the run's pads */
int native_hook_run_start(void)
{
    return native_debug_scripted();
}

void native_hook_run_end(void)
{
}

int native_hook_pads(void)
{
    return 0;
}

void native_hook_pad_scan(void *pad)
{
    (void)pad;
}

void native_hook_pad_scanned(void)
{
}

/* the opening ends into the target's act, played by the character
 * --character names */
int native_hook_opening(void)
{
    if (character_wanted >= 0) {
        character_current = (uint16_t)character_wanted;
    }
    return 1;
}

int native_hook_clock(uint32_t *count)
{
    (void)count;
    return 0;
}

void native_hook_date(uint32_t count)
{
    (void)count;
}

void native_hook_textures_released(void *texlist)
{
    (void)texlist;
}

/* a frame of play that reads the disc runs three steps on the console, not
 * two. stage_run_action gives a frame one step more when its second ends
 * 1.9 vsyncs or longer after the frame began, by the SH-4's timer 1, and a
 * read of the disc takes the console longer than that. a stage's first
 * frame reads where a task of its loads textures as it starts, as Speed
 * Highway's and Ice Cap's do and Red Mountain's doesn't. here the timer's
 * registers read as zeros and no frame is late, so the frame would run its
 * two. the step's count in a frame then lies one off the console's from
 * there on, and what runs on a frame's first step alone, as the camera's
 * fit to the ground does, runs on the other step: a demo's player, whose
 * heading follows the camera, parts from its recording. so a frame whose
 * first two steps read the disc clears its limit, as a cone's slope does
 * (stage_run_action) */
extern int frame_step;
extern int stage_limit_cleared;
static unsigned frame_reads;

void native_hook_stage_start(void)
{
}

void native_hook_stage_step(void)
{
    native_debug_stage_step();
    if (frame_step == 1 && native_disc_reads() != frame_reads) {
        stage_limit_cleared = 1;
    }
}

void native_hook_frame_end(void)
{
}

void native_hook_frame_waited(void)
{
    frame_reads = native_disc_reads();
}

void native_hook_task_flags(unsigned int flags)
{
    (void)flags;
}

void native_hook_task_parent(void *parent)
{
    (void)parent;
}

void native_hook_task_alloc(void *task, int level, void *step, void *root_step)
{
    (void)task;
    (void)level;
    (void)step;
    (void)root_step;
}

void native_hook_task_destroy(void *task)
{
    (void)task;
}

void native_hook_heap_free(void *memory)
{
    (void)memory;
}

void native_hook_texture_load(const char *name)
{
    (void)name;
}

void native_hook_music_request(int music)
{
    native_debug_asked("music", music);
}

void native_hook_voice_request(int voice)
{
    native_debug_asked("voice", voice);
}

/* the hooks round the loads and the sound calls. marks.py renames the game's
 * own definition of each with the prefix native_real_ */
int native_real_loader_read_prs(char *name, void *dest);
int native_real_loader_read_file(char *name, void *dest);
int native_real_sound_play(int, int, int, int);
int native_real_sound_play_at(int, int, int, int, float, float, float);
int native_real_sound_play_held(int, int, int, int);
int native_real_sound_play_for(int, int, int, int, int);
int native_real_sound_play_at_for(int, int, int, int, float, float, float, int);
int native_real_sound_play_around(int, int, int, int, float, float, float,
                                  float, int);
void native_real_sound_stop(int);
void native_real_sound_stop_id(int);
void native_real_sound_set_volume(int, int);
void native_real_sound_set_pan(int, int);
void native_real_sound_set_pitch(int, int);
void native_real_sound_mute(void);
void native_real_sound_unmute(void);

int loader_read_prs(char *name, void *dest)
{
    return native_real_loader_read_prs(name, dest);
}

int loader_read_file(char *name, void *dest)
{
    return native_real_loader_read_file(name, dest);
}

int sound_play(int se, int id, int priority, int volume)
{
    return native_real_sound_play(se, id, priority, volume);
}

int sound_play_at(int se, int id, int priority, int volume, float x, float y,
                  float z)
{
    return native_real_sound_play_at(se, id, priority, volume, x, y, z);
}

int sound_play_held(int se, int id, int priority, int volume)
{
    return native_real_sound_play_held(se, id, priority, volume);
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    return native_real_sound_play_for(se, id, priority, volume, updates);
}

int sound_play_at_for(int se, int id, int priority, int volume, float x,
                      float y, float z, int updates)
{
    return native_real_sound_play_at_for(se, id, priority, volume, x, y, z,
                                         updates);
}

int sound_play_around(int se, int id, int priority, int volume, float x,
                      float y, float z, float radius, int updates)
{
    return native_real_sound_play_around(se, id, priority, volume, x, y, z,
                                         radius, updates);
}

void sound_stop(int se)
{
    native_real_sound_stop(se);
}

void sound_stop_id(int id)
{
    native_real_sound_stop_id(id);
}

void sound_set_volume(int id, int volume)
{
    native_real_sound_set_volume(id, volume);
}

void sound_set_pan(int id, int pan)
{
    native_real_sound_set_pan(id, pan);
}

void sound_set_pitch(int id, int pitch)
{
    native_real_sound_set_pitch(id, pitch);
}

void sound_mute(void)
{
    native_real_sound_mute();
}

void sound_unmute(void)
{
    native_real_sound_unmute();
}
