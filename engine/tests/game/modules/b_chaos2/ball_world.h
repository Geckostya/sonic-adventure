/* what Chaos 2's ball stands in: the boss with his shapes and his record,
 * player 0, and counts of what the ball asks for */
#ifndef TESTS_GAME_B_CHAOS2_BALL_WORLD_H
#define TESTS_GAME_B_CHAOS2_BALL_WORLD_H

#include "system/frame.h"
#include "system/port.h"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define SOUNDS 0x200

static NJS_MATRIX stack[16];
static struct task boss;
static struct task_work body, hero;
static struct task_motion boss_motion;
static struct collision_work boss_collision;
static struct collision_shape boss_shapes[BOSS_SHAPES];
static struct chaos chaos;
static struct chaos_form params;
static Angle to_player; /* what chaos_angle_to_player answers */
static int played[SOUNDS], shakes, shapes_row, splashes, splash_count, ripples,
    trails, emeralds, emeralds_home, childless, destroyed, brains, trees;
static int landing_beads, trail_beads;
static Float splash_size, material[4];
static NJS_OBJECT *tree;
static NJS_POINT3 tree_at, tree_x, tree_y;
static NJS_ARGB color, tree_color;
static NJS_POINT3 brain_at;
static int sprites, balls;
static NJS_POINT3 sprite_at, sprite_z;
static Float sprite_size;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_PTR(parent, &boss);
    return task_create(flags, 1, step);
}

struct task *chaos_create_child(Uint16 flags, void (*step)(struct task *task),
                                struct task *parent, NJS_POINT3 *offset)
{
    CHECK_PTR(offset, NULL);
    return task_create_child(flags, step, parent);
}

struct task *chaos_create_task(int level, void (*step)(struct task *task),
                               struct task *source, NJS_POINT3 *offset)
{
    CHECK_INT(level, 2);
    CHECK_PTR(offset, NULL);
    if (step == chaos2_ripple_step) {
        CHECK_PTR(source, &boss);
        ripples++;
    } else {
        CHECK_PTR(step, chaos2_trail_step);
        CHECK((struct child *)source >= children);
        trails++;
    }
    return NULL;
}

void task_destroy(struct task *task)
{
    CHECK((struct child *)task >= children);
    task->step = NULL;
    destroyed++;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, &boss);
    childless++;
}

void brain_once_step(struct task *task)
{
    brain_at = task->work->pos;
    CHECK_FLOAT(task->work->scl.x, 1.0F);
    brains++;
}

void chaos2_beads_create(struct task *parent, int count, Float scale)
{
    CHECK_PTR(parent, &boss);
    if (count == 10) {
        CHECK_FLOAT(scale, 0.2F);
        landing_beads++;
    } else {
        CHECK_INT(count, 2);
        CHECK_FLOAT(scale, 0.08F);
        trail_beads++;
    }
}

void chaos_effect_splash(struct task_work *work, int count, Float size,
                         Float height)
{
    CHECK(work != NULL);
    CHECK_FLOAT(height, 0.0F);
    splash_count = count;
    splash_size = size;
    splashes++;
}

struct task *chaos_emerald_create(NJS_POINT3 *home, int slot)
{
    CHECK_INT(slot, emeralds);
    CHECK_PTR(home, &boss_points[10 + slot].pos);
    emeralds++;
    return NULL;
}

void chaos_emerald_return_all(void)
{
    emeralds_home++;
}

Angle chaos_angle_to_player(struct task_work *work, int player)
{
    CHECK_PTR(work, &body);
    CHECK_INT(player, 0);
    return to_player;
}

void chaos2_set_shapes(struct task_work *work, int row)
{
    CHECK_PTR(work, &body);
    shapes_row = row;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK(se >= 0 && se < SOUNDS);
    CHECK_INT(id + priority + volume, 0);
    CHECK_FLOAT(y, y);
    (void)x;
    (void)z;
    played[se]++;
    return 0;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK(power == 3 ? freq == 15 && time == 0
                     : power == 4 && freq == 45 && time == 2);
    shakes++;
}

void set_material(NJS_ARGB *mat)
{
    color = *mat;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material[0] = alpha;
    material[1] = red;
    material[2] = green;
    material[3] = blue;
}

void draw_tree(NJS_OBJECT *object)
{
    tree = object;
    tree_at = placed(0.0F, 0.0F, 0.0F);
    tree_x = placed(1.0F, 0.0F, 0.0F);
    tree_y = placed(0.0F, 1.0F, 0.0F);
    tree_color = color;
    trees++;
}

void chaos2_ball_sprite_draw(struct task_work *work)
{
    CHECK(work != NULL);
    balls++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &shadow_sprite);
    CHECK_INT(n, 0);
    CHECK_INT((int)attr, NJD_SPRITE_ALPHA);
    CHECK_FLOAT(sp->sx, sp->sy);
    sprite_size = sp->sx;
    sprite_at = placed(0.0F, 0.0F, 0.0F);
    sprite_z = placed(0.0F, 0.0F, 1.0F);
    sprites++;
}

static void world_begin(int mode)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&body, 0, sizeof body);
    memset(&hero, 0, sizeof hero);
    memset(&boss_motion, 0, sizeof boss_motion);
    memset(&chaos, 0, sizeof chaos);
    memset(boss_shapes, 0, sizeof boss_shapes);
    memset(played, 0, sizeof played);
    memset(&params, 0, sizeof params);
    shakes = splashes = splash_count = ripples = trails = emeralds =
        emeralds_home = childless = destroyed = brains = trees = landing_beads =
            trail_beads = sprites = balls = 0;
    shapes_row = -1;
    to_player = 0;
    boss_collision.shapes = boss_shapes;
    body.collision = &boss_collision;
    body.mode = (Sint8)mode;
    boss.work = &body;
    boss.motion = &boss_motion;
    boss_work = &body;
    player_work[0] = &hero;
    chaos_record = &chaos;
    params.model_y = 5.0F;
    params.height = 40.0F;
    params.full_scale = 2.0F;
    chaos_params = &params;
    boss_next_mode = boss_last_mode = boss_return_mode = -1;
    brain_shown = 1;
    frame_step = 0;
    frame_later_draws = FALSE;
}

#endif
