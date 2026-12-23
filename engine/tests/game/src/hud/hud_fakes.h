/* the fakes the tests of src/hud/hud.c share. each test includes hud.c
 * whole, then this header, and covers its own part of the file:
 * hud_counters.c the rings, lives, combo, time and their draws, and
 * hud_score.c the score screens. the draws trace each sprite and material,
 * the tasks are records a case steps by hand, and the stage, character and
 * pad are what a case sets */
#ifndef ENGINE_TESTS_GAME_SRC_HUD_HUD_FAKES_H
#define ENGINE_TESTS_GAME_SRC_HUD_HUD_FAKES_H

#include "check.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "system/port.h"

/* ---- the trace ------------------------------------------------------------ */

static char trace[65536];

static void add(const char *format, ...)
{
    size_t used = strlen(trace);
    va_list args;

    if (used + 128 > sizeof trace) {
        return;
    }
    if (used != 0) {
        trace[used++] = ' ';
    }
    va_start(args, format);
    vsnprintf(trace + used, sizeof trace - used, format, args);
    va_end(args);
}

static Bool traced(const char *text)
{
    return strstr(trace, text) != NULL;
}

static int count_traced(const char *text)
{
    int count = 0;
    const char *at = trace;

    while ((at = strstr(at, text)) != NULL) {
        count++;
        at += strlen(text);
    }
    return count;
}

/* ---- draws ---------------------------------------------------------------- */

/* each sprite drawn: its picture, place, scale and priority, as
 * "spr:N@X,Y*SX,SY/PRI". the sprite's angle, when NJD_SPRITE_ANGLE draws
 * it, follows as "^ANG", and NJD_SPRITE_COLOR as "c". the sprite itself is
 * kept, for its texlist */
static NJS_SPRITE *sprite_drawn;
/* the last sprite's texture list as it drew: a sprite on the drawer's stack
 * is gone once the drawer returns */
static NJS_TEXLIST *sprite_drawn_tlist;

/* which of hud.c's sprites each draw took, apart from the trace: as
 * "NAME[I]:N/ATTR", one after another. the score screens' sprites share
 * their stubbed zeros, so only this tells them apart */
static char sprite_log[8192];

#define SPRITES(list) ((int)(sizeof(list) / sizeof((list)[0])))

static void log_sprite(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    static const struct {
        NJS_SPRITE *first;
        int count;
        const char *name;
    } arrays[] = {
        {mission_sprites, SPRITES(mission_sprites), "mission"},
        {trial_sprites, SPRITES(trial_sprites), "trial"},
        {mole_sprites, SPRITES(mole_sprites), "mole"},
        {act_sprites, SPRITES(act_sprites), "act"},
        {board_sprites, SPRITES(board_sprites), "board"},
        {shoot_sprites, SPRITES(shoot_sprites), "shoot"},
        {cart_sprites, SPRITES(cart_sprites), "cart"},
#ifdef SA_US
        {&mission_result_sprite_other, 1, "other"},
#endif
        {&field_label_sprite, 1, "label"},
    };
    size_t used = strlen(sprite_log);
    const char *name = NULL;
    int index = 0;
    int i;

    for (i = 0; i < (int)SPRITES(arrays); i++) {
        /* one past the last counts for mission_sprites, whose [3] is drawn */
        if (sp >= arrays[i].first &&
            sp < arrays[i].first + arrays[i].count + (i == 0)) {
            name = arrays[i].name;
            index = (int)(sp - arrays[i].first);
            break;
        }
    }
    /* the frames' and the numbers' own sprites go unlogged */
    if (i == (int)SPRITES(arrays) || used + 64 > sizeof sprite_log) {
        return;
    }
    snprintf(sprite_log + used, sizeof sprite_log - used, "%s%s[%d]:%d/%x",
             used != 0 ? " " : "", name, index, (int)n, (unsigned)attr);
}

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    log_sprite(sp, n, attr);
    sprite_drawn = sp;
    /* past mission_sprites' three, read nothing */
    if (sp == &mission_sprites[SPRITES(mission_sprites)]) {
        add("spr:%d@past/%g", (int)n, pri);
        return;
    }
    sprite_drawn_tlist = sp->tlist;
    add("spr:%d@%g,%g*%g,%g/%g%s", (int)n, sp->p.x, sp->p.y, sp->sx, sp->sy,
        pri, attr & NJD_SPRITE_COLOR ? "c" : "");
    if (attr & NJD_SPRITE_ANGLE) {
        add("^%x", (unsigned)(Uint16)sp->ang);
    }
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    add("mat:%g,%g,%g,%g", alpha, red, green, blue);
}

static int filter;

void njTextureFilterMode(Int mode)
{
    filter = mode;
    add("filter:%d", (int)mode);
}

static NJS_TEXLIST *texture_set;

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture_set = texlist;
    return 1;
}

static NJS_ARGB constant;

void njSetConstantMaterial(NJS_ARGB *color)
{
    constant = *color;
    add("const:%g,%g,%g,%g", color->a, color->r, color->g, color->b);
}

/* ---- sound ---------------------------------------------------------------- */

/* hud.c plays every sound with no id, priority or volume */
int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    add("play:%d", se);
    return 0;
}

/* ---- tasks ---------------------------------------------------------------- */

static struct task tasks[8];
static struct task_work works[8];
static Uint8 extras[8][TASK_EXTRA_SIZE];
static int tasks_made;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task = &tasks[tasks_made & 7];

    memset(task, 0, sizeof *task);
    task->step = step;
    if (flags & TASK_WORK) {
        memset(&works[tasks_made & 7], 0, sizeof works[0]);
        task->work = &works[tasks_made & 7];
    }
    if (flags & TASK_EXTRA) {
        memset(extras[tasks_made & 7], 0, sizeof extras[0]);
        task->extra = extras[tasks_made & 7];
    }
    add("task:%x:%d", flags, level);
    tasks_made++;
    return task;
}

static struct task *killed;

void task_kill(struct task *task)
{
    killed = task;
    add("kill");
}

/* ---- the stage, the character and the pad --------------------------------- */

static enum stage_group group = STAGE_GROUP_ACTION;

enum stage_group stage_group(void)
{
    return group;
}

static int character;

int get_character(void)
{
    return character;
}

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

static Bool board_on;

Bool board_active(void)
{
    return board_on;
}

static Bool cart_on;

Bool cart_active(void)
{
    return cart_on;
}

static Bool paused;

Bool stage_paused(void)
{
    return paused;
}

void hud_draw_board_labels(void)
{
    add("labels");
}

void hud_draw_board_score(int value)
{
    add("bscore:%d", value);
}

/* every case starts from a clean hud: no trace, no tasks, an action stage
 * as Sonic, and every count, flag and time at 0 */
static void hud_setup(void)
{
    trace[0] = '\0';
    sprite_log[0] = '\0';
    tasks_made = 0;
    killed = NULL;
    group = STAGE_GROUP_ACTION;
    character = CHARACTER_SONIC;
    stage_act = 0;
    board_on = FALSE;
    cart_on = FALSE;
    paused = FALSE;
    hud_hidden = 0;
    rings_shown = 0;
    lives_shown = 0;
    rings = 0;
    lives = 0;
    score = 0;
    frame_step = 0;
    time_minutes = time_seconds = time_frames = 0;
    time_running = TRUE;
    combo = combo_timer = 0;
    ring_blink = 0;
    beep_timer = 0;
    menu_state.trial[0] = 0;
}

#endif
