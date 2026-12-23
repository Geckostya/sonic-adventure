/* modules/stg07/mirror.c: the aim from a stand to a big mirror, what its light
 * reaches, and the room's fog */
#include "check.h"

#include <ninja.h>
#include <string.h>

static void fog_generate(NJS_FOG_TABLE fog, Float n, Float f);
static void fog_on(void);
static void fog_off(void);
#define njGenerateFogTable3 fog_generate
#define njFogEnable fog_on
#define njFogDisable fog_off
#include "stg07/mirror.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

/* the tasks the tests make, in order */
#define STAND 0
#define NEXT_STAND 1
#define SNAKE 2
#define BIG 3
#define FOG_TASK 4
#define SWITCH 5
#define GLOW 6
#define PILLAR 7
#define FIRE 8

static NJS_MATRIX stack[16];
static struct task_work hero, camera;
static struct task_motion hero_motion;
static struct player hero_record;
static struct task hero_task, other_task;
static struct collision_work toucher;
static Bool editing, leaving, fog;
static Float leave_range;
static int fogs, dusts, glares, trees, models, prints;
static int modes, last_mode, overrides, restores, stopped, cleared;
static NJS_POINT3 dust_at, glare_at, set_at;
static NJS_VECTOR glare_way;
static Float fog_near_depth, fog_far_depth;
static NJS_POINT2 on_screen;
static NJS_POINT3 projected;
static NJS_MODEL *last_model;
static NJS_OBJECT *last_tree;
static NJS_POINT3 model_at, model_side, tree_at, tree_side;
static Bool model_fog, tree_fog;
static Uint16 stage_act;

static void fog_generate(NJS_FOG_TABLE table, Float n, Float f)
{
    CHECK_PTR(table, ruin_fog);
    fog_near_depth = n;
    fog_far_depth = f;
    fogs++;
}

static void fog_on(void)
{
    fog = TRUE;
}

static void fog_off(void)
{
    fog = FALSE;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leaving;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK(task != NULL);
    leave_range = range;
    return leaving;
}

struct task *player_get_task(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_task;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_record;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    last_mode = mode;
    modes++;
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    set_at.x = x;
    set_at.y = y;
    set_at.z = z;
}

void player_clear_speed(struct task_motion *motion, struct player *record)
{
    CHECK_PTR(motion, &hero_motion);
    CHECK_PTR(record, &hero_record);
    cleared++;
}

void camera_override_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(mode, CAMERA_MODE_TAIHO);
    CHECK_INT(adjust, 0);
    overrides++;
}

void camera_restore(void)
{
    restores++;
}

void sound_stop(int se)
{
    CHECK_INT(se, SE_TAIHO_TURN);
    stopped++;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(speed->x + speed->y + speed->z, 0.0F);
    CHECK_FLOAT(scale, 2.0F);
    dust_at = *pos;
    dusts++;
}

void glare_draw(NJS_POINT3 *pos, NJS_VECTOR *dir, Float size, NJS_ARGB *color)
{
    CHECK_FLOAT(size, 11.0F);
    CHECK_FLOAT(color->r + color->g + color->b, 3.0F);
    glare_at = *pos;
    glare_way = *dir;
    glares++;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    tree_at = placed(0.0F, 0.0F, 0.0F);
    tree_side = placed(1.0F, 0.0F, 0.0F);
    tree_fog = fog;
    trees++;
}

void draw_model(NJS_MODEL *model)
{
    last_model = model;
    model_at = placed(0.0F, 0.0F, 0.0F);
    model_side = placed(1.0F, 0.0F, 0.0F);
    model_fog = fog;
    models++;
}

void njPrintC(Int loc, const char *s)
{
    (void)loc;
    CHECK(s[0] == '<');
    prints++;
}

void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
    CHECK_PTR(m, NULL);
    projected = *p3;
    *p2 = on_screen;
}

static void add(void (*step)(struct task *task), Float my_id, Float aim_id,
                Float x)
{
    struct task *task = task_create(TASK_WORK, 3, step);

    task->work->scl.x = my_id;
    task->work->scl.y = aim_id;
    task->work->pos.x = x;
    task->work->pos.y = 5.0F;
    task->work->pos.z = -x;
}

static void begin(void)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&camera, 0, sizeof camera);
    player_work[0] = &hero;
    player_motion[0] = &hero_motion;
    camera_work = &camera;
    editing = leaving = FALSE;
    fog = TRUE;
    edit_mode = 0;
    fogs = dusts = glares = trees = models = prints = 0;
    modes = last_mode = overrides = restores = stopped = cleared = 0;
    on_screen.x = on_screen.y = 0.0F;
    stage_act = 0x701;
    toucher.owner = &hero_task;
    hero.pos.x = 206.0F;
    hero.pos.y = 116.0F;
    hero.pos.z = 621.0F;
    add(mirror_step, 1.0F, 9.0F, 100.0F);
    add(mirror_step, 2.0F, 1.0F, 200.0F); /* lit from the first */
    add(mirror_snake_step, 0.0F, 1.0F, 300.0F);
    add(big_mirror_step, 0.0F, 1.0F, 400.0F);
    add(ruin_act1_fog_step, 0.0F, 0.0F, 0.0F);
    add(fog_switch_step, 0.0F, 0.5F, 500.0F);
    add(fog_light_step, 0.0F, 1.0F, 600.0F);
    add(hoghasira_step, 0.0F, 1.0F, 700.0F);
    for (i = 0; i < FIRE; i++) {
        STEP_CHILD(i);
    }
}

static void touch(int i)
{
    children[i].collision.hit = &toucher;
    CHILD(i)->collision->flags |= COLLISION_HIT;
}

static void run(int i, int count)
{
    while (count-- > 0) {
        STEP_CHILD(i);
    }
}

/* player 0 aims from the first stand */
static void begin_aim(void)
{
    begin();
    CHILD(STAND)->ang.y = 0x4000;
    touch(STAND);
    run(STAND, 1);
}

/* and has found the big mirror */
static void begin_found(void)
{
    begin_aim();
    run(STAND, 1);
    on_screen.x = 340.0F;
    on_screen.y = 240.0F;
    run(BIG, 1);
}

/* ---- the stand ----------------------------------------------------------- */

TEST(a_touch_takes_the_aim)
{
    begin();
    CHECK_FLOAT(leave_range, 1000000.0F);
    run(STAND, 1);
    CHECK_FLOAT(leave_range, 25000000.0F);
    CHECK_INT(registered, 1);
    CHECK_INT(CHILD(STAND)->mode, MIRROR_WAIT);
    toucher.owner = &other_task;
    touch(STAND);
    run(STAND, 1);
    CHECK_INT(CHILD(STAND)->mode, MIRROR_WAIT);
    CHECK_INT(CHILD(STAND)->collision->flags & COLLISION_HIT, 0);
    toucher.owner = &hero_task;
    touch(STAND);
    CHILD(STAND)->ang.y = 0x1234;
    run(STAND, 1);
    CHECK_INT(CHILD(STAND)->mode, MIRROR_AIM);
    CHECK_AT(camera_place.pos, 100.0F, 15.0F, -100.0F);
    CHECK_INT(camera_place.ang.y, 0x1234);
    CHECK_INT(last_mode, PLAYER_MODE_STILL);
    CHECK_INT(overrides, 1);
    CHECK_INT(cleared, 1);
}

TEST(the_aim_holds_him_by_the_stand)
{
    begin_aim();
    camera.ang.y = 0x1000;
    run(STAND, 1);
    CHECK_AT(set_at, 100.0F, 5.0F, -110.0F);
    CHECK_INT(CHILD(STAND)->ang.y, 0x9000);
    CHECK_INT(mirror_aiming, 1);
    CHECK_INT(mirror_aim_id, 1);
    CHECK_INT(restores, 0);
    CHILD(STAND)->ang.y = 0;
    run(STAND, 1);
    CHECK_AT(set_at, 110.0F, 5.0F, -100.0F);
}

TEST(a_find_ends_the_aim_for_good)
{
    begin_found();
    run(STAND, 1);
    CHECK_INT(mirror_aiming, 0);
    CHECK_INT(mirror_found, 0);
    CHECK_INT(restores, 1);
    CHECK_INT(stopped, 1);
    CHECK_INT(last_mode, PLAYER_MODE_RESET);
    CHECK_INT(CHILD(STAND)->mode, MIRROR_WAIT);
    touch(STAND);
    run(STAND, 1);
    CHECK_INT(CHILD(STAND)->mode, MIRROR_WAIT);
    CHECK_INT(overrides, 1);
}

TEST(the_light_reaches_the_next_stand)
{
    begin_aim();
    run(STAND, 1);
    run(NEXT_STAND, 3);
    CHECK_FLOAT(mirror_lit_pos.x, 62.0F);
    CHECK_INT(dusts, 0);
    on_screen.x = 340.0F;
    on_screen.y = 240.0F;
    run(BIG, 1);
    run(NEXT_STAND, 1);
    CHECK_AT(mirror_lit_pos, 200.0F, 5.0F, -200.0F);
    CHECK_INT(dusts, 0);
    run(NEXT_STAND, 1);
    CHECK_INT(dusts, 1);
    CHECK_AT(dust_at, 200.0F, 5.0F, -200.0F);
    mirror_aim_id = 3; /* an aim from another leaves it be */
    run(NEXT_STAND, 1);
    CHECK_INT(dusts, 1);
    mirror_aim_id = 1;
    mirror_aiming = 0;
    run(NEXT_STAND, 1);
    CHECK_INT(dusts, 1);
}

TEST(the_glass_tips_with_the_camera)
{
    begin();
    camera.ang.z = 0x4000;
    run(STAND, 1);
    CHECK_PTR(last_tree, &mirror_stand_object);
    CHECK_PTR(last_model, &mirror_glass_model);
    CHECK_AT(model_side, 101.0F, 5.0F, -100.0F);
    mirror_aiming = 1;
    children[STAND].task.draw(&children[STAND].task);
    CHECK_AT(tree_side, 101.0F, 5.0F, -100.0F);
    CHECK_AT(model_side, 100.0F, 4.0F, -100.0F);
}

TEST(a_sparkling_stand_puffs_every_21_steps)
{
    begin();
    CHILD(STAND)->mode = MIRROR_SPARKLE;
    run(STAND, 20);
    CHECK_INT(dusts, 0);
    run(STAND, 1);
    CHECK_INT(dusts, 1);
    run(STAND, 21);
    CHECK_INT(dusts, 2);
    CHILD(STAND)->mode = MIRROR_STILL;
    trees = 0;
    run(STAND, 1);
    CHECK_INT(trees, 0);
}

/* ---- the big mirror ------------------------------------------------------ */

TEST(the_aim_must_come_within_40)
{
    begin_aim();
    run(STAND, 1);
    on_screen.x = 340.0F;
    on_screen.y = 200.0F;
    run(BIG, 1);
    CHECK_AT(projected, 400.0F, 17.0F, -400.0F);
    CHECK_INT(mirror_found, 0);
    CHECK_INT(glares, 0);
    on_screen.x = 340.0F + 29.0F;
    on_screen.y = 240.0F - 27.0F;
    run(BIG, 1);
    CHECK_INT(mirror_found, 1);
    CHECK_INT(mirror_lit_id, 1);
    CHECK_INT(fog_held, 0);
    CHECK_INT(glares, 1);
}

TEST(only_its_own_stands_aim_finds_it)
{
    begin();
    on_screen.x = 340.0F;
    on_screen.y = 240.0F;
    mirror_aim_id = 1;
    run(BIG, 1);
    CHECK_INT(mirror_found, 0);
    mirror_aiming = 1;
    mirror_aim_id = 2;
    run(BIG, 1);
    CHECK_INT(mirror_found, 0);
    mirror_aim_id = 1;
    run(BIG, 1);
    CHECK_INT(mirror_found, 1);
}

TEST(a_found_mirror_glares)
{
    begin_found();
    CHECK_AT(glare_at, 400.0F, 25.0F, -400.0F);
    CHECK_AT(glare_way, 0.995F, -0.0995F, 0.0F);
    CHILD(BIG)->ang.y = -0x4000;
    run(BIG, 1);
    CHECK_AT(glare_way, 0.0F, -0.0995F, 0.995F);
    CHECK_FLOAT(BIG_MIRROR(CHILD(BIG))->glow, 1.0F);
    CHECK_PTR(last_tree, &big_mirror_object);
    CHECK_INT(tree_fog, FALSE);
    CHECK_INT(fog, TRUE);
}

/* ---- what the light reaches ---------------------------------------------- */

TEST(a_snake_statue_catches_fire_once)
{
    begin();
    CHILD(SNAKE)->ang.y = 0x4000;
    run(SNAKE, 2);
    CHECK_INT(made, FIRE);
    mirror_lit_id = 1;
    editing = TRUE;
    run(SNAKE, 1);
    CHECK_INT(made, FIRE);
    CHECK_INT(prints, 1);
    editing = FALSE;
    run(SNAKE, 1);
    CHECK_INT(made, FIRE + 1);
    CHECK(children[FIRE].task.step == ruin_fire_step);
    CHECK_AT(CHILD(FIRE)->pos, 302.0F, 15.0F, -300.0F);
    models = 0;
    run(SNAKE, 3);
    CHECK_INT(made, FIRE + 1);
    CHECK_INT(models, 3);
    CHECK_AT(model_side, 300.0F, 5.0F, -301.0F);
}

TEST(a_pillar_shows_through_the_fog)
{
    begin();
    run(PILLAR, 1);
    CHECK_PTR(last_model, &ruin_pillar_2_model);
    CHECK_INT(model_fog, TRUE);
    CHECK_INT(fog, TRUE);
    CHECK_INT(registered, 1);
    mirror_lit_id = 1;
    run(PILLAR, 1);
    CHECK_INT(model_fog, FALSE);
    CHECK_INT(fog, TRUE);
}

TEST(a_glow_shows_for_its_stand)
{
    begin();
    models = 0;
    run(GLOW, 1);
    CHECK_INT(models, 0);
    mirror_aim_id = 1;
    run(GLOW, 1);
    CHECK_PTR(last_model, &ruin_light_glow_model);
    CHECK_AT(model_at, 600.0F, 5.0F, -600.0F);
    CHECK_INT(model_fog, FALSE);
    CHECK_INT(fog, TRUE);
}

/* ---- the fog ------------------------------------------------------------- */

TEST(a_held_fog_stays_close)
{
    begin();
    CHECK_FLOAT(fog_near_depth, -10.0F);
    CHECK_FLOAT(fog_far_depth, -110.0F);
    run(FOG_TASK, 1);
    CHECK_FLOAT(fog_far_depth, -108.0F);
    run(FOG_TASK, 5);
    CHECK_FLOAT(fog_far_depth, -108.0F);
    CHECK_INT((int)ruin_fog_color, 0);
}

TEST(the_fog_reaches_to_the_lit_stand)
{
    begin();
    fog_held = 0;
    mirror_lit_pos = hero.pos;
    mirror_lit_pos.x += 300.0F;
    run(FOG_TASK, 10);
    CHECK_FLOAT(fog_far_depth, -210.0F);
    run(FOG_TASK, 10);
    CHECK_NEAR(fog_far_depth, -300.0F, 10.5F);
    mirror_aiming = 1; /* an aim draws it in */
    run(FOG_TASK, 30);
    CHECK_FLOAT(fog_far_depth, -108.0F);
}

TEST(away_from_the_room_the_fog_is_white)
{
    begin();
    hero.pos.x = 206.0F + 821.0F;
    fogs = 0;
    run(FOG_TASK, 3);
    CHECK_INT(fogs, 1);
    CHECK_FLOAT(fog_far_depth, -1600.0F);
    CHECK_INT(ruin_fog_color == 0xffffffff, 1);
    hero.pos.x = 206.0F + 819.0F;
    run(FOG_TASK, 1);
    CHECK_INT((int)ruin_fog_color, 0);
    hero.pos.x = 206.0F + 821.0F;
    run(FOG_TASK, 1);
    CHECK_INT(fogs, 3);
    player_work[0] = NULL;
    run(FOG_TASK, 1);
    CHECK_INT(fogs, 3);
}

TEST(the_fog_ends_with_its_act_and_forgets)
{
    begin_found();
    run(NEXT_STAND, 1);
    CHECK_FLOAT(mirror_lit_pos.x, 200.0F);
    stage_act++;
    children[FOG_TASK].task.destructor(&children[FOG_TASK].task);
    CHECK_INT(mirror_found | mirror_aiming | mirror_aim_id | mirror_lit_id, 0);
    CHECK_AT(mirror_lit_pos, 62.0F, 127.0F, -56.0F);
    CHECK_INT(fog_held, 1);
    run(FOG_TASK, 1);
    CHECK_INT(killed, 1);
}

TEST(stepping_off_a_switch_flips_the_fog)
{
    begin();
    CHECK_FLOAT(children[SWITCH].shapes[0].radius, 21.0F);
    run(SWITCH, 2);
    CHECK_INT(fog_held, 1);
    touch(SWITCH);
    run(SWITCH, 1);
    CHECK_INT(fog_held, 1);
    touch(SWITCH);
    run(SWITCH, 1);
    CHECK_INT(fog_held, 1);
    run(SWITCH, 1);
    CHECK_INT(fog_held, 0);
    run(SWITCH, 3);
    CHECK_INT(fog_held, 0);
    touch(SWITCH);
    run(SWITCH, 2);
    CHECK_INT(fog_held, 1);
    toucher.owner = &other_task;
    touch(SWITCH);
    run(SWITCH, 2);
    CHECK_INT(fog_held, 1);
    CHILD(SWITCH)->mode = FOG_SWITCH_END;
    run(SWITCH, 1);
    CHECK_INT(killed, 1);
}

TEST(the_editor_shows_a_switchs_reach)
{
    begin();
    trees = 0;
    run(SWITCH, 1);
    CHECK_INT(trees, 0);
    edit_mode = 1;
    run(SWITCH, 1);
    CHECK_PTR(last_tree, &marker_object);
    CHECK_AT(tree_side, 501.5F, 5.0F, -500.0F);
    CHECK_INT(prints, 0);
    edit_mode = 0;
    editing = TRUE;
    run(SWITCH, 1);
    CHECK_INT(trees, 2);
    CHECK_INT(prints, 1);
    run(STAND, 1);
    CHECK_INT(prints, 3);
    run(BIG, 1);
    run(GLOW, 1);
    run(PILLAR, 1);
    CHECK_INT(prints, 6);
}

TEST(what_leaves_does_nothing)
{
    begin();
    leaving = TRUE;
    trees = models = registered = 0;
    run(STAND, 1);
    run(SNAKE, 1);
    run(BIG, 1);
    run(SWITCH, 1);
    CHECK_INT(trees + models + registered, 0);
}
