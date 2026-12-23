/* what the stage's tests share: the game round stage.c, as fakes that write
 * each call into notes, a word a call. the calls every start, load, stop,
 * unload or step of play makes write theirs only while detail is set. so a
 * test of a mode reads as the mode's own calls, and the parts have tests of
 * their own. include this after stage.c */
#ifndef TESTS_STAGE_WORLD_H
#define TESTS_STAGE_WORLD_H

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "check.h"

#ifdef SA_US
#define SOUND_END return 0
#else
#define SOUND_END return
#endif

static char notes[8192];
static int detail;

static void note(const char *format, ...)
{
    size_t length = strlen(notes);
    va_list args;

    va_start(args, format);
    vsnprintf(notes + length, sizeof(notes) - length, format, args);
    va_end(args);
    strncat(notes, " ", sizeof(notes) - strlen(notes) - 1);
}

static void notes_clear(void)
{
    notes[0] = 0;
}

/* the notes since the last look */
#define CHECK_NOTES(expected)                                                  \
    do {                                                                       \
        CHECK_STR(notes, expected);                                            \
        notes_clear();                                                         \
    } while (0)

#define NOTED(name, word)                                                      \
    void name(void)                                                            \
    {                                                                          \
        note(word);                                                            \
    }
#define DETAILED(name, word)                                                   \
    void name(void)                                                            \
    {                                                                          \
        if (detail) {                                                          \
            note(word);                                                        \
        }                                                                      \
    }
#define SOUNDED(name, word)                                                    \
    SOUND_DONE name(void)                                                      \
    {                                                                          \
        note(word);                                                            \
        SOUND_END;                                                             \
    }

/* the words one part of the stage's step leaves */
#define RUN_ACTION "step hud2 "
#define RUN_FIELD "step hud1 "
#define RUN_STILL "draw hud timer "
#define STOP "endsound killsound stop "
#define UNLOAD "destroy "
/* a start of play, as world_setup's Sonic and as one in the mystic ruins */
#define BEGIN "start place:0:-9:16:4 keep:-9:6000 "
#define BEGIN_FIELD "start ruins place:0:0:0:0 "
#ifdef SA_US
#define LOAD "load rings tstop heap "
#define LOAD_FIELD "load tstop heap "
#define HISTORY ""
#else
#define LOAD "load fadein rings tstop heap restarted "
#define LOAD_FIELD "load fadein tstop heap restarted "
#define HISTORY "history "
#endif

/* tasks */
static struct task made[64];
static struct task_work made_work[64];
static struct task_motion made_motion[64];
static long long made_extra[64][2];
static Uint16 made_flags[64];
static int made_level[64];
static int made_count;
static int no_tasks;
static struct task *task_gone;
static struct task *task_killed;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task;

    if (no_tasks) {
        return NULL;
    }
    CHECK(made_count < 64);
    task = &made[made_count];
    memset(task, 0, sizeof(*task));
    memset(&made_work[made_count], 0, sizeof(made_work[0]));
    memset(&made_motion[made_count], 0, sizeof(made_motion[0]));
    task->step = step;
    task->work = (flags & TASK_WORK) ? &made_work[made_count] : NULL;
    task->motion = (flags & TASK_MOTION) ? &made_motion[made_count] : NULL;
    task->extra = (flags & TASK_EXTRA) ? made_extra[made_count] : NULL;
    made_flags[made_count] = flags;
    made_level[made_count] = level;
    made_count++;
    return task;
}

/* the task made with step, or NULL. there is at most one */
static struct task *made_with(void (*step)(struct task *task))
{
    struct task *found = NULL;
    int i;

    for (i = 0; i < made_count; i++) {
        if (made[i].step == step) {
            CHECK_PTR(found, NULL);
            found = &made[i];
        }
    }
    return found;
}

static void check_made(void (*step)(struct task *task), Uint16 flags, int level)
{
    struct task *task = made_with(step);

    CHECK(task != NULL);
    CHECK_INT(made_flags[task - made], flags);
    CHECK_INT(made_level[task - made], level);
}

void task_destroy(struct task *task)
{
    task_gone = task;
}

void task_kill(struct task *task)
{
    task_killed = task;
}

/* the pads: each scan takes the presses and the quit the test set for it */
static PDS_PERIPHERAL pads[2];
static Uint32 scan_press[2][8];
static Bool scan_quit[8];
static int scans;
static int scan_scripted;
static Bool quit_now;

void pad_scan(void)
{
    if (detail) {
        note("scan");
    }
    if (scan_scripted) {
        pads[0].press = scan_press[0][scans & 7];
        pads[1].press = scan_press[1][scans & 7];
        quit_now = scan_quit[scans & 7];
    }
    scans++;
}

Bool pad_quit_pressed(int unused)
{
    CHECK_INT(unused, 0);
    return quit_now;
}

void pad_set_quit_pressed(Bool pressed)
{
    quit_now = pressed;
}

void pad_enable_player(Uint8 player)
{
    if (detail) {
        note("padon:%d", player);
    }
}

void pad_disable_player(Uint8 player)
{
    note("padoff:%d", player);
}

NOTED(pad_enable, "padon")
NOTED(pad_disable, "padoff")

/* fades: each step takes the next of the results the test set, then 0 */
static Sint16 fade_ins[8];
static Sint16 fade_outs[8];
static Sint16 over_result;
static int fade_in_next;
static int fade_out_next;
static NJS_COLOR covered;

Sint16 fade_in_step(void)
{
    note("in");
    return fade_ins[fade_in_next++ & 7];
}

Sint16 fade_out_step(void)
{
    note("out");
    return fade_outs[fade_out_next++ & 7];
}

Sint16 game_over_step(int choice)
{
    note("over:%d", choice);
    return over_result;
}

void fade_set_cover(NJS_COLOR *color)
{
    covered = *color;
    note("cover");
}

NOTED(fade_in_start, "fadein")
NOTED(fade_out_start, "fadeout")
NOTED(game_over_start, "overstart")
NOTED(game_over_end, "overend")

/* the title card */
static Sint16 card_loaded;
static Sint16 card_done;
#ifndef SA_US
static Sint16 soon_done;

Sint16 coming_soon_step(void)
{
    note("soon");
    return soon_done;
}
#endif

Sint16 title_card_load(int frames)
{
    note("card:%d", frames);
    return card_loaded;
}

Sint16 title_card_draw(int unused)
{
    CHECK_INT(unused, 0);
    note("carddraw");
    return card_done;
}

NOTED(mission_card_create, "mission")

/* events */
static Bool event_on;
static int events_seen[8];
static int events_seen_count;

Bool event_in_control(void)
{
    return event_on;
}

Bool event_was_played(int number)
{
    int i;

    for (i = 0; i < events_seen_count; i++) {
        if (events_seen[i] == number) {
            return TRUE;
        }
    }
    return FALSE;
}

void event_load(int number)
{
    note("event:%d", number);
}

void event_flag_set(int flag)
{
    note("flag:%d", flag);
}

NOTED(event_start, "eventstart")

/* the hud */
static Sint16 lives_left;

Sint16 lives_count(void)
{
    return lives_left;
}

void lives_add(Sint16 count)
{
    note("lives:%d", count);
}

void pause_draw(enum pause_choice choice)
{
    note("pause:%d", (int)choice);
}

void pause_draw_no_restart(int choice)
{
    note("pausequit:%d", choice);
}

void present_hud(void (*draw)(void), void (*redraw)(void (*draw)(void)))
{
    CHECK(redraw == hud_redraw);
    if (draw == hud_draw_both) {
        note("hud2");
    } else {
        CHECK(draw == hud_draw);
        note("hud1");
    }
}

NOTED(lives_reset, "livesreset")
NOTED(pause_draw_no_choices, "pausebare")
NOTED(hud_draw, "hud")
NOTED(hud_draw_timer, "timer")
NOTED(hud_reset, "hudreset")
NOTED(ring_reset, "rings")
NOTED(time_start, "tstart")
NOTED(time_stop, "tstop")
NOTED(play_time_reset, "playtime")
NOTED(overlay_stage_clear, "banner")
DETAILED(time_reset, "treset")
DETAILED(time_step, "tick")
DETAILED(ring_reset_stagger, "stagger")
DETAILED(score_reset, "score")

static int whole_minutes = 9;
static int whole_seconds;

void time_set_whole(int minutes, int seconds)
{
    note("time:%d:%d", minutes, seconds);
    whole_minutes = minutes;
    whole_seconds = seconds;
}

void time_get_whole(Uint8 *minutes, Uint8 *seconds)
{
    *minutes = whole_minutes;
    *seconds = whole_seconds;
}

/* a frame's steps */
static Float elapsed;
static void (*on_step)(void);

void task_step_all(void)
{
    note("step");
    if (on_step != NULL) {
        on_step();
    }
}

void frame_wait_step(int left)
{
    note("wait:%d", left);
}

void frame_pacing_init(int interval, int steps)
{
    if (detail) {
        note("start:%d:%d", interval, steps);
    } else {
        note("start");
    }
}

Float timer_elapsed(void)
{
    return elapsed;
}

Float timer_lap(void)
{
    return 12.75F;
}

Bool collision_mesh_update(void)
{
    if (detail) {
        note("mesh");
    }
    return FALSE;
}

NOTED(task_draw_all, "draw")
NOTED(task_destroy_all, "destroy")
NOTED(task_destroy_levels_0_to_6, "stop")
NOTED(heap_init, "heap")
DETAILED(task_init, "tasks")
DETAILED(present_step, "present")
DETAILED(present_second, "second")
DETAILED(timer_mark, "mark")
DETAILED(thread_yield, "yield")
DETAILED(thread_init, "threads")
DETAILED(thread_destroy_all, "nothreads")
DETAILED(collision_collide_all, "collide")
DETAILED(collision_clear_lists, "clearlists")
DETAILED(particle_run, "particles")
DETAILED(particle_draw_all, "particledraw")
DETAILED(particle_free_all, "particlefree")
DETAILED(particle_create_pools, "pools")

Bool collision_mesh_init(void)
{
    if (detail) {
        note("meshes");
    }
    return TRUE;
}

void particle_init(struct particle *buffer, Uint32 count)
{
    CHECK_PTR(buffer, stage_particles);
    if (detail) {
        note("particles:%d", (int)count);
    }
}

void njPrintC(Int loc, const char *text)
{
    note("%d,%d:%s", (int)(loc >> 16), (int)(loc & 0xffff), text);
}

void njPrintD(Int loc, Int value, Int digits)
{
    note("%d,%d:%d/%d", (int)(loc >> 16), (int)(loc & 0xffff), (int)value,
         (int)digits);
}

/* each of the stage's texts starts with its number */
void text_print(Int loc, const char *text)
{
    note("%d,%d:text%d", (int)(loc >> 16), (int)(loc & 0xffff), text[0]);
}

/* sound */
int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    note("se:%d", se);
    return 0;
}

SOUND_DONE sound_resume(int unused)
{
    note("resume:%d", unused);
    SOUND_END;
}

void stream_request_music(int music)
{
    note("music:%d", music);
}

void stream_request_interlude(int music)
{
    note("interlude:%d", music);
}

SOUNDED(sound_end_act, "endsound")
SOUNDED(sound_kill_all, "killsound")
SOUNDED(sound_pause, "pausesound")
SOUNDED(sound_mute, "mute")
SOUNDED(sound_unmute, "unmute")
NOTED(stream_destroy, "nostream")
NOTED(stream_reset, "resetstream")
DETAILED(sound_load_stage, "sounds")

/* the land and the textures */
void world_change_act(Sint16 by)
{
    note("world%+d", by);
}

void placement_change_act(Sint16 by)
{
    note("placements%+d", by);
}

void camera_change_act(Sint16 by)
{
    note("camera%+d", by);
}

void world_load_act(int stage, int act)
{
    if (detail) {
        note("land:%d:%d", stage, act);
    }
}

void world_release_act(int stage, int act)
{
    if (detail) {
        note("noland:%d:%d", stage, act);
    }
}

Bool texture_load_act(Uint16 stage_act)
{
    if (detail) {
        note("act:%x", stage_act);
    }
    return TRUE;
}

Bool texture_release_act(Uint16 stage_act)
{
    if (detail) {
        note("noact:%x", stage_act);
    }
    return TRUE;
}

void texture_load_character(int character)
{
    if (detail) {
        note("character:%d", character);
    }
}

void texture_release_character(int character)
{
    note("nocharacter:%d", character);
}

void texture_load_regular(int set)
{
    if (detail) {
        note("regular:%d", set);
    }
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &press_start_texlist);
    note("pvm:%s", name);
}

void loader_read_character_motions(int character)
{
    note("motions:%d", character);
}

void njSetFogColor(Uint32 color)
{
    if (detail) {
        note("fog:%d", (int)color);
    }
}

void njGenerateFogTable3(NJS_FOG_TABLE fog, Float near, Float far)
{
    CHECK_PTR(fog, fog_table);
    if (detail) {
        note("fog:%d:%d", (int)near, (int)far);
    }
}

void njSetFogTable(NJS_FOG_TABLE fog)
{
    CHECK_PTR(fog, fog_table);
}

void njGarbageTexture(NJS_TEXMEMLIST *list, Uint32 count)
{
    CHECK_PTR(list, texmemlist);
    if (detail) {
        note("garbage:%d", (int)count);
    }
}

void njSetBackColor(Uint32 color1, Uint32 color2, Uint32 color3)
{
    if (detail) {
        note("back:%d:%d:%d", (int)color1, (int)color2, (int)color3);
    }
}

NOTED(loader_read_stage_files, "load")
NOTED(download_reset, "dlreset")
DETAILED(download_start, "dlstart")
DETAILED(download_end, "dlend")
DETAILED(world_compute_bounds, "bounds")
DETAILED(world_reset_gravity, "gravity")
DETAILED(texture_release_all, "noall")
DETAILED(texture_release_characters, "nocharacters")
DETAILED(texture_release_regular, "noregular")
DETAILED(texture_release_stage, "nostage")
DETAILED(texture_load_stage, "stage")
DETAILED(light_load_act, "lights")
DETAILED(restart_clear, "norestart")
DETAILED(camera_create, "camera")
DETAILED(object_init, "objects")
DETAILED(animal_icons_create, "icons")
DETAILED(program_select_init, "programs")
DETAILED(player_clear_slots, "slots")

struct task *talk_create_manager(void)
{
    if (detail) {
        note("talk");
    }
    return NULL;
}

Bool path_create_manager(void)
{
    if (detail) {
        note("paths");
    }
    return TRUE;
}

Bool knuckles_pick_pieces(void)
{
    note("pieces");
    return TRUE;
}

NOTED(fishing_reset, "fishing")

/* the save and the story */
static Bool file_there;
static struct save card_saves[SAVE_COUNT];
static struct save *card_peek;
static int movie_result;

Bool save_file_exists(void)
{
    return file_there;
}

struct save *save_peek(void)
{
    note("peek");
    return card_peek;
}

int save_read(void)
{
    note("read");
    return 0;
}

int save_write_wait(void)
{
    note("write");
    return 0;
}

int save_update_write_wait(void)
{
    note("update");
    return 0;
}

int movie_play(int list)
{
    note("movie:%d", list);
    return movie_result;
}

void story_mark_cleared(int stage)
{
    note("cleared:%d", stage);
}

void story_set_character(int character)
{
    note("storycharacter:%d", character);
}

void story_set_next_stage(int section)
{
    note("section:%d", section);
}

void vmu_request(int request)
{
    note("vmu:%d", request);
}

NOTED(save_reset_all, "newsaves")
NOTED(save_load, "loadsave")
NOTED(progress_init, "progress")
NOTED(chao_reset, "chao")
NOTED(story_enable, "story")
NOTED(story_step, "storystep")
NOTED(story_start_act, "storyact")
#ifndef SA_US
NOTED(history_write, "history")
NOTED(history_restart, "restarted")
NOTED(debug_name_frame, "nameframe")
#endif

/* the players */
static struct task_work player;
static struct task_motion player_moves;
static struct task player_task;
static Bool restart_kept;
static struct task_work *placed_in;

struct task *player_get_task(Uint8 slot)
{
    CHECK_INT(slot, 0);
    return &player_task;
}

void player_set_mode(Uint8 slot, Uint8 mode)
{
    note("mode:%d:%d", slot, mode);
}

Bool player_set_history(Uint8 slot, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(steps, 0);
    CHECK_PTR(ang, NULL);
    note("place:%d:%d:%d:%d", slot, (int)pos->x, (int)pos->y, (int)pos->z);
    return TRUE;
}

Bool restart_keep_this_act(void)
{
    return restart_kept;
}

void restart_restore(NJS_POINT3 *pos, struct angles *ang)
{
    pos->x = 7.0F;
    pos->y = 8.0F;
    pos->z = 9.0F;
    ang->y = 0x700;
    note("restore");
}

void restart_save(NJS_POINT3 *pos, struct angles *ang)
{
    note("keep:%d:%x", (int)pos->x, (unsigned)ang->y);
}

#define PLACED(name, word)                                                     \
    void name(struct task_work *work)                                          \
    {                                                                          \
        placed_in = work;                                                      \
        note(word);                                                            \
    }
PLACED(station_square_place_player, "square")
PLACED(egg_carrier_place_player, "carrier")
PLACED(mystic_ruins_place_player, "ruins")
PLACED(past_place_player, "past")

/* a world in play: Sonic in the beach's first act, with lives to spare and
 * a step to a frame */
static void world_setup(void)
{
    notes_clear();
    per_info[0] = &pads[0];
    per_info[1] = &pads[1];
    frame_step_count = 1;
    lives_left = 4;
    demo_event = -1;
    game_mode = GAME_MODE_ACTION;
    character_current = CHARACTER_SONIC;
    stage_current = STAGE_BEACH;
    act_current = 0;
    stage_previous = STAGE_STATION_SQUARE;
    act_previous = 3;
    recording_kind = RECORDING_OFF;
    player_task.work = &player;
    player_work[0] = &player;
    player_motion[0] = &player_moves;
    pad_choose_buttons = PDD_DGT_TA | PDD_DGT_ST;
}

#endif
