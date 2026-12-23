/* the Egg Viper's fight for the tests of modules/b_egm3/egg_viper.c: his
 * task, his needles, the disc's records his code writes through or walks, a
 * floor, and fakes that log what he asks. include it after the game's file */
#ifndef TESTS_GAME_B_EGM3_VIPER_H
#define TESTS_GAME_B_EGM3_VIPER_H

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "draw/model.h"

/* the first tasks: he and his needles. a test's own come after */
#define VIPER (&children[0].task)
#define VIPER_BODY CHILD(0)
#define NEEDLE(i) (&children[1 + (i)].task)
#define NEEDLE_BODY(i) CHILD(1 + (i))
#define FIRST 3 /* the first task a case makes */

/* ---- the disc's records -------------------------------------------------- */

#ifdef NONMATCHING
#define MATRICES 51
NJS_MATRIX egg_viper_matrices[MATRICES];
#else
#define MATRICES 47
NJS_MATRIX egg_viper_matrices[MATRICES];
NJS_MATRIX egg_viper_anchor_matrix, egg_viper_node_matrices[16];
#endif
NJS_POINT3 *egg_viper_segment_pos[EGG_VIPER_SEGMENTS];
struct angles *egg_viper_segment_ang[EGG_VIPER_SEGMENTS];
struct task *egg_viper_task;
struct task *egg_viper_needles[EGG_VIPER_NEEDLES];
struct task *egg_viper_segments[EGG_VIPER_SEGMENTS];
static NJS_OBJECT figure;
static NJS_COLOR pillar_uvs[PILLAR_UVS];
static NJS_MESHSET pillar_set = {.vertuv = pillar_uvs};
static NJS_MODEL pillar_model = {.meshsets = &pillar_set};
static NJS_OBJECT pillar = {.model = &pillar_model};
NJS_OBJECT *egg_viper_objects[8] = {&figure, &figure, &figure, &figure,
                                    &figure, &figure, &figure, &figure};
NJS_OBJECT *egg_viper_eggman_objects[1] = {&figure};
static NJS_MOTION motion_of_11 = {.nbFrame = 11}; /* 10 steps from 0 */
static NJS_MOTION motion_of_41 = {.nbFrame = 41};
NJS_MOTION *egg_viper_motions[5] = {&motion_of_11, &motion_of_11, &motion_of_11,
                                    &motion_of_11, &motion_of_11};
NJS_MOTION *egg_viper_eggman_motions[1] = {&motion_of_41};
NJS_OBJECT *egg_viper_effect_objects[5] = {&figure, &figure, &figure, &figure,
                                           &pillar};
NJS_MOTION *egg_viper_effect_motions[1] = {&motion_of_11};
static NJS_TEXLIST texlist;
NJS_TEXLIST *egg_viper_effect_texlists[5] = {&texlist, &texlist, &texlist,
                                             &texlist, &texlist};
static NJS_SPRITE picture = {.tlist = &texlist};
static struct egg_viper_sprite effect_sprite = {5, &picture, 0};
struct egg_viper_sprite *egg_viper_sprites[5] = {&effect_sprite, &effect_sprite,
                                                 &effect_sprite, &effect_sprite,
                                                 &effect_sprite};
NJS_MATERIAL joint_light_material[1];
NJS_COLOR arena_smoke_uvs[ARENA_SMOKE_UVS];
#ifdef NONMATCHING
union draw_colors draw_colors;
#else
Uint32 draw_palettes[DRAW_PALETTES][DRAW_PALETTE_ENTRIES * 2];
#endif

/* ---- the fakes ----------------------------------------------------------- */

static struct egg_viper_record own;
static struct egg_viper_record needle_own[EGG_VIPER_NEEDLES];
static struct task_motion hero_motion;
static NJS_MATRIX stack[32];
extern Sint32 _stack_size_;
static Float floor_from, floor_to, row_middle; /* the panels standing, by z */
static int bombs, saved, retries, pads_on, pads_off;
static NJS_POINT3 bomb_at;
static Float bomb_scale;

int floor_standing_at(Float x, Float z)
{
    (void)x;
    return z >= floor_from && z <= floor_to;
}

Float floor_row_middle(Float x)
{
    CHECK(x == FLOOR_ROW_X || x == -FLOOR_ROW_X);
    return row_middle;
}

void floor_panel_break(Float x, Float z)
{
    say("break %.0f %.0f;", x, z);
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    bomb_at = *pos;
    bomb_scale = scale;
    bombs++;
}

void enemy_save_pos(struct task_work *work, struct lockon_target *record)
{
    CHECK(work != NULL);
    CHECK(record != NULL);
    saved++;
}

int stage_get_retries(void)
{
    return retries;
}

void stream_request_voice(int voice)
{
    say("voice %d;", voice);
}

struct task *tikal_hint_create(struct script_page *pages, Sint32 voice)
{
    CHECK(pages != NULL);
    say("hint %d;", voice);
    return NULL;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    (void)id;
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    say("held %x;", se);
    return 0;
}

void sound_stop_id(int id)
{
    (void)id;
    say("stop;");
}

void pad_enable(void)
{
    pads_on++;
}

void pad_disable(void)
{
    pads_off++;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK(parent != NULL);
    return task_create(flags, 1, step);
}

void task_destroy_children(struct task *task)
{
    CHECK(task != NULL);
    say("destroy children;");
}

/* ---- the fight ----------------------------------------------------------- */

static void viper_begin(int mode)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 32, 0);
    roll_all(0.5F);
    made = FIRST;
    memset(&own, 0, sizeof own);
    memset(needle_own, 0, sizeof needle_own);
    memset(&hero_motion, 0, sizeof hero_motion);
    player_motion[0] = &hero_motion;
    for (i = 0; i < FIRST; i++) {
        children[i].task.work = CHILD(i);
        children[i].task.motion = &children[i].motion;
        children[i].body.work.collision = &children[i].collision;
        children[i].collision.shapes = children[i].shapes;
    }
    VIPER->extra = &own;
    VIPER_BODY->mode = mode;
    egg_viper_task = VIPER;
    for (i = 0; i < EGG_VIPER_NEEDLES; i++) {
        NEEDLE(i)->extra = &needle_own[i];
        NEEDLE_BODY(i)->tick = i;
        egg_viper_needles[i] = NEEDLE(i);
    }
    for (i = 0; i < MATRICES; i++) {
        njUnitMatrix(&egg_viper_matrices[i]);
    }
    memset(&picture, 0, sizeof picture);
    picture.tlist = &texlist;
    own.step = 1;
    health = last_health = 7;
    hit_wait = 0;
    hit_burst = script_next = FALSE;
    viper_shown = TRUE;
    energy_misses = eggman_said = 0;
    hint_showing = FALSE;
    palette_busy = FALSE;
    egg_viper_energy_time = 240;
    egg_viper_camera_next = egg_viper_camera_ready = FALSE;
    floor_from = -480.0F;
    floor_to = 480.0F;
    row_middle = 0.0F;
    bombs = saved = retries = pads_on = pads_off = 0;
    frame_step = 1; /* no drawing, but where a test asks */
}

/* a mode's own steps until submode, or until the mode ends for submode -1 */
static int viper_until(int submode)
{
    int mode = VIPER_BODY->mode, steps = 0;

    do {
        viper_modes[mode](VIPER);
        CHECK(++steps < 5000);
    } while (VIPER_BODY->mode == mode && VIPER_BODY->submode != submode);
    return steps;
}

#endif
