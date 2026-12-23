/* src/player/fishing.c: Big's target and lure, their camera, the hud, the
 * score and the save */
#include <math.h>
#include <stdlib.h>

static int random_value;

static int test_rand(void)
{
    return random_value;
}

#include "check.h"
#include "fakes/xmtrx.h"

#define rand test_rand
#include "player/fishing.c"
#undef rand

#define ACTION 0x4
#define JUMP 0x2

static struct camera_state camera;
struct camera_state *const camera_state = &camera;

static NJS_MATRIX stack[8];
static struct task tasks[6], big, caught;
static struct {
    struct task_work work;
    char room[64];
} works[6];
static struct task_motion motions[6], player_moves;
static union {
    void *align;
    char bytes[64];
} extras[6];
static struct task_work player, caught_work, camera_task;
static struct fish_motion fish;
static struct player record;
static struct collision_work collision;
static NJS_OBJECT child;
static int made, made_level, stage_act, sounds[2000], stops[2000], voice, music,
    music_back;
static Uint16 made_flags;
static struct task *killed;
static int kills;
static Bool over, no_tasks;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    struct task *task = &tasks[made];

    CHECK(made < 6);
    if (no_tasks) {
        return NULL;
    }
    made_flags = flags;
    made_level = level;
    task->work = &works[made].work;
    task->motion = &motions[made];
    task->extra = &extras[made];
    task->step = step;
    made++;
    return task;
}

void task_kill(struct task *of)
{
    killed = of;
    kills++;
}

#ifdef SA_US
struct task *us_player_task_8c07cfa0(Uint8 number)
{
    CHECK_INT(number, 0);
    return &big;
}
#endif

Bool big_not_fishing(struct task *of)
{
    return over;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

enum stage_group stage_group(void)
{
    return stage_act >= STAGE_ACT(26, 0) ? STAGE_GROUP_FIELD
                                         : STAGE_GROUP_ACTION;
}

int sound_play(int se, int id, int priority, int volume)
{
    /* every sound of fishing.c plays with no id, priority or volume */
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    sounds[se]++;
    return 0;
}

void sound_stop(int se)
{
    stops[se]++;
}

void stream_request_voice(int say)
{
    voice = say;
}

void stream_request_interlude(int of)
{
    music = of;
}

Bool stream_restart_music(void)
{
    music_back++;
    return TRUE;
}

static Uint32 flags_set;

Bool event_flag_check(int flag)
{
    CHECK(flag >= FLAG_BIG_LURE_EGG_CARRIER && flag < FLAG_BIG_LURE_5);
    return flags_set >> (flag - FLAG_BIG_LURE_EGG_CARRIER) & 1;
}

static int blocks, freed;
static Bool no_memory;
/* the bytes each of the first blocks asked for */
static int block_bytes[8];

void *heap_calloc(int count, int size)
{
    if (no_memory) {
        return NULL;
    }
    block_bytes[blocks % 8] = count * size;
    blocks++;
    return calloc(count, size);
}

void heap_free(void *mem)
{
    freed++;
    free(mem);
}

/* the lure's collision as a cast sets it up */
static int collision_inits;

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(shapes, fishing_lure_shapes);
    CHECK_INT(kind, COLLISION_ATTACK);
    CHECK_INT(unused, 1);
    CHECK_INT(count, 1);
    collision_inits++;
}

/* the world: planes a point finds above or below it */
static struct plane {
    Float level;
    Angle ang_x, ang_z;
} planes[4];
static NJS_OBJECT objects[4];
static NJS_MODEL model;

static void plane(int i, Float level, int flags)
{
    planes[i].level = level;
    world_objects[i].object = &objects[i];
    world_objects[i].flags = flags;
    if (world_count <= i) {
        world_count = i + 1;
    }
}

void world_list_near(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(radius, 25.0F);
}

Bool polygon_find_heights(struct height_query *query, NJS_OBJECT *object,
                          Uint32 flags)
{
    struct plane *of = &planes[object - objects];
    struct surface *side =
        of->level > query->pos.y ? &query->above : &query->below;

    query->above.found = query->below.found = FALSE;
    side->found = TRUE;
    side->level = of->level;
    side->ang_x = of->ang_x;
    side->ang_z = of->ang_z;
    return TRUE;
}

/* what the next sweep meets */
static struct {
    Bool hit;
    NJS_VECTOR move;
    struct angles ang;
    Float radius;
    /* what the sweep was asked */
    NJS_VECTOR asked;
    struct angles asked_ang;
} wall;

Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    wall.radius = radius;
    wall.asked = *speed;
    if (ang != NULL) {
        wall.asked_ang = *ang;
    }
    if (wall.hit) {
        *speed = wall.move;
        if (ang != NULL) {
            *ang = wall.ang;
        }
    }
    return wall.hit;
}

/* what each object gives fishing_sweep */
static struct polygon_hit hits[4];
static Bool meets[4];
static int swept;
static NJS_VECTOR swept_normal;

Bool polygon_sweep(struct polygon_ball *ball, NJS_OBJECT *object, Uint32 flags)
{
    int i = object - objects;

    swept++;
    swept_normal = ball->normal;
    if (meets[i]) {
        ball->hit = hits[i];
    }
    return meets[i];
}

Angle angle_distance(Angle from, Angle to)
{
    return abs((Sint16)(to - from));
}

/* the camera's calls */
static void (*camera_step)(struct camera_view *view);
static int overrides, overrides_high, restores, restores_high;

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_INT(type, CAMERA_LOOK_AT);
    CHECK_INT(adjust, 0);
    camera_step = step;
    overrides++;
}

void camera_override_high(void (*step)(struct camera_view *view), Uint8 adjust,
                          Sint8 type)
{
    CHECK_INT(type, CAMERA_LOOK_AT);
    CHECK_INT(adjust, 0);
    camera_step = step;
    overrides_high++;
}

void camera_restore(void)
{
    restores++;
}

void camera_restore_high(void)
{
    restores_high++;
}

/* the line */
static int line_resets, line_steps, line_draws, line_mode;
static NJS_POINT3 line_from, line_to;

void fishing_line_reset(struct fishing_line *line, NJS_POINT3 *from,
                        NJS_POINT3 *to)
{
    line_from = *from;
    line_to = *to;
    line_resets++;
}

void fishing_line_step(struct fishing_line *line, NJS_POINT3 *from,
                       NJS_POINT3 *to, enum fishing_line_mode mode)
{
    line_from = *from;
    line_to = *to;
    line_mode = mode;
    line_steps++;
}

void fishing_line_draw(struct fishing_line *line)
{
    line_draws++;
}

/* the drawing */
static struct {
    NJS_SPRITE sprite;
    int n;
    Float pri;
    Uint32 attr;
    Float anchor;
} sprites[8];
static struct hud_number numbers[8];
static int sprite_count, number_count, trees, polygons, untimed;
static NJS_MATRIX tree_at, first_tree_at;
static NJS_OBJECT *tree;
static NJS_POINT2COL polygon;
static Float polygon_pri;
static NJS_POINT2 corners[4];
static NJS_COLOR colors[4];
static Bool cart;
static int life_count, ring_total;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    int i = sprite_count++ % 8;

    sprites[i].sprite = *sp;
    sprites[i].n = n;
    sprites[i].pri = pri;
    sprites[i].anchor = port_wide_anchor;
    sprites[i].attr = attr;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK(sprite_count < 8);
    sprites[sprite_count].sprite = *sp;
    sprites[sprite_count].n = n;
    sprites[sprite_count++].attr = attr;
    njGetMatrix(&tree_at);
}

static NJS_ARGB material;

void njSetConstantMaterial(NJS_ARGB *mat)
{
    material = *mat;
}

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    CHECK_INT(n, 4);
    polygon = *p;
    polygon_pri = pri;
    memcpy(corners, p->p, sizeof corners);
    memcpy(colors, p->col, sizeof colors);
    polygons++;
}

void draw_tree(NJS_OBJECT *object)
{
    tree = object;
    njGetMatrix(&tree_at);
    if (trees == 0) {
        njGetMatrix(&first_tree_at);
    }
    trees++;
}

void hud_draw_number(struct hud_number *number)
{
    numbers[number_count++ % 8] = *number;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

Bool cart_active(void)
{
    return cart;
}

Sint16 lives_count(void)
{
    return life_count;
}

int ring_count(void)
{
    return ring_total;
}

static int rings_added, lives_added, shown;

void ring_add(int count)
{
    rings_added += count;
}

void lives_add(Sint16 count)
{
    lives_added += count;
}

void item_show(enum item_kind kind)
{
    shown = kind + 1;
}

/* a lure out in the water of a stage, at x = 100, 10 under the water, whose
 * top is at 0 and its bottom at -50. Big stands at the origin, and the
 * rod's tip is 0.6 under his feet */
static struct task_work *lure(int mode)
{
    struct task *task;

    njInitMatrix(stack, 8, 0);
    made = 0;
    memset(works, 0, sizeof works);
    memset(motions, 0, sizeof motions);
    memset(&player, 0, sizeof player);
    memset(&fish, 0, sizeof fish);
    memset(pad_records, 0, sizeof pad_records);
    memset(pad_sticks, 0, sizeof pad_sticks);
    player_work[0] = &player;
    player_motion[0] = &player_moves;
    player_moves.record = &record;
    big.work = &player;
    big.step = big_step;
    big_lure_0.child = big_lure_1.child = big_lure_2.child = big_lure_3.child =
        big_lure_4.child = &child;
    caught.work = &caught_work;
    caught.motion = (struct task_motion *)&fish;
    camera_work = &camera_task;
    pad_action_buttons = ACTION;
    pad_jump_buttons = JUMP;
    pad_records[0].off = ACTION | JUMP;
    stage_act = STAGE_ACT(STAGE_TWINKLE, 0);
    world_count = 0;
    plane(0, -50.0F, 0);
    plane(1, 0.0F, WORLD_WATER);
    big_lure = big_catch = NULL;
    task = fishing_create_lure(&big);
    task->work->collision = &collision;
    task->work->mode = mode;
    task->work->pos.x = 100.0F;
    task->work->pos.y = -10.0F;
    big_lure = task;
    fishing_flags = 0;
    return task->work;
}

/* a fish on the hook */
static void hook(Float weight)
{
    big_catch = &caught;
    fish.weight = weight;
    fishing_flags |= FISHING_HOOKED;
}

/* the target */

TEST(the_target_starts_ahead_of_big)
{
    struct task *task;

    big.work = &player;
    player.pos.x = 5.0F;
    player.pos.y = 6.0F;
    player.ang.y = 0x4000;
    task = fishing_create_target(&big);
    CHECK(task->step == fishing_target_step);
    CHECK_INT(made_flags, TASK_MOTION | TASK_WORK | TASK_EXTRA);
    CHECK_INT(made_level, 2);
    CHECK_NEAR(task->work->pos.x, 5.0F, 0.001F);
    CHECK_FLOAT(task->work->pos.y, 26.0F);
    CHECK_NEAR(task->work->pos.z, 20.0F, 0.001F);
    CHECK_INT(TARGET(task)->heading, 0x4000);
    CHECK_FLOAT(TARGET(task)->distance, 20.0F);
    no_tasks = TRUE;
    CHECK_PTR(fishing_create_target(&big), NULL);
    /* facing +x, 20 out along it */
    no_tasks = FALSE;
    made = 0;
    player.ang.y = 0;
    task = fishing_create_target(&big);
    CHECK_NEAR(task->work->pos.x, 25.0F, 0.001F);
    CHECK_NEAR(task->work->pos.z, 0.0F, 0.001F);
}

static struct task *target(void)
{
    lure(LURE_DANGLE);
    made = 1;
    return fishing_create_target(&big);
}

TEST(the_target_moves_by_the_stick_onto_the_ground)
{
    struct task *task = target();

    planes[0].level = 5.0F;
    planes[0].ang_x = 0x123;
    planes[0].ang_z = 0x456;
    pad_sticks[0].stroke = 1.0F;
    task->work->pos.x = 50.0F;
    fishing_target_move(task);
    CHECK_FLOAT(task->work->pos.x, 53.0F);
    CHECK_FLOAT(task->work->pos.y, 25.0F);
    CHECK_FLOAT(TARGET(task)->ground, 5.0F);
    CHECK_INT(TARGET(task)->slope_x, 0x123);
    CHECK_INT(TARGET(task)->slope_z, 0x456);
    CHECK_FLOAT(TARGET(task)->distance, 53.0F);
    CHECK_FLOAT(wall.radius, 1.0F);
    pad_sticks[0].ang = 0x4000;
    fishing_target_move(task);
    CHECK_NEAR(task->work->pos.z, 3.0F, 0.001F);
    /* with the stick at rest it follows the ground under it */
    pad_sticks[0].stroke = 0.0F;
    planes[0].level = 20.0F;
    fishing_target_move(task);
    CHECK_NEAR(task->work->pos.z, 3.0F, 0.001F);
    CHECK_FLOAT(task->work->pos.y, 40.0F);
    /* at most 49.9 over Big */
    task->work->pos.y = 90.0F;
    planes[0].level = 35.0F;
    fishing_target_move(task);
    CHECK_FLOAT(task->work->pos.y, 49.9F);
}

TEST(a_wall_or_a_place_out_of_reach_holds_the_target)
{
    struct task *task = target();

    task->work->pos.x = 50.0F;
    pad_sticks[0].stroke = 1.0F;
    wall.hit = TRUE;
    wall.move.x = 1.0F;
    wall.ang.x = 0x4000;
    fishing_target_move(task);
    CHECK_FLOAT(task->work->pos.x, 50.0F);
    /* a slope it can climb */
    wall.ang.x = 0x2000;
    fishing_target_move(task);
    CHECK_FLOAT(task->work->pos.x, 51.0F);
    wall.hit = FALSE;
    task->work->pos.x = 249.0F;
    fishing_target_move(task);
    CHECK_FLOAT(task->work->pos.x, 249.0F);
    CHECK_FLOAT(TARGET(task)->distance, 249.0F);
}

TEST(the_targets_distance_is_from_big)
{
    struct task *task = target();

    planes[0].level = 5.0F;
    player.pos.x = 20.0F;
    player.pos.z = -4.0F;
    task->work->pos.x = 50.0F;
    task->work->pos.z = 10.0F;
    fishing_target_move(task);
    CHECK_NEAR(TARGET(task)->distance, 33.1059F, 0.001F);
}

TEST(a_slope_is_steep_by_the_way_from_big_to_the_task)
{
    struct task *task = target();
    struct angles ang = {0, 0, -0x4000};

    /* the slope's up points +x: away from Big when the task lies +x of him,
     * toward him when it lies -x */
    task->work->pos.x = 20.0F;
    task->work->pos.z = 0.0F;
    player.pos.x = 30.0F;
    CHECK_INT(fishing_steep(task, &ang), FALSE);
    player.pos.x = 10.0F;
    CHECK_INT(fishing_steep(task, &ang), TRUE);
    /* ang.x 0x4000 turns up to +z: by the way along z the same */
    ang.x = 0x4000;
    ang.z = 0;
    player.pos.x = 20.0F;
    task->work->pos.z = 20.0F;
    player.pos.z = 30.0F;
    CHECK_INT(fishing_steep(task, &ang), FALSE);
    player.pos.z = 10.0F;
    CHECK_INT(fishing_steep(task, &ang), TRUE);
    /* a dot of just 0.7 isn't past it: up +x, the way 1 along x and
     * 0x1.052c18p+0 along z, whose unit x is 0.7F */
    ang.x = 0;
    ang.z = -0x4000;
    player.pos.x = player.pos.z = 0.0F;
    task->work->pos.x = 1.0F;
    task->work->pos.z = 0x1.052c18p+0F;
    CHECK_INT(fishing_steep(task, &ang), FALSE);
    task->work->pos.z = 0x1.052c16p+0F;
    CHECK_INT(fishing_steep(task, &ang), TRUE);
}

TEST(steep_and_upright_slopes)
{
    struct task *task = target();
    struct angles ang = {0x3f00, 0, 0};

    CHECK_INT(fishing_steep(NULL, &ang), FALSE);
    CHECK_INT(fishing_upright(NULL, &ang), FALSE);
    ang.x = 0x4000;
    CHECK_INT(fishing_steep(NULL, &ang), TRUE);
    CHECK_INT(fishing_upright(NULL, &ang), TRUE);
    ang.x = 0x6000;
    CHECK_INT(fishing_steep(NULL, &ang), TRUE);
    CHECK_INT(fishing_upright(NULL, &ang), FALSE);
    /* with a task, only one that faces away from Big: ang.z -0x4000 turns
     * up to +x */
    ang.x = 0;
    ang.z = -0x4000;
    CHECK_INT(fishing_steep(task, &ang), TRUE);
    ang.z = 0x4000;
    CHECK_INT(fishing_steep(task, &ang), FALSE);
}

/* whether the target can't go to the place at distance and bearing, in
 * degrees */
static Bool refused(struct task *task, Float distance, Float degrees)
{
    struct near_surfaces info;
    Float way = degrees * 3.14159265F / 180.0F;

    memset(&info, 0, sizeof info);
    return fishing_out_of_reach(task, &info, cosf(way) * distance, 0.0F,
                                sinf(way) * distance);
}

TEST(the_target_stays_in_reach_and_ahead)
{
    struct task *task = target();
    struct near_surfaces info;
    int i;

    CHECK_INT(refused(task, 17.9F, 0.0F), TRUE);
    CHECK_INT(refused(task, 18.1F, 0.0F), FALSE);
    CHECK_INT(refused(task, 249.9F, 0.0F), FALSE);
    CHECK_INT(refused(task, 250.1F, 0.0F), TRUE);
    record.upgrades = PLAYER_BIG_POWER_ROD;
    CHECK_INT(refused(task, 349.9F, 0.0F), FALSE);
    CHECK_INT(refused(task, 350.1F, 0.0F), TRUE);
    CHECK_INT(refused(task, 100.0F, 60.0F), FALSE);
    CHECK_INT(refused(task, 100.0F, 61.0F), TRUE);
    CHECK_INT(refused(task, 100.0F, -60.0F), FALSE);
    CHECK_INT(refused(task, 100.0F, -61.0F), TRUE);
    CHECK_INT(refused(task, 100.0F, 180.0F), TRUE);
    TARGET(task)->heading = 0x4000;
    CHECK_INT(refused(task, 100.0F, 31.0F), FALSE);
    CHECK_INT(refused(task, 100.0F, 29.0F), TRUE);
    /* @bug: a heading past half a turn takes bearings that lie behind */
    TARGET(task)->heading = (Sint16)0xc000;
    CHECK_INT(refused(task, 100.0F, -90.0F), FALSE);
    CHECK_INT(refused(task, 100.0F, -22.5F), FALSE);
    CHECK_INT(refused(task, 100.0F, 5.0F), TRUE);
    TARGET(task)->heading = 0;
    memset(&info, 0, sizeof info);
    for (i = 0; i < 4; i++) {
        info.below.ang_x = i == 0 ? 0x4001 : i == 1 ? -0x4001 : 0;
        info.below.ang_z = i == 2 ? 0x4001 : i == 3 ? -0x4001 : 0;
        CHECK_INT(fishing_out_of_reach(task, &info, 90.0F, 0.0F, 0.0F), TRUE);
    }
    info.below.ang_z = 0x4000;
    info.below.ang_x = -0x4000;
    CHECK_INT(fishing_out_of_reach(task, &info, 90.0F, 49.9F, 0.0F), FALSE);
    CHECK_INT(fishing_out_of_reach(task, &info, 90.0F, 50.0F, 0.0F), TRUE);
    CHECK_INT(fishing_out_of_reach(task, &info, 90.0F, -49.9F, 0.0F), FALSE);
    CHECK_INT(fishing_out_of_reach(task, &info, 90.0F, -50.0F, 0.0F), TRUE);
}

/* points 100 out whose bearing from Big is just the one named, half a step
 * of the angle from either neighbor */
#define AT_2B00 49.293945F, 0.0F, 87.006348F
#define AT_2B01 49.285645F, 0.0F, 87.010986F
#define AT_D500 49.285645F, 0.0F, -87.010986F
#define AT_D4FF 49.277344F, 0.0F, -87.015869F

TEST(the_bearings_window_ends_where_it_says)
{
    struct task *task = target();
    struct near_surfaces info;

    memset(&info, 0, sizeof info);
    CHECK_INT(fishing_out_of_reach(task, &info, AT_2B00), FALSE);
    CHECK_INT(fishing_out_of_reach(task, &info, AT_2B01), TRUE);
    CHECK_INT(fishing_out_of_reach(task, &info, AT_D4FF), TRUE);
    /* @bug: 0xd500 itself passes, the window being open there */
    CHECK_INT(fishing_out_of_reach(task, &info, AT_D500), FALSE);
    /* the other side: with the heading 0x5600 the bearing 0x2b00 lies
     * 0x2b00 behind it */
    TARGET(task)->heading = 0x5600;
    CHECK_INT(fishing_out_of_reach(task, &info, AT_2B00), FALSE);
    TARGET(task)->heading = 0x5601;
    CHECK_INT(fishing_out_of_reach(task, &info, AT_2B00), TRUE);
}

TEST(the_reach_counts_from_big_and_takes_its_ends)
{
    struct task *task = target();
    struct near_surfaces info;

    memset(&info, 0, sizeof info);
    CHECK_INT(refused(task, 18.0F, 0.0F), FALSE);
    CHECK_INT(refused(task, 250.0F, 0.0F), FALSE);
    /* a slope of a quarter turn each way still holds it */
    info.below.ang_x = 0x4000;
    info.below.ang_z = -0x4000;
    CHECK_INT(fishing_out_of_reach(task, &info, 90.0F, 0.0F, 0.0F), FALSE);
    /* Big off the origin: the reach and the height go from him */
    memset(&info, 0, sizeof info);
    player.pos.x = 100.0F;
    player.pos.z = 50.0F;
    player.pos.y = 30.0F;
    CHECK_INT(fishing_out_of_reach(task, &info, 200.0F, 30.0F, 50.0F), FALSE);
    CHECK_INT(fishing_out_of_reach(task, &info, 110.0F, 30.0F, 50.0F), TRUE);
    CHECK_INT(fishing_out_of_reach(task, &info, 200.0F, 30.0F, 60.0F), FALSE);
    CHECK_INT(fishing_out_of_reach(task, &info, 200.0F, 30.0F, 70.0F), FALSE);
    CHECK_INT(fishing_out_of_reach(task, &info, 200.0F, 79.0F, 50.0F), FALSE);
    CHECK_INT(fishing_out_of_reach(task, &info, 200.0F, 80.0F, 50.0F), TRUE);
    /* 10 along z from him is too near */
    TARGET(task)->heading = 0x4000;
    CHECK_INT(fishing_out_of_reach(task, &info, 100.0F, 30.0F, 60.0F), TRUE);
    CHECK_INT(fishing_out_of_reach(task, &info, 100.0F, 30.0F, 80.0F), FALSE);
}

TEST(big_faces_the_target_until_he_stops_fishing)
{
    struct task *task = target();

    child.evalflags = ~0;
    task->work->pos.y = 7.0F;
    fishing_target_step(task);
    CHECK_INT(task->work->mode, TARGET_AIM);
    CHECK(task->draw == fishing_target_draw);
    CHECK_FLOAT(TARGET(task)->ground, 7.0F);
    CHECK_INT(child.ang[0], 0x1000);
    CHECK_INT(child.evalflags & NJD_EVAL_UNIT_ANG, 0);
    CHECK_INT(TARGET(task)->slope_x, 0);
    CHECK_INT(TARGET(task)->slope_z, 0);
    planes[0].level = -3.0F;
    planes[1].level = 60.0F;
    task->work->pos.x = 30.0F;
    task->work->pos.z = 30.0F;
    task->work->ang.y = 0;
    TARGET(task)->heading = 0x2000;
    fishing_target_step(task);
    CHECK_FLOAT(fishing_get_water(), 7.0F);
    CHECK_INT(task->work->ang.y, 0x200);
    CHECK_NEAR(player.ang.y, 0x2000, 1);
    CHECK_INT(player_moves.aim.y, player.ang.y);
    CHECK_FLOAT(TARGET(task)->ground, -3.0F);
    CHECK_INT(trees, 2);
    CHECK_INT(kills, 0);
    /* from Big where he stands */
    player.pos.x = 60.0F;
    player.pos.z = 30.0F;
    fishing_target_step(task);
    CHECK_INT(player.ang.y, 0x8000);
    over = TRUE;
    fishing_target_step(task);
    CHECK_PTR(killed, task);
}

TEST(the_targets_mark_lies_on_the_ground)
{
    struct task *task = target();

    task->work->pos.x = 30.0F;
    task->work->pos.y = 40.0F;
    TARGET(task)->ground = 5.0F;
    task->work->pos.z = 50.0F;
    fishing_target_draw(task);
    CHECK_INT(trees, 2);
    CHECK_PTR(tree, &fishing_target_object);
    CHECK_FLOAT(tree_at[13], 40.0F);
    /* the mark first, 3 over the ground under the target */
    CHECK_FLOAT(first_tree_at[12], 30.0F);
    CHECK_FLOAT(first_tree_at[13], 8.0F);
    CHECK_FLOAT(first_tree_at[14], 50.0F);
    CHECK_INT(_stack_size_, 1);
}

TEST(the_camera_looks_at_the_target_30_out_at_least)
{
    struct task *task = target();

    task->work->pos.x = 40.0F;
    TARGET(task)->ground = 5.0F;
    fishing_target_camera(task);
    CHECK_FLOAT(camera_place.target.x, 40.0F);
    CHECK_FLOAT(camera_place.target.y, 5.0F);
    task->work->pos.x = 0.0F;
    task->work->pos.z = -20.0F;
    fishing_target_camera(task);
    CHECK_FLOAT(camera_place.target.z, -30.0F);
}

/* the lure */

TEST(a_lure_takes_a_line_and_a_goal)
{
    struct task_work *work = lure(LURE_INIT);
    struct task *task = big_lure;

    CHECK_INT(blocks, 2);
    CHECK_INT(block_bytes[0], (int)sizeof(struct fishing_line));
    CHECK_INT(block_bytes[1], 5 * (int)sizeof(Float));
    CHECK(LURE(task)->line != NULL);
    CHECK(LURE(task)->goal != NULL);
    CHECK_INT(made_flags, TASK_MOTION | TASK_WORK | TASK_EXTRA);
    CHECK_INT(made_level, 2);
    fishing_flags = 0xffff;
    fishing_reel_ang = 5;
    fishing_create_lure(&big);
    CHECK_INT(fishing_flags, 0);
    CHECK_INT(fishing_reel_ang, 0);
    fishing_lure_step(task);
    CHECK_INT(work->mode, LURE_DANGLE);
    CHECK(task->draw == fishing_lure_draw);
    CHECK(task->destructor == fishing_lure_destroy);
    task->destructor(task);
    /* its line is never given back */
    CHECK_INT(freed, 1);
    CHECK_PTR(big_lure, NULL);
    CHECK_INT(stops[SE_REEL], 2);
}

TEST(a_lure_with_no_goal_still_comes_back)
{
    struct task *task;

    lure(LURE_INIT);
    no_memory = TRUE;
    big_lure = NULL;
    fishing_flags = 0x55;
    fishing_reel_ang = 5;
    task = fishing_create_lure(&big);
    CHECK(task != NULL);
    CHECK_INT(fishing_flags, 0x55);
    CHECK_INT(fishing_reel_ang, 5);
    fishing_lure_destroy(task);
    CHECK_INT(freed, 0);
}

TEST(big_has_a_lure_for_each_one_found)
{
    int i;

    for (i = 0; i < 16; i++) {
        int count = (i & 1) + (i >> 1 & 1) + (i >> 2 & 1) + (i >> 3);

        flags_set = i;
        CHECK_INT(fishing_count_lures(), count);
        CHECK_INT(big_lure_count, count);
    }
}

TEST(the_rods_tip_turns_with_big)
{
    NJS_POINT3 tip;

    lure(LURE_DANGLE);
    record.consts.center_y = 4.0F;
    record.weld_point4.x = 1.0F;
    record.weld_point4.y = 2.0F;
    record.weld_point4.z = 3.0F;
    record.weld_axis4.z = 1.0F;
    player.pos.x = 10.0F;
    player.pos.y = 20.0F;
    fishing_rod_tip(big_lure, &tip);
    CHECK_NEAR(tip.x, 9.0F, 0.001F);
    CHECK_NEAR(tip.y, 25.4F, 0.001F);
    CHECK_NEAR(tip.z, 13.0F, 0.001F);
    player.ang.y = 0x4000;
    fishing_rod_tip(big_lure, &tip);
    CHECK_NEAR(tip.x, -3.0F, 0.001F);
    CHECK_NEAR(tip.z, -1.0F, 0.001F);
    player.ang.y = 0;
    record.upgrades = PLAYER_BIG_POWER_ROD;
    fishing_rod_tip(big_lure, &tip);
    CHECK_NEAR(tip.y, 24.2F, 0.001F);
    CHECK_NEAR(tip.z, 13.4F, 0.001F);
    CHECK_INT(_stack_size_, 1);
    /* the weld's axis back along x and y too, 17 with the power rod */
    record.weld_axis4.x = 0.5F;
    record.weld_axis4.y = 0.25F;
    record.weld_axis4.z = 0.0F;
    fishing_rod_tip(big_lure, &tip);
    CHECK_NEAR(tip.x, 10.0F - (1.0F - 8.5F), 0.001F);
    CHECK_NEAR(tip.y, 20.0F + 4.0F + 2.0F - 4.25F - 1.8F, 0.001F);
}

/* a dangling lure's turn and aim about x after a step from ang and aim, as
 * (ang << 16) | aim */
static int rocked_x(int ang, int aim)
{
    NJS_POINT3 tip = {0.0F, 0.0F, 0.0F};

    big_lure->work->ang.x = ang;
    big_lure->motion->aim.x = aim;
    fishing_lure_dangle(big_lure, &tip);
    return (big_lure->work->ang.x << 16) | big_lure->motion->aim.x;
}

/* the same about z */
static int rocked_z(int ang, int aim)
{
    NJS_POINT3 tip = {0.0F, 0.0F, 0.0F};

    big_lure->work->ang.z = ang;
    big_lure->motion->aim.z = aim;
    fishing_lure_dangle(big_lure, &tip);
    return (big_lure->work->ang.z << 16) | big_lure->motion->aim.z;
}

TEST(a_dangling_lures_limits_are_where_they_say)
{
    lure(LURE_DANGLE);
    /* about x: below 0x5800 or past 0xa800 it starts from 0x5800 */
    CHECK_INT((Sint32)rocked_x(0x57ff, 0), (Sint32)0x5a00a000);
    CHECK_INT((Sint32)rocked_x(0xa800, 0x8000), (Sint32)0xa6006000);
    CHECK_INT((Sint32)rocked_x(0xa801, 0x8000), (Sint32)0x5a00a000);
    /* past 0xa000 it turns back */
    CHECK_INT((Sint32)rocked_x(0xa000, 0x8000), (Sint32)0xa2008000);
    CHECK_INT((Sint32)rocked_x(0xa001, 0x8000), (Sint32)0x9e016000);
    /* an aim of 0x8000 turns up, below it down */
    CHECK_INT((Sint32)rocked_x(0x7000, 0x8000), (Sint32)0x72008000);
    CHECK_INT((Sint32)rocked_x(0x7000, 0x7fff), (Sint32)0x6e007fff);
    /* about z: below 0x2800 or past 0x5800 it starts from 0x5800 */
    CHECK_INT((Sint32)rocked_z(0x27ff, 0x4000), (Sint32)0x57803000);
    CHECK_INT((Sint32)rocked_z(0x5801, 0x4000), (Sint32)0x57803000);
    CHECK_INT((Sint32)rocked_z(0x2800, 0), (Sint32)0x28805000);
    /* past 0x5000 it turns back */
    CHECK_INT((Sint32)rocked_z(0x5000, 0x4000), (Sint32)0x50804000);
    CHECK_INT((Sint32)rocked_z(0x5001, 0x4000), (Sint32)0x4f813000);
    /* an aim of 0x4000 turns up, below it down */
    CHECK_INT((Sint32)rocked_z(0x4000, 0x4000), (Sint32)0x40804000);
    CHECK_INT((Sint32)rocked_z(0x4000, 0x3fff), (Sint32)0x3f803fff);
}

TEST(a_dangling_lure_rocks_between_its_limits)
{
    struct task_work *work = lure(LURE_DANGLE);
    NJS_POINT3 tip = {1.0F, 2.0F, 3.0F};
    int i, low_x = 0xffff, high_x = 0, low_z = 0xffff, high_z = 0;

    player.ang.y = 0x1234;
    fishing_lure_dangle(big_lure, &tip);
    CHECK_FLOAT(work->pos.z, 3.0F);
    CHECK_INT(work->ang.y, 0x1234);
    CHECK_INT(motions[0].aim.y, 0x1234);
    CHECK_INT(work->ang.x, 0x5a00);
    CHECK_INT(work->ang.z, 0x5780);
    for (i = 0; i < 1000; i++) {
        fishing_lure_dangle(big_lure, &tip);
        if (i > 300) {
            low_x = work->ang.x < low_x ? work->ang.x : low_x;
            high_x = work->ang.x > high_x ? work->ang.x : high_x;
            low_z = work->ang.z < low_z ? work->ang.z : low_z;
            high_z = work->ang.z > high_z ? work->ang.z : high_z;
        }
    }
    CHECK_INT(low_x, 0x5e00);
    CHECK_INT(high_x, 0xa200);
    CHECK_INT(low_z, 0x2f80);
    CHECK_INT(high_z, 0x5080);
}

TEST(a_cast_flies_the_lure_into_the_water)
{
    struct task_work *work = lure(LURE_DANGLE);
    struct task *task = big_lure, *aim;
    int i;

    aim = fishing_create_target(&big);
    BIG_TARGET(&record) = aim;
    aim->work->pos.x = 90.0F;
    aim->work->pos.y = 20.0F;
    TARGET(aim)->ground = 0.0F;
    fishing_lure_step(task);
    CHECK_INT(work->mode, LURE_DANGLE);
    fishing_flags = FISHING_CAST | FISHING_SPLASH;
    fishing_lure_step(task);
    CHECK_INT(work->mode, LURE_WAIT);
    CHECK_INT(fishing_flags, 0);
    CHECK_PTR(killed, aim);
    CHECK_FLOAT(LURE(task)->goal->x, 90.0F);
    CHECK_FLOAT(LURE(task)->goal->y, 0.0F);
    for (i = 0; i < 9; i++) {
        fishing_lure_step(task);
        CHECK_INT(work->mode, LURE_WAIT);
    }
    CHECK_INT(line_draws, 0);
    fishing_lure_step(task);
    CHECK_INT(work->mode, LURE_FLY);
    CHECK_NEAR(motions[0].speed.x, 3.0F, 0.001F);
    CHECK_NEAR(motions[0].speed.y, 0.32F, 0.001F);
    CHECK_INT(work->ang.z, 0);
    CHECK_INT(collision_inits, 1);
    CHECK_INT(line_resets, 1);
    CHECK_INT(sounds[SE_CAST], 1);
    CHECK_INT(sounds[SE_CAST_SWING], 1);
    for (i = 0; i < 28; i++) {
        fishing_lure_step(task);
        CHECK_INT(work->mode, LURE_FLY);
        CHECK_INT(line_mode, FISHING_LINE_SLACK);
    }
    fishing_lure_step(task);
    if (work->mode == LURE_FLY) {
        fishing_lure_step(task);
    }
    CHECK_INT(work->mode, LURE_LANDED);
    CHECK_FLOAT(work->pos.x, 90.0F);
    CHECK_FLOAT(work->pos.y, -0.6F);
    fishing_lure_step(task);
    CHECK_INT(work->mode, LURE_IN_WATER);
    CHECK_INT(fishing_flags & FISHING_CAMERA, FISHING_CAMERA);
    CHECK_FLOAT(fishing_cast_pos.x, work->pos.x);
    CHECK_FLOAT(fishing_line_out, fishing_get_distance());
    CHECK_NEAR(motions[0].speed.x, 2.95F / 4.0F, 0.001F);
    CHECK_INT(sounds[SE_LURE_WATER], 1);
    CHECK_INT(restores, 1);
    CHECK_INT(overrides_high, 1);
    CHECK(camera_step == fishing_camera_step_lure);
}

TEST(a_cast_aims_from_where_big_stands)
{
    struct task_work *work = lure(LURE_DANGLE);
    struct task *task = big_lure, *aim;
    int i;

    player.pos.x = 10.0F;
    player.pos.z = 6.0F;
    aim = fishing_create_target(&big);
    BIG_TARGET(&record) = aim;
    aim->work->pos.x = 90.0F;
    aim->work->pos.z = 66.0F;
    TARGET(aim)->ground = 0.0F;
    /* a step on the rod clears the twitch and the bottom */
    fishing_flags = FISHING_TWITCH | FISHING_BOTTOM;
    fishing_lure_step(task);
    CHECK_INT(fishing_flags, 0);
    fishing_flags = FISHING_CAST;
    fishing_lure_step(task);
    for (i = 0; i < 10; i++) {
        fishing_lure_step(task);
    }
    CHECK_INT(work->mode, LURE_FLY);
    /* 80 along x and 60 along z from the tip, 100 out, 3 a step */
    CHECK_NEAR(motions[0].speed.x, 2.4F, 0.001F);
    CHECK_NEAR(motions[0].speed.z, 1.8F, 0.001F);
    CHECK_INT(motions[0].aim.x, 0);
}

TEST(with_no_lure_a_step_keeps_the_flags)
{
    struct task_work *work = lure(LURE_DANGLE);

    big_lure = NULL;
    fishing_flags = FISHING_TWITCH | FISHING_BOTTOM;
    work->mode = LURE_DANGLE;
    fishing_lure_step(&tasks[0]);
    CHECK_INT(fishing_flags, FISHING_TWITCH | FISHING_BOTTOM);
}

TEST(a_lure_that_meets_ground_comes_back)
{
    struct task_work *work = lure(LURE_FLY);

    world_objects[1].flags = 0;
    fishing_flags = FISHING_CAMERA;
    wall.hit = TRUE;
    work->pos.y = 3.0F;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(fishing_flags & FISHING_CAMERA, 0);
    CHECK_INT(sounds[SE_LURE_GROUND], 1);
    CHECK_FLOAT(work->pos.x, 100.0F);
    CHECK_INT(stub_calls("collision_register"), 1);
    /* a wall over water drops it at its goal */
    world_objects[1].flags = WORLD_WATER;
    work->mode = LURE_FLY;
    LURE(big_lure)->goal->x = 70.0F;
    LURE(big_lure)->goal->z = 7.0F;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_LANDED);
    CHECK_FLOAT(work->pos.x, 70.0F);
    CHECK_FLOAT(work->pos.y, -0.6F);
    CHECK_FLOAT(work->pos.z, 7.0F);
    /* and an enemy sends it back */
    wall.hit = FALSE;
    work->mode = LURE_FLY;
    work->pos.y = 30.0F;
    collision.flags = COLLISION_HIT;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    /* as its goal does, on dry land */
    collision.flags = 0;
    world_objects[1].flags = 0;
    work->mode = LURE_FLY;
    work->pos = *LURE(big_lure)->goal;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(sounds[SE_LURE_GROUND], 3);
}

TEST(the_lure_falls_as_it_flies)
{
    struct task_work *work = lure(LURE_FLY);

    motions[0].speed.x = 2.0F;
    motions[0].speed.y = 1.0F;
    CHECK_INT(fishing_lure_fly(big_lure), FALSE);
    CHECK_FLOAT(wall.radius, 0.5F);
    CHECK_FLOAT(work->pos.x, 102.0F);
    CHECK_NEAR(work->pos.y, -9.02F, 0.0001F);
    collision.flags = COLLISION_HIT;
    CHECK_INT(fishing_lure_fly(big_lure), TRUE);
    CHECK_FLOAT(work->pos.x, 104.0F);
    wall.hit = TRUE;
    CHECK_INT(fishing_lure_fly(big_lure), TRUE);
    CHECK_FLOAT(work->pos.x, 104.0F);
}

TEST(the_lure_comes_back_to_the_tip)
{
    struct task_work *work = lure(LURE_BACK);
    int i;

    work->pos.y = -0.6F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    CHECK_NEAR(work->pos.x, 90.0F, 0.001F);
    work->mode = LURE_CATCH;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    CHECK_NEAR(work->pos.x, 88.0F, 0.001F);
    work->pos.x = 7.1F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    work->pos.x = 6.9F;
    CHECK_INT(fishing_lure_return(big_lure), TRUE);
    /* each axis counts */
    for (i = 0; i < 6; i++) {
        work->pos.x = i == 0 ? 7.1F : i == 1 ? -7.1F : 0.0F;
        work->pos.y = (i == 2 ? 7.1F : i == 3 ? -7.1F : 0.0F) - 0.6F;
        work->pos.z = i == 4 ? 7.1F : i == 5 ? -7.1F : 0.0F;
        CHECK_INT(fishing_lure_return(big_lure), FALSE);
    }
}

TEST(back_at_the_rod_his_fishing_is_over)
{
    struct task_work *work = lure(LURE_BACK);

    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(line_mode, FISHING_LINE_TAUT);
    CHECK_INT(BIG_FLAGS(&record), 0);
    fishing_flags = FISHING_CAMERA;
    work->pos.x = 5.0F;
    work->pos.y = 0.0F;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_DANGLE);
    CHECK_INT(BIG_FLAGS(&record), BIG_FISHING_OVER);
    CHECK_INT(fishing_flags, 0);
    CHECK_INT(overrides, 0);
    CHECK_INT(music_back, 0);
    work->mode = LURE_CATCH;
    work->pos.x = 5.0F;
    hook(500.0F);
    fishing_lure_step(big_lure);
    CHECK_INT(fishing_flags, FISHING_HOOKED | FISHING_LANDED);
    CHECK(camera_step == fishing_camera_step_point);
    CHECK_INT(restores, 1);
    CHECK_INT(music_back, 1);
    CHECK_NEAR(camera_place.target.x, -100.0F, 0.001F);
}

TEST(a_reset_clears_the_line)
{
    struct task_work *work = lure(LURE_FISH);

    LURE(big_lure)->sway[SWAY_PHASE] = LURE(big_lure)->sway[SWAY_ROLL] = 5;
    fishing_tension = fishing_tension_aim = fishing_line_out = 1.0F;
    fishing_distance = 1.0F;
    fishing_reel_ang = 5;
    fishing_lure_reset(big_lure);
    CHECK_INT(work->mode, LURE_DANGLE);
    CHECK_INT(LURE(big_lure)->sway[SWAY_PHASE], 0);
    CHECK_INT(LURE(big_lure)->sway[SWAY_ROLL], 0);
    CHECK_FLOAT(fishing_tension + fishing_tension_aim + fishing_line_out +
                    fishing_get_distance(),
                0.0F);
    CHECK_INT(fishing_reel_ang, 0);
}

TEST(a_field_gives_a_prize_and_brings_the_lure_back)
{
    struct task_work *work = lure(LURE_LANDED);

    stage_act = STAGE_ACT(STAGE_STATION_SQUARE, 0);
    work->pos.y = -0.6F;
    player.pos.x = 21.0F;
    random_value = (int)(0.05F * 32768.0F);
    fishing_lure_step(big_lure);
    CHECK_INT(shown, ITEM_5RING + 1);
    CHECK_INT(rings_added, 5);
    CHECK_FLOAT(fishing_cast_pos.x, 21.0F);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(restores, 1);
    /* only after he has moved more than 20 */
    work->mode = LURE_LANDED;
    player.pos.x = 41.0F;
    fishing_lure_step(big_lure);
    CHECK_INT(rings_added, 5);
    player.pos.x = 42.0F;
    work->mode = LURE_LANDED;
    fishing_lure_step(big_lure);
    CHECK_INT(rings_added, 10);
    /* no prize keeps the place */
    random_value = 30000;
    player.pos.x = 80.0F;
    work->mode = LURE_LANDED;
    fishing_lure_step(big_lure);
    CHECK_FLOAT(fishing_cast_pos.x, 42.0F);
}

TEST(a_lure_that_lands_by_the_rod_or_after_the_end)
{
    struct task_work *work = lure(LURE_LANDED);

    work->pos.x = 15.0F;
    work->pos.y = -0.6F;
    fishing_flags = FISHING_CAMERA;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(fishing_flags & FISHING_CAMERA, 0);
    work = lure(LURE_LANDED);
    work->pos.y = -0.6F;
    over = TRUE;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_DANGLE);
    work->mode = LURE_IN_WATER;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_DANGLE);
    work->mode = LURE_FISH;
    hook(100.0F);
    work->pos.y = -10.0F;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_DANGLE);
}

TEST(both_triggers_give_up)
{
    struct task_work *work = lure(LURE_IN_WATER);

    pad_records[0].l = 200;
    pad_records[0].r = 12;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_IN_WATER);
    pad_records[0].r = 13;
    fishing_flags |= FISHING_CAMERA;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(fishing_flags, FISHING_GIVE_UP);
    CHECK_INT(restores_high, 1);
    CHECK(camera_step == camera_step_fishing_point);
    CHECK_FLOAT(camera_place.target.x, 30.0F);
    /* not with a fish on, and at Hot Shelter the camera looks at Big */
    work = lure(LURE_IN_WATER);
    pad_records[0].l = pad_records[0].r = 255;
    hook(10.0F);
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_FISH);
    work = lure(LURE_IN_WATER);
    pad_records[0].l = pad_records[0].r = 255;
    stage_act = STAGE_ACT(STAGE_SHELTER, 0);
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK(camera_step == fishing_camera_step_point);
}

TEST(hot_shelters_plug_brings_the_lure_back)
{
    struct task_work *work = lure(LURE_IN_WATER);

    stage_act = STAGE_ACT(STAGE_SHELTER, 0);
    CHECK_INT(fishing_mark_shelter_plug(), FALSE);
    hook(10.0F);
    CHECK_INT(fishing_mark_shelter_plug(), FALSE);
    caught_work.pos.x = 750.0F;
    caught_work.pos.y = 75.5F;
    caught_work.pos.z = -650.0F;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_FISH);
    CHECK_INT(fishing_flags & FISHING_SHELTER_PLUG, FISHING_SHELTER_PLUG);
    fishing_flags &= ~FISHING_HOOKED;
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_IN_WATER);
    CHECK_INT(music_back, 1);
    fishing_lure_step(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(fishing_flags & (FISHING_SHELTER_PLUG | FISHING_GIVE_UP),
              FISHING_GIVE_UP);
    stage_act = STAGE_ACT(STAGE_ICECAP, 0);
    CHECK_INT(fishing_mark_shelter_plug(), FALSE);
}

/* a step of the lure in mode, from its place */
static void stepped(int mode)
{
    works[0].work.mode = mode;
    line_steps = 0;
    fishing_lure_step(big_lure);
}

TEST(each_mode_moves_the_line_and_the_model)
{
    static const int modes[5] = {LURE_FLY, LURE_BACK, LURE_LANDED,
                                 LURE_IN_WATER, LURE_FISH};
    int i;

    for (i = 0; i < 5; i++) {
        lure(modes[i]);
        works[0].work.pos.y = 30.0F;
        if (i > 1) {
            works[0].work.pos.y = -10.0F;
        }
        LURE(big_lure)->sway[SWAY_PHASE] = 0;
        stepped(modes[i]);
        CHECK_INT(line_steps, 1);
        CHECK_INT(LURE(big_lure)->sway[SWAY_PHASE], 0x800);
    }
}

TEST(the_lure_lands_within_3_of_its_goal)
{
    struct task_work *work = lure(LURE_FLY);

    world_objects[1].flags = 0; /* dry */
    fishing_flags = FISHING_CAMERA;
    work->pos.x = 0.0F;
    work->pos.y = 40.0F;
    motions[0].speed.y = 0.02F; /* which its fall takes */
    LURE(big_lure)->goal->x = 3.0F;
    LURE(big_lure)->goal->y = 40.0F;
    LURE(big_lure)->goal->z = 0.0F;
    stepped(LURE_FLY);
    CHECK_FLOAT(work->pos.y, 40.0F);
    CHECK_INT(work->mode, LURE_FLY); /* 3 itself is out */
    CHECK_INT(fishing_flags, FISHING_CAMERA);
    motions[0].speed.y = 0.02F;
    LURE(big_lure)->goal->x = 2.9F;
    stepped(LURE_FLY);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(fishing_flags, 0);
}

TEST(a_landed_lure_starts_level_and_sinks)
{
    struct task_work *work = lure(LURE_LANDED);

    work->pos.y = -0.6F;
    work->ang.x = 5;
    stepped(LURE_LANDED);
    CHECK_INT(work->mode, LURE_IN_WATER);
    CHECK_INT(work->ang.x, 0);
    CHECK_NEAR(work->pos.y, -0.6F - 0.5001F + (motions[0].speed.y * 4.0F),
               1e-4F);
}

TEST(a_field_with_no_prize_shows_nothing)
{
    lure(LURE_LANDED);
    stage_act = STAGE_ACT(STAGE_STATION_SQUARE, 0);
    player.pos.x = 50.0F;
    random_value = 30000;
    fishing_flags = FISHING_CAMERA;
    stepped(LURE_LANDED);
    CHECK_INT(shown, 0);
    CHECK_FLOAT(fishing_cast_pos.x, 0.0F);
    CHECK_INT(fishing_flags, 0);
    random_value = 0;
    stepped(LURE_LANDED);
    CHECK_INT(shown, ITEM_5RING + 1);
}

TEST(what_does_not_give_up)
{
    lure(LURE_IN_WATER);
    pad_records[0].l = 12;
    pad_records[0].r = 200;
    stepped(LURE_IN_WATER);
    CHECK_INT(works[0].work.mode, LURE_IN_WATER);
    pad_records[0].l = pad_records[0].r = 0;
    stage_act = STAGE_ACT(STAGE_SHELTER, 0); /* with no plug */
    stepped(LURE_IN_WATER);
    CHECK_INT(works[0].work.mode, LURE_IN_WATER);
    stage_act = STAGE_ACT(STAGE_TWINKLE, 0); /* and a plug elsewhere */
    fishing_flags = FISHING_SHELTER_PLUG;
    stepped(LURE_IN_WATER);
    CHECK_INT(works[0].work.mode, LURE_IN_WATER);
}

TEST(only_a_hooked_fish_lands)
{
    lure(LURE_BACK);
    big_catch = &caught;
    fishing_lure_home(big_lure);
    CHECK_INT(overrides, 0);
    big_catch = NULL;
    fishing_flags = FISHING_HOOKED;
    fishing_lure_home(big_lure);
    CHECK_INT(overrides, 0);
    CHECK_INT(fishing_flags & FISHING_LANDED, 0);
}

/* leaving the water */

TEST(a_fish_just_out_of_reach_is_lost)
{
    struct task_work *work = lure(LURE_FISH);

    hook(10.0F);
    work->pos.y = 0.0F;
    work->pos.x = LURE_CATCH_DISTANCE;
    fishing_lure_leave_water(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
}

TEST(a_lure_leaves_the_water_with_its_fish_or_without)
{
    struct task_work *work = lure(LURE_FISH);

    stage_act = STAGE_ACT(STAGE_STATION_SQUARE, 0);
    fishing_lure_leave_water(big_lure);
    CHECK_INT(work->mode, LURE_FISH);
    stage_act = STAGE_ACT(STAGE_TWINKLE, 0);
    hook(10.0F);
    work->pos.y = 0.0F;
    work->pos.x = LURE_CATCH_DISTANCE - 0.1F;
    fishing_flags |= FISHING_CAMERA;
    fishing_lure_leave_water(big_lure);
    CHECK_INT(work->mode, LURE_CATCH);
    CHECK_INT(fishing_flags, FISHING_HOOKED);
    CHECK(camera_step == fishing_camera_step_point);
    CHECK_INT(restores_high, 1);
    CHECK_INT(music_back, 1);
    /* a fish too far off is lost */
    work->mode = LURE_FISH;
    work->pos.x = LURE_CATCH_DISTANCE + 0.1F;
    fishing_flags |= FISHING_LOST | FISHING_KICK;
    fishing_lure_leave_water(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_PTR(killed, &caught);
    CHECK_PTR(big_catch, NULL);
    CHECK_INT(fishing_flags, 0);
    CHECK(camera_step == camera_step_fishing_point);
    /* the same with none */
    work->mode = LURE_LANDED;
    camera_step = NULL;
    fishing_lure_leave_water(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_INT(restores, 1);
    CHECK(camera_step == camera_step_fishing_point);
    stage_act = STAGE_ACT(STAGE_SHELTER, 0);
    fishing_lure_leave_water(big_lure);
    CHECK(camera_step == fishing_camera_step_point);
    camera_step = NULL;
    hook(10.0F);
    fishing_lure_leave_water(big_lure);
    CHECK(camera_step == fishing_camera_step_point);
    CHECK_INT(kills, 2);
    CHECK_INT(music_back, 3);
}

/* the rod's tip at 0, 0, 0: Big at the origin, his weld point lifting
 * it the 0.6 the tip drops */
static void tip_at_origin(void)
{
    record.weld_point4.y = 0.6F;
}

TEST(the_lure_comes_back_along_each_axis)
{
    struct task_work *work = lure(LURE_CATCH);

    tip_at_origin();
    work->pos.x = 0.0F;
    work->pos.y = 7.0F;
    work->pos.z = 0.0F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    CHECK_FLOAT(work->pos.y, 5.0F);
    work->pos.y = 0.0F;
    work->pos.z = -9.0F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    CHECK_FLOAT(work->pos.z, -7.0F);
    /* 5 off on an axis is out, on either side */
    work->pos.z = 0.0F;
    work->pos.x = 7.0F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    CHECK_FLOAT(work->pos.x, 5.0F);
    work->pos.x = -7.0F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    work->pos.x = 0.0F;
    work->pos.y = 7.0F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    work->pos.y = -7.0F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    work->pos.y = 0.0F;
    work->pos.z = 7.0F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    work->pos.z = -7.0F;
    CHECK_INT(fishing_lure_return(big_lure), FALSE);
    work->pos.z = -6.9F;
    CHECK_INT(fishing_lure_return(big_lure), TRUE);
}

TEST(the_rod_is_near_from_its_tip)
{
    NJS_POINT3 tip = {100.0F, 0.0F, 50.0F};
    NJS_POINT3 pos = {119.9F, -90.0F, 50.0F};

    lure(LURE_IN_WATER);
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), TRUE);
    pos.x = 100.0F;
    pos.z = 69.9F;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), TRUE);
    /* 20 itself is out */
    pos.z = 70.0F;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), FALSE);
    stage_act = ICECAP_POND;
    pos.z = 69.9F;
    pos.y = -9.9F;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), TRUE);
    pos.z = 70.0F;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), FALSE);
    /* and 10 under the water */
    pos.z = 50.0F;
    pos.y = -10.0F;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), FALSE);
}

TEST(the_rod_is_near_within_20)
{
    NJS_POINT3 tip = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 pos = {19.9F, -90.0F, 0.0F};

    lure(LURE_IN_WATER);
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), TRUE);
    stage_act = ICECAP_POND;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), FALSE);
    pos.y = -9.9F;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), TRUE);
    pos.x = 20.1F;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), FALSE);
    stage_act = 0;
    CHECK_INT(fishing_lure_at_rod(&tip, &pos), FALSE);
}

/* the reels */

TEST(a_drifting_lure_slows_and_sinks)
{
    NJS_VECTOR *speed = &motions[0].speed;
    int i;

    lure(LURE_IN_WATER);
    speed->x = 1.0F;
    speed->z = -1.0F;
    fishing_lure_drift(big_lure);
    CHECK_NEAR(speed->x, 0.95F, 0.0001F);
    CHECK_NEAR(speed->z, -0.95F, 0.0001F);
    CHECK_NEAR(speed->y, -0.005F, 0.0001F);
    /* and the other way on each axis */
    speed->x = -1.0F;
    speed->z = 1.0F;
    fishing_lure_drift(big_lure);
    CHECK_NEAR(speed->x, -0.95F, 0.0001F);
    CHECK_NEAR(speed->z, 0.95F, 0.0001F);
    for (i = 0; i < 30; i++) {
        fishing_lure_drift(big_lure);
    }
    CHECK_FLOAT(speed->x, 0.0F);
    CHECK_FLOAT(speed->z, 0.0F);
    CHECK_FLOAT(speed->y, -0.05F);
    stage_act = ICECAP_POND;
    for (i = 0; i < 30; i++) {
        fishing_lure_drift(big_lure);
    }
    CHECK_FLOAT(speed->y, -0.1F);
    hook(10.0F);
    random_value = 26000;
    fishing_lure_drift(big_lure);
    CHECK_FLOAT(speed->y, -0.05F);
    random_value = 26300;
    fishing_lure_drift(big_lure);
    CHECK_FLOAT(speed->y, 0.05F);
    fishing_flags |= FISHING_BOTTOM;
    fishing_lure_drift(big_lure);
    CHECK_FLOAT(speed->y, 0.0F);
    fishing_flags = FISHING_BOTTOM;
    fishing_lure_drift(big_lure);
    CHECK_FLOAT(speed->y, 0.0F);
}

TEST(reels_draw_the_lure_along_z_and_by_their_pace)
{
    static void (*const reels[])(struct task *task, NJS_POINT3 *tip) = {
        fishing_reel_slow, fishing_reel_fast};
    static const Float speeds[] = {0.08F, 0.2F}, lines[] = {0.1F, 0.2F};
    NJS_POINT3 tip = {100.0F, -0.6F, 0.0F};
    NJS_VECTOR *speed = &motions[0].speed;
    struct task_work *work;
    int i;

    for (i = 0; i < 2; i++) {
        work = lure(LURE_IN_WATER);
        work->pos.z = 100.0F;
        fishing_distance = 100.0F;
        fishing_line_out = 100.0F;
        reels[i](big_lure, &tip);
        CHECK_NEAR(speed->x, 0.0F, 0.0001F);
        CHECK_NEAR(speed->z, -speeds[i], 0.0001F);
        /* a fish not hooked sets no pace */
        big_catch = &caught;
        fish.weight = 5000.0F;
        fishing_flags = 0;
        reels[i](big_lure, &tip);
        CHECK_NEAR(speed->z, -speeds[i], 0.0001F);
        /* a line out just as long as the lure is far is slack */
        big_catch = NULL;
        fishing_flags = FISHING_HOOKED;
        fishing_line_out = 50.5F;
        fishing_distance = 50.5F - lines[i];
        speed->z = 1.0F;
        reels[i](big_lure, &tip);
        CHECK_NEAR(speed->z, 0.95F, 0.0001F);
    }
}

TEST(reels_draw_a_taut_line_in)
{
    static const struct {
        void (*reel)(struct task *task, NJS_POINT3 *tip);
        int button;
        Float line, speed, rise, pond_rise;
        Angle turn;
    } reels[] = {
        {fishing_reel_slow, ACTION, 0.1F, 0.08F, 0.02F, 0.06F, 1820},
        {fishing_reel_fast, JUMP, 0.2F, 0.2F, 0.06F, 0.18F, 4551},
    };
    NJS_POINT3 tip = {0.0F, -0.6F, 0.0F};
    NJS_VECTOR *speed = &motions[0].speed;
    struct task_work *work;
    int i;

    for (i = 0; i < 2; i++) {
        work = lure(LURE_IN_WATER);
        fishing_distance = 100.0F;
        fishing_line_out = 100.0F;
        fishing_reel_ang = 0;
        motions[0].aim.z = 0x100;
        reels[i].reel(big_lure, &tip);
        CHECK_NEAR(fishing_line_out, 100.0F - reels[i].line, 0.0001F);
        CHECK_NEAR(fishing_reel_ang, reels[i].turn, 1);
        CHECK_NEAR(speed->x, -reels[i].speed, 0.0001F);
        CHECK_NEAR(speed->y, reels[i].rise, 0.0001F);
        CHECK_INT(work->ang.z, 0x2100);
        CHECK_INT(fishing_flags, 0);
        CHECK_INT(sounds[SE_REEL], i);
        /* a turn past half makes the sound */
        fishing_reel_ang = 0x7fff;
        speed->y = 0.0F;
        pad_records[0].press = ACTION | JUMP;
        stage_act = ICECAP_POND;
        reels[i].reel(big_lure, &tip);
        CHECK_INT(sounds[SE_REEL], i + 1);
        CHECK_NEAR(speed->y, reels[i].pond_rise, 0.0001F);
        CHECK_INT(fishing_flags, FISHING_TWITCH);
        fishing_flags = 0;
        pad_records[0].press = (ACTION | JUMP) & ~reels[i].button;
        speed->y = 0.0F;
        hook(5000.0F);
        reels[i].reel(big_lure, &tip);
        CHECK_NEAR(speed->x, -reels[i].speed * 0.5F, 0.0001F);
        CHECK_INT(fishing_flags, FISHING_HOOKED);
        /* a slack line leaves it adrift */
        fishing_line_out = 101.0F;
        speed->x = 1.0F;
        reels[i].reel(big_lure, &tip);
        CHECK_NEAR(speed->x, 0.95F, 0.0001F);
        /* by the rod it comes out */
        stage_act = 0;
        fishing_line_out = 10.0F;
        work->pos.x = 19.0F;
        reels[i].reel(big_lure, &tip);
        CHECK_INT(work->mode, LURE_CATCH);
        big_lure = NULL;
        fishing_line_out = 10.0F;
        reels[i].reel(&tasks[0], &tip);
        CHECK_FLOAT(fishing_line_out, 10.0F);
    }
}

/* whether a reel turned by action pulls the lure aside, with the lure's aim
 * aim and Big's heading heading, and the lure's own heading after */
static Bool pulled(int action, Angle aim, Angle heading, Angle *turned)
{
    NJS_POINT3 tip = {0.0F, -10.0F, 0.0F};
    struct task_work *work = lure(LURE_IN_WATER);
    Bool pull;

    fishing_distance = 100.0F;
    fishing_line_out = 105.0F;
    record.anim.action = action;
    record.anim.frame = 14.0F;
    motions[0].aim.y = aim;
    player.ang.y = heading;
    work->ang.y = *turned;
    fishing_reel_turning(big_lure, &tip);
    pull = motions[0].speed.x != 0.0F || motions[0].speed.z != 0.0F;
    *turned = work->ang.y;
    return pull;
}

TEST(a_turn_pulls_only_within_its_angles)
{
    Angle turned = 0;

    /* to the left, up to 30 degrees off Big's heading, or past half a turn */
    CHECK_INT(pulled(ACTION_REEL_LEFT, 5460, 0, &turned), TRUE);
    CHECK_INT(pulled(ACTION_REEL_LEFT, 5461, 0, &turned), FALSE);
    CHECK_INT(pulled(ACTION_REEL_LEFT, 0x8000, 0, &turned), FALSE);
    CHECK_INT(pulled(ACTION_REEL_LEFT, 0x8001, 0, &turned), TRUE);
    /* off by the lure's aim less Big's heading */
    CHECK_INT(pulled(ACTION_REEL_LEFT, 0x1000, 0x2000, &turned), TRUE);
    /* to the right, from 330 degrees round to half a turn */
    CHECK_INT(pulled(ACTION_REEL_RIGHT, 60074, 0, &turned), FALSE);
    CHECK_INT(pulled(ACTION_REEL_RIGHT, 60075, 0, &turned), TRUE);
    CHECK_INT(pulled(ACTION_REEL_RIGHT, 0x7fff, 0, &turned), TRUE);
    CHECK_INT(pulled(ACTION_REEL_RIGHT, 0x8000, 0, &turned), FALSE);
    CHECK_INT(pulled(ACTION_REEL_RIGHT, 0x8001, 0, &turned), FALSE);
    /* the lure turns while its heading lies within 45 degrees of its aim */
    turned = -0x1800;
    pulled(ACTION_REEL_LEFT, 0x1000, 0, &turned);
    CHECK_INT(turned, -0x1800);
    turned = -0x800;
    pulled(ACTION_REEL_LEFT, 0x1000, 0, &turned);
    CHECK_INT(turned, -0x900);
    turned = 0x1000;
    pulled(ACTION_REEL_RIGHT, 0xf000, 0, &turned);
    CHECK_INT(turned, 0x1100);
}

TEST(the_rod_pulls_the_lure_aside)
{
    static const struct {
        int action;
        Float side;
    } turns[] = {
        {ACTION_REEL_LEFT, 1.0F},         {ACTION_REEL_DOWN_LEFT, 1.0F},
        {ACTION_FLOAT_REEL_LEFT, 1.0F},   {ACTION_FLOAT_REEL_DOWN_LEFT, 1.0F},
        {ACTION_REEL_RIGHT, -1.0F},       {ACTION_REEL_DOWN_RIGHT, -1.0F},
        {ACTION_FLOAT_REEL_RIGHT, -1.0F}, {ACTION_FLOAT_REEL_DOWN_RIGHT, -1.0F},
    };
    NJS_POINT3 tip = {0.0F, -10.0F, 0.0F};
    NJS_VECTOR *speed = &motions[0].speed;
    struct task_work *work;
    int i;

    for (i = 0; i < 8; i++) {
        work = lure(LURE_IN_WATER);
        fishing_distance = 100.0F;
        fishing_line_out = 105.0F;
        record.anim.action = turns[i].action;
        record.anim.frame = 14.0F;
        fishing_reel_turning(big_lure, &tip);
        CHECK_NEAR(speed->x, -0.2236F, 0.0001F);
        CHECK_NEAR(speed->z, turns[i].side * 0.4472F, 0.0001F);
        CHECK_FLOAT(speed->y, 0.04F);
        CHECK_INT(work->ang.y, turns[i].side > 0.0F ? -0x100 : 0x100);
        CHECK_INT(work->ang.z, 0x1000);
        CHECK_INT(fishing_flags, 0);
        record.anim.frame = 15.0F;
        /* it turns 45 degrees off its aim at most */
        work->ang.y = turns[i].side > 0.0F ? -0x2000 : 0x2000;
        fishing_reel_turning(big_lure, &tip);
        CHECK_INT(work->ang.y, turns[i].side > 0.0F ? -0x2000 : 0x2000);
        CHECK_INT(fishing_flags, FISHING_TWITCH);
        /* far out to that side, no more */
        motions[0].aim.y = turns[i].side > 0.0F ? 0x1600 : 0xea00;
        speed->x = 1.0F;
        work->pos.y = -90.0F;
        fishing_reel_turning(big_lure, &tip);
        CHECK_FLOAT(speed->x, 0.0F);
        CHECK_FLOAT(speed->z, 0.0F);
        CHECK_NEAR(speed->y, 0.015F, 0.0001F);
        motions[0].aim.y = turns[i].side > 0.0F ? 0x1500 : 0xeb00;
        work->ang.y = 0;
        fishing_reel_turning(big_lure, &tip);
        CHECK(speed->x < -0.1F);
    }
    /* with a slack line, or in no turn, it drifts */
    fishing_line_out = 105.1F;
    speed->x = 1.0F;
    speed->y = 1.0F;
    fishing_reel_turning(big_lure, &tip);
    CHECK_NEAR(speed->x, 0.95F, 0.0001F);
    CHECK_NEAR(speed->y, 0.015F, 0.0001F);
    fishing_line_out = 100.0F;
    record.anim.action = ACTION_STAND;
    fishing_reel_turning(big_lure, &tip);
    CHECK_FLOAT(speed->x, 0.0F);
}

/* the tension */

/* the tension's aim after a step from strain, with the fish at speed by
 * its heading, and the buttons held */
static Float aim_of(Float weight, Float strain, Float speed, int heading,
                    int held, int flags)
{
    NJS_VECTOR move = {0.0F, 0.0F, 0.0F};

    lure(LURE_FISH);
    hook(weight);
    fishing_flags = flags;
    fishing_strain = strain;
    fish.speed.x = speed;
    caught_work.ang.y = heading;
    pad_records[0].on = held;
    fishing_tension_step(big_lure, &move);
    CHECK_FLOAT(move.x, flags & FISHING_KICK ? speed : 0.0F);
    return fishing_tension_aim;
}

TEST(the_tension_aims_by_the_fish_and_the_buttons)
{
    int hooked = FISHING_HOOKED, kick = FISHING_HOOKED | FISHING_KICK;

    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0, 0, 0), 0.2F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0, 0, FISHING_PULL), 0.1F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0, 0, hooked), 0.1F, 0.0001F);
    /* a fish without a weight counts as 1000 */
    CHECK_NEAR(aim_of(0.0F, 0.0F, 0.1F, 0, 0, hooked), 0.1F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, 0, hooked), 0.3F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, ACTION, hooked), 0.6005F,
               0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, ACTION | JUMP, hooked),
               0.8005F, 0.0001F);
    /* from half on, the buttons add only their strain */
    CHECK_NEAR(aim_of(6000.0F, 0.0F, 0.1F, 0, JUMP, hooked), 0.6005F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.01F, 0.1F, 0, 0, hooked), 0.109F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.01F, 0.1F, 0, 0, hooked | FISHING_PULL),
               0.108F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0, 0, kick), 0.2F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, 0, kick), 0.32F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, JUMP, kick), 0.8205F,
               0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, ACTION, kick), 0.6205F,
               0.0001F);
    /* a long fight strains less */
    fishing_fight_steps = 1801;
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, JUMP, kick), 0.7205F,
               0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, ACTION, kick), 0.6205F,
               0.0001F);
    random_value = 16384;
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, 0, kick),
               0.32F + (0.14F * 0.6F) + 0.05F, 0.0001F);
    fishing_strain = 0.5F;
    aim_of(1000.0F, 0.5F, 0.1F, 0, 0, 0);
    CHECK_NEAR(fishing_strain, 0.499F, 0.0001F);
}

/* the tension after a step from one toward another. with no fish, the aim is
 * 0.1 */
static Float eased(Float from)
{
    NJS_VECTOR move = {0.0F, 0.0F, 0.0F};

    big_catch = NULL;
    fishing_tension = from;
    fishing_tension_step(big_lure, &move);
    return fishing_tension;
}

TEST(the_tension_aims_by_more_of_the_fish)
{
    int hooked = FISHING_HOOKED, kick = FISHING_HOOKED | FISHING_KICK;
    NJS_VECTOR move = {0.0F, 0.0F, 0.0F};

    /* the weight in 10000ths */
    CHECK_NEAR(aim_of(3000.0F, 0.0F, 0.1F, 0, 0, hooked), 0.3F, 0.0001F);
    /* a pull eases a strain of 0 no further, nor does a free line */
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0, 0, hooked | FISHING_PULL), 0.1F,
               0.0001F);
    aim_of(1000.0F, 0.0F, 0.1F, 0, 0, 0);
    CHECK_FLOAT(fishing_strain, 0.0F);
    /* a kick pulls by the speed along the lure's aim */
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x6000, 0, kick),
               0.11F + (0.1F * 0.7071F * 2.1F), 0.0001F);
    /* across it pulls not at all: the easy pull */
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x4000, 0, kick), 0.2F, 0.0001F);
    /* a long fight from step 1801 on */
    fishing_fight_steps = 1800;
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x8000, JUMP, kick), 0.8205F,
               0.0001F);
    fishing_fight_steps = 0;
    /* an aim of half takes no help from the buttons, only their strain */
    CHECK_NEAR(aim_of(5000.0F, 0.0F, 0.0F, 0, JUMP, hooked), 0.5005F, 0.0001F);
    CHECK_NEAR(aim_of(2500.0F, 0.0F, 0.0F, 0, JUMP, kick), 0.5005F, 0.0001F);
    /* the fish's heading counts from the lure's aim */
    lure(LURE_FISH);
    hook(1000.0F);
    fishing_strain = 0.0F;
    fishing_flags = kick;
    fish.speed.x = 0.1F;
    caught_work.ang.y = (Sint16)0xc000;
    motions[0].aim.y = 0x4000;
    fishing_tension_step(big_lure, &move);
    CHECK_NEAR(fishing_tension_aim, 0.11F + 0.21F, 0.0001F);
    lure(LURE_FISH);
    hook(1000.0F);
    fishing_strain = 0.0F;
    fish.speed.x = 0.1F;
    caught_work.ang.y = (Sint16)0xc000;
    motions[0].aim.y = 0x4000;
    fishing_tension_step(big_lure, &move);
    CHECK_NEAR(fishing_tension_aim, 0.1F + 0.2F, 0.0001F);
    CHECK_NEAR(aim_of(1000.0F, 0.0F, 0.1F, 0x6000, 0, hooked),
               0.1F + (0.1F * 0.7071F * 2.0F), 0.0001F);
    /* a long fight eases an aim past 0.8, not one of just 0.8 */
    fishing_fight_steps = 1801;
    CHECK_FLOAT(aim_of(0x1.f40002p+11F, 0.0F, 0.0F, 0, 0, kick), 0.8F);
}

/* the tension a step leaves, from from, aiming at a fish of weight with no
 * pull, so at weight / 10000 */
static Float eased_to(Float weight, Float from)
{
    fishing_tension = from;
    aim_of(weight, 0.0F, 0.0F, 0, 0, FISHING_HOOKED);
    return fishing_tension;
}

TEST(the_tension_steps_002_at_a_gap_of_002)
{
    Float aim = 201.0F * 0.0001F;

    CHECK_FLOAT(eased_to(201.0F, aim - 0.02F), aim - 0.02F + 0.002F);
    aim = 100.0F * 0.0001F;
    CHECK_FLOAT(eased_to(100.0F, aim + 0.02F), aim + 0.02F - 0.002F);
}

TEST(the_tension_eases_on_a_frames_first_step)
{
    lure(LURE_FISH);
    CHECK_NEAR(eased(0.0F), 0.02F, 0.00001F);
    CHECK_NEAR(eased(0.5F), 0.48F, 0.00001F);
    CHECK_NEAR(eased(0.09F), 0.092F, 0.00001F);
    CHECK_NEAR(eased(0.11F), 0.108F, 0.00001F);
    CHECK_NEAR(eased(0.0999F), 0.1F, 0.00001F);
    CHECK_FLOAT(eased(0.1F), 0.1F);
    CHECK_FLOAT(eased(-0.5F), 0.0F);
    frame_step = 1;
    CHECK_FLOAT(eased(0.5F), 0.5F);
}

TEST(the_line_warns_and_then_snaps)
{
    NJS_VECTOR move = {0.0F, 0.0F, 0.0F};
    int i;

    lure(LURE_FISH);
    eased(0.5F);
    CHECK_INT(stops[SE_STRAIN], 1);
    hook(1000.0F);
    fishing_strain = 2.0F;
    fishing_tension = 0.99F;
    fishing_tension_step(big_lure, &move);
    CHECK_FLOAT(fishing_tension, 1.0F);
    CHECK_INT(fishing_flags & FISHING_SNAPPED, FISHING_SNAPPED);
    CHECK_INT(music, MUSIC_FISHMISS);
    CHECK_INT(made, 2);
    CHECK(tasks[1].step == fishing_catch_step);
    CHECK_INT(CATCH_VARS(tasks[1].work)->weight, 1000);
    CHECK_INT(CATCH_VARS(tasks[1].work)->kind, CATCH_SNAPPED);
    CHECK_INT(sounds[SE_STRAIN], 1);
    frame_step = 1;
    for (i = 0; i < 119; i++) {
        fishing_tension_step(big_lure, &move);
        CHECK_INT(sounds[SE_STRAIN], 1);
    }
    fishing_tension_step(big_lure, &move);
    CHECK_INT(sounds[SE_STRAIN], 2);
    /* just 0.8 warns too */
    fishing_warn_steps = 0;
    fishing_tension = 0.8F;
    fishing_tension_step(big_lure, &move);
    CHECK_INT(sounds[SE_STRAIN], 3);
}

TEST(a_tension_eased_to_just_1_snaps)
{
    NJS_VECTOR move = {0.0F, 0.0F, 0.0F};

    lure(LURE_FISH);
    hook(1000.0F);
    fishing_strain = 2.0F;
    fishing_tension = 0.98F;
    fishing_tension_step(big_lure, &move);
    CHECK_FLOAT(fishing_tension, 1.0F);
    CHECK_INT(fishing_flags & FISHING_SNAPPED, FISHING_SNAPPED);
}

TEST(a_fish_pulls_when_it_kicks_or_big_rests)
{
    lure(LURE_FISH);
    CHECK_INT(fishing_fish_pulls(big_lure), FALSE);
    fishing_flags = FISHING_KICK | FISHING_PULL;
    CHECK_INT(fishing_fish_pulls(big_lure), TRUE);
    fishing_flags = FISHING_HOOKED | FISHING_PULL;
    CHECK_INT(fishing_fish_pulls(big_lure), FALSE);
    fishing_flags = FISHING_HOOKED;
    CHECK_INT(fishing_fish_pulls(big_lure), TRUE);
    pad_records[0].off = ACTION;
    CHECK_INT(fishing_fish_pulls(big_lure), FALSE);
    pad_records[0].off = JUMP;
    CHECK_INT(fishing_fish_pulls(big_lure), FALSE);
    big_lure = NULL;
    fishing_flags = FISHING_KICK;
    CHECK_INT(fishing_fish_pulls(&tasks[0]), FALSE);
}

/* the swim */

TEST(a_free_lure_sinks_to_the_bottom)
{
    struct task_work *work = lure(LURE_IN_WATER);

    motions[0].speed.y = -0.05F;
    fishing_lure_swim(big_lure);
    CHECK_NEAR(work->pos.y, -10.05F, 0.0001F);
    CHECK_FLOAT(wall.radius, 0.5F);
    CHECK_FLOAT(fishing_get_water(), 0.0F);
    work->pos.y = -49.51F;
    motions[0].speed.x = 0.3F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, -49.55F);
    CHECK_INT(fishing_flags, FISHING_BOTTOM | FISHING_SPLASH);
    CHECK_INT(sounds[SE_LURE_BOTTOM], 1);
    CHECK_INT(made, 2);
    CHECK(tasks[1].step == fishing_splash_step);
    /* one splash until it fades */
    motions[0].speed.x = 0.3F;
    fishing_lure_swim(big_lure);
    CHECK_INT(made, 2);
}

TEST(a_button_reels_the_lure_and_it_leaves_only_at_a_shore)
{
    struct task_work *work = lure(LURE_IN_WATER);

    fishing_distance = 100.0F;
    pad_records[0].on = ACTION;
    fishing_lure_swim(big_lure);
    CHECK_NEAR(work->pos.x, 99.92F, 0.001F);
    motions[0].speed.y = 0.0F;
    pad_records[0].on = JUMP;
    fishing_lure_swim(big_lure);
    CHECK_NEAR(work->pos.x, 99.72F, 0.001F);
    motions[0].speed.y = 0.0F;
    pad_records[0].on = JUMP | ACTION;
    fishing_lure_swim(big_lure);
    CHECK_NEAR(work->pos.x, 99.52F, 0.001F);
    /* at the top it stays under the water */
    work->pos.y = -0.61F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, -0.6F);
    CHECK_FLOAT(motions[0].speed.y, 0.0F);
    CHECK_INT(work->mode, LURE_IN_WATER);
    /* an upright wall there brings it out */
    wall.hit = TRUE;
    wall.ang.x = 0x4000;
    wall.move.y = 0.06F;
    stage_act = STAGE_ACT(STAGE_BEACH, 0);
    fishing_lure_swim(big_lure);
    CHECK_INT(work->mode, LURE_IN_WATER);
    stage_act = STAGE_ACT(STAGE_TWINKLE, 0);
    fishing_lure_swim(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
}

TEST(a_ceiling_at_the_waters_top_brings_the_lure_out)
{
    struct task_work *work = lure(LURE_IN_WATER);

    plane(2, 1.9F, 0);
    fishing_lure_swim(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
    CHECK_FLOAT(work->pos.y, 1.9F);
    work = lure(LURE_IN_WATER);
    plane(2, 2.1F, 0);
    fishing_lure_swim(big_lure);
    CHECK_INT(work->mode, LURE_IN_WATER);
    /* but not in a pen */
    work = lure(LURE_IN_WATER);
    plane(2, 1.9F, 0);
    stage_act = ICECAP_POND;
    fishing_cast_pos = fishing_pens[0];
    work->pos.x = 1470.0F;
    work->pos.z = 99.0F;
    fishing_lure_swim(big_lure);
    CHECK_INT(work->mode, LURE_IN_WATER);
}

TEST(a_pulling_fish_swims_off_with_the_lure)
{
    struct task_work *work = lure(LURE_FISH);

    hook(1000.0F);
    fish.speed.x = 1.0F;
    fish.speed.y = -0.5F;
    fishing_distance = 299.0F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.x, 101.0F);
    CHECK_FLOAT(work->pos.y, -10.5F);
    CHECK_FLOAT(wall.radius, 5.5F);
    CHECK_FLOAT(motions[0].speed.x, 1.0F);
    CHECK_INT(fishing_flags, FISHING_HOOKED);
    fishing_distance = 301.0F;
    fishing_lure_swim(big_lure);
    CHECK_INT(fishing_flags, FISHING_HOOKED | FISHING_LOST);
    fishing_flags = FISHING_HOOKED;
    record.upgrades = PLAYER_BIG_POWER_ROD;
    fishing_distance = 399.0F;
    fishing_lure_swim(big_lure);
    CHECK_INT(fishing_flags, FISHING_HOOKED);
    fishing_distance = 401.0F;
    fishing_lure_swim(big_lure);
    CHECK_INT(fishing_flags, FISHING_HOOKED | FISHING_LOST);
    /* between the top and the bottom, 5.5 off each */
    work->pos.y = -5.7F;
    fish.speed.y = 1.0F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, -5.6F);
    work->pos.y = -44.6F;
    fish.speed.y = -1.0F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, -45.5F);
    /* no fish, no move */
    big_catch = NULL;
    work->pos.x = 5.0F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.x, 5.0F);
}

TEST(a_ceiling_counts_from_the_waters_top)
{
    /* the water, the ceiling, and whether it brings the lure out */
    static const struct {
        Float water, ceiling;
        Bool out;
    } tops[] = {{-4.0F, -3.0F, TRUE},
                {0.0F, 2.0F, FALSE},
                {0.0F, -2.0F, FALSE},
                {0.0F, -1.9F, TRUE}};
    int i;

    for (i = 0; i < 4; i++) {
        struct task_work *work = lure(LURE_IN_WATER);

        planes[1].level = tops[i].water;
        plane(2, tops[i].ceiling, 0);
        fishing_lure_swim(big_lure);
        CHECK_INT(work->mode, tops[i].out ? LURE_BACK : LURE_IN_WATER);
    }
}

/* the lure swims by its own speed, or the fish's, against a wall and a
 * floor. only both met, both upright, hold it to a fall three times over */
TEST(only_two_upright_surfaces_make_it_slide)
{
    int pulled, met;

    for (pulled = 0; pulled < 2; pulled++) {
        for (met = 0; met < 16; met++) {
            Bool wall_met = met & 1, floor_met = (met & 2) != 0;
            struct task_work *work = lure(pulled ? LURE_FISH : LURE_IN_WATER);
            Bool slides = met == 15;

            if (pulled) {
                hook(1000.0F);
            }
            work->pos.y = -25.0F;
            wall.hit = wall_met;
            wall.move.x = 1.0F;
            wall.move.y = -0.5F;
            wall.move.z = 2.0F;
            wall.ang.x = met & 4 ? 0x4000 : 0;
            wall.ang.y = wall.ang.z = 0;
            memset(hits, 0, sizeof hits);
            meets[0] = floor_met;
            hits[0].normal.y = 1.0F;
            hits[0].ang_x = met & 8 ? 0x4000 : 0;
            hits[0].speed = wall.move;
            if (!wall_met && !floor_met) {
                continue;
            }
            fishing_lure_swim(big_lure);
            CHECK_NEAR(work->pos.x, slides ? 100.0F : 101.0F, 1e-4F);
            CHECK_NEAR(work->pos.y, slides ? -26.5F : -25.5F, 1e-4F);
            CHECK_NEAR(work->pos.z, slides ? 0.0F : 2.0F, 1e-4F);
            /* both sweeps start from level */
            CHECK_INT(wall.asked_ang.x, 0);
            CHECK_INT(wall.asked_ang.y, 0);
            CHECK_INT(wall.asked_ang.z, 0);
            CHECK_FLOAT(swept_normal.x, 0.0F);
            CHECK_FLOAT(swept_normal.y, 1.0F);
            CHECK_FLOAT(swept_normal.z, 0.0F);
        }
    }
}

TEST(a_pulling_fishs_limits_are_where_they_say)
{
    struct task_work *work = lure(LURE_FISH);
    Float top = 0.0F - 5.5F - 0.1F;

    hook(1000.0F);
    work->pos.y = -7.0F;
    fish.speed.y = 1.45F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, top);
    CHECK_FLOAT(motions[0].speed.y, 0.0F);
    /* a move just to the top is made whole */
    work->pos.y = -7.0F;
    fish.speed.y = top + 7.0F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, top);
    CHECK_FLOAT(motions[0].speed.y, top + 7.0F);
    /* one just to the bottom is made from the bottom on */
    work->pos.y = -44.0F;
    fish.speed.y = -0.5F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, -45.0F);
    /* of 0.03 or less, it's no move there */
    work->pos.y = -44.5F;
    fish.speed.y = -0.03F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, -44.5F);
    work->pos.y = -44.5F;
    fish.speed.y = -0.031F;
    fishing_lure_swim(big_lure);
    CHECK_NEAR(work->pos.y, -44.531F, 1e-4F);
    /* between a top and a bottom too close for it, it stays */
    planes[0].level = -11.0F;
    work->pos.x = 100.0F;
    work->pos.y = top;
    fish.speed.x = 1.0F;
    fish.speed.y = 0.0F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, top);
    CHECK_FLOAT(work->pos.x, 100.0F);
}

TEST(a_fish_is_lost_only_past_its_distance)
{
    lure(LURE_FISH);
    hook(1000.0F);
    fishing_distance = 300.0F;
    fishing_lure_swim(big_lure);
    CHECK_INT(fishing_flags, FISHING_HOOKED);
    record.upgrades = PLAYER_BIG_POWER_ROD;
    fishing_distance = 400.0F;
    fishing_lure_swim(big_lure);
    CHECK_INT(fishing_flags, FISHING_HOOKED);
}

TEST(a_pulled_rod_turns_the_reel_not_the_buttons)
{
    int pulled;

    for (pulled = 0; pulled < 2; pulled++) {
        struct task_work *work = lure(LURE_IN_WATER);

        fishing_distance = 100.0F;
        pad_records[0].on = ACTION;
        fishing_flags = pulled ? FISHING_PULL : 0;
        fishing_lure_swim(big_lure);
        CHECK_NEAR(work->pos.x, pulled ? 100.0F : 99.92F, 0.01F);
    }
}

TEST(the_ponds_ceiling_does_not_hold_the_lure)
{
    static const struct {
        int stage, ang_x, ang_z;
    } slopes[] = {{1, 0, 0x8000}, {1, 1, 0x8000}, {1, 0, 0x8001},
                  {1, 0, 0},      {0, 0, 0x8000}, {0, 1, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        struct task_work *work = lure(LURE_IN_WATER);

        stage_act = slopes[i].stage ? ICECAP_POND : STAGE_ACT(STAGE_TWINKLE, 0);
        work->pos.y = -25.0F;
        wall.hit = TRUE;
        wall.move.y = 0.75F;
        wall.ang.x = slopes[i].ang_x;
        wall.ang.z = slopes[i].ang_z;
        fishing_lure_swim(big_lure);
        CHECK(motions[0].speed.y < 0.0F);
        CHECK_FLOAT(work->pos.y,
                    -25.0F + (i == 0 ? motions[0].speed.y : 0.75F));
    }
}

/* the lure from y, by a move the wall gives it */
static struct task_work *moved(Float y, Float move_y, int wall_ang)
{
    struct task_work *work = lure(LURE_IN_WATER);

    work->pos.y = y;
    wall.hit = TRUE;
    memset(&wall.move, 0, sizeof wall.move);
    wall.move.y = move_y;
    wall.ang.x = wall_ang;
    fishing_lure_swim(big_lure);
    return work;
}

TEST(a_free_lures_limits_are_where_they_say)
{
    Float top = 0.0F - 0.5F - 0.1F;
    struct task_work *work;

    /* just at the top, an upright wall doesn't bring it out yet */
    work = moved(-2.0F, top + 2.0F, 0x4000);
    CHECK_INT(work->mode, LURE_IN_WATER);
    CHECK_FLOAT(work->pos.y, top);
    work = moved(-49.0F, -0.5F, 0);
    CHECK_INT(fishing_flags, FISHING_BOTTOM | FISHING_SPLASH);
    sounds[SE_LURE_BOTTOM] = 0;
    moved(-49.4F, -0.15F, 0);
    CHECK_INT(sounds[SE_LURE_BOTTOM], 1);
    moved(-49.4F, -0.149F, 0);
    CHECK_INT(sounds[SE_LURE_BOTTOM], 1);
    CHECK_INT(fishing_flags, FISHING_BOTTOM);
    work = moved(-49.5F, -0.03F, 0);
    CHECK_FLOAT(work->pos.y, -49.5F);
    work = moved(-49.5F, -0.031F, 0);
    CHECK_NEAR(work->pos.y, -49.531F, 1e-4F);
}

TEST(a_lure_the_bottom_lifts_out_leaves_the_water)
{
    struct task_work *work = lure(LURE_IN_WATER);

    wall.hit = TRUE;
    memset(&wall.move, 0, sizeof wall.move);
    planes[0].level = -1.0F; /* its middle at 0.5 under */
    work->pos.y = -0.9F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(work->pos.y, -0.5F);
    CHECK_INT(work->mode, LURE_IN_WATER);
    planes[0].level = -0.5F;
    work->pos.y = -0.45F;
    fishing_lure_swim(big_lure);
    CHECK_INT(work->mode, LURE_BACK);
}

TEST(a_free_lures_tension_wavers)
{
    Float still;

    lure(LURE_IN_WATER);
    fishing_tension_aim = 0.0F;
    fishing_lure_swim(big_lure);
    still = fishing_tension_aim;
    lure(LURE_IN_WATER);
    fishing_tension_aim = 0.0F;
    random_value = 16384;
    fishing_lure_swim(big_lure);
    /* half of 0.1 in the tension's own step, and as much after it */
    CHECK_NEAR(fishing_tension_aim, still + 0.1F, 1e-5F);
}

TEST(without_water_the_lure_keeps_the_last_height)
{
    lure(LURE_IN_WATER);
    world_count = 1;
    fishing_water = 30.0F;
    fishing_lure_swim(big_lure);
    CHECK_FLOAT(fishing_get_water(), 30.0F);
}

/* the surfaces */

static struct near_surfaces found;

/* both finders at the lure, which must agree */
static void find(int skip)
{
    struct near_surfaces same;
    NJS_POINT3 *pos = &works[0].work.pos;
    Float height;

    memset(&found, 0x55, sizeof found);
    memset(&same, 0x55, sizeof same);
    height = fishing_find_surfaces(pos->x, pos->y, pos->z, skip, &found);
    CHECK_FLOAT(height, found.below.height);
    CHECK_FLOAT(fishing_find_surfaces_at(&works[0].work, skip, &same), height);
    CHECK(memcmp(&found, &same, sizeof found) == 0);
}

TEST(the_nearest_surfaces_about_a_point)
{
    lure(LURE_IN_WATER);
    planes[0].ang_x = 1;
    planes[0].ang_z = 2;
    planes[1].ang_x = 3;
    planes[1].ang_z = 4;
    plane(2, 60.0F, 0x40);
    plane(3, -60.0F, WORLD_WATER);
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.below.height, -50.0F);
    CHECK_INT(found.below.ang_x, 1);
    CHECK_INT(found.below.ang_z, 2);
    CHECK_INT(found.below.flags, 0);
    CHECK_FLOAT(found.above.height, 0.0F);
    CHECK_INT(found.above.ang_x, 3);
    CHECK_INT(found.above.ang_z, 4);
    CHECK_INT(found.above.flags, WORLD_WATER);
    CHECK_FLOAT(found.water.height, 0.0F);
    CHECK_INT(found.water.ang_x, 3);
    find(SKIP_WATER_ABOVE);
    CHECK_FLOAT(found.above.height, 60.0F);
    CHECK_INT(found.above.flags, 0x40);
    CHECK_FLOAT(found.water.height, 0.0F);
    /* water under it */
    planes[3].level = -12.0F;
    planes[3].ang_z = 9;
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.below.height, -12.0F);
    CHECK_FLOAT(found.water.height, -12.0F);
    CHECK_INT(found.water.ang_z, 9);
    find(SKIP_WATER_BELOW);
    CHECK_FLOAT(found.below.height, -50.0F);
    CHECK_FLOAT(found.water.height, -12.0F);
    CHECK_FLOAT(found.above.height, 0.0F);
    world_count = 0;
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.above.height, GROUND_FAR);
    CHECK_FLOAT(found.below.height, -GROUND_FAR);
    CHECK_FLOAT(found.water.height, GROUND_FAR);
}

TEST(a_tasks_surface_counts_within_its_radius)
{
    struct task owner = {0};
    struct task_force force = {0};
    int i;

    lure(LURE_IN_WATER);
    world_objects[0].owner = &owner;
    model.r = 10.0F;
    for (i = 0; i < 3; i++) {
        objects[0].model = &model;
        objects[0].scl[0] = objects[0].scl[1] = objects[0].scl[2] = 1.0F;
        objects[0].scl[i] = 3.0F;
        objects[0].pos[0] = 129.0F;
        find(SKIP_NOTHING);
        CHECK_FLOAT(found.below.height, -50.0F);
        objects[0].pos[0] = 131.0F;
        find(SKIP_NOTHING);
        CHECK_FLOAT(found.below.height, -GROUND_FAR);
    }
    objects[0].pos[0] = 100.0F;
    owner.force = (void *)&force;
    force.speed.y = 2.0F;
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.below.height, -48.0F);
}

TEST(a_surface_by_the_way_along_each_axis)
{
    struct task owner = {0};
    struct task_force force = {0};
    struct task_work *work = lure(LURE_IN_WATER);

    /* from its middle at z 50, not from the origin's side */
    world_objects[0].owner = &owner;
    objects[0].model = &model;
    objects[0].scl[0] = objects[0].scl[1] = objects[0].scl[2] = 3.0F;
    model.r = 10.0F;
    work->pos.z = 40.0F;
    objects[0].pos[0] = 100.0F;
    objects[0].pos[2] = 50.0F;
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.below.height, -50.0F);
    objects[0].pos[2] = 70.0F; /* its radius reaches just there */
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.below.height, -50.0F);
    objects[0].pos[2] = 71.0F;
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.below.height, -GROUND_FAR);

    /* a task's speed lifts its ceiling as its floor */
    work->pos.z = 0.0F;
    objects[0].pos[2] = 0.0F;
    owner.force = (void *)&force;
    force.speed.y = 2.0F;
    planes[0].level = -5.0F;
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.above.height, -3.0F);
    /* and one it brings to the very point is no ceiling */
    force.speed.y = -5.0F;
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.above.height, 0.0F);
}

TEST(the_first_of_two_alike_surfaces_is_kept)
{
    struct task_work *work = lure(LURE_IN_WATER);

    world_objects[1].flags = 0;
    planes[0].ang_x = 1;
    planes[1].ang_x = 2;
    plane(2, -50.0F, 0);
    planes[2].ang_x = 3;
    plane(3, 0.0F, 0);
    planes[3].ang_x = 4;
    find(SKIP_NOTHING);
    CHECK_INT(found.below.ang_x, 1);
    CHECK_INT(found.above.ang_x, 2);
    /* a floor at the very point holds it */
    planes[0].level = work->pos.y;
    find(SKIP_NOTHING);
    CHECK_FLOAT(found.below.height, -10.0F);
}

TEST(the_water_is_the_one_nearer_to_the_point)
{
    /* the point, the water listed first, then the one on its other side,
     * and which is the nearer: the first where neither is */
    static const struct {
        Float at, first, second, nearer;
    } waters[] = {
        {-10.0F, -20.0F, 5.0F, -20.0F}, {-10.0F, -20.0F, 0.0F, -20.0F},
        {-10.0F, -20.0F, -1.0F, -1.0F}, {10.0F, 22.0F, -3.0F, 22.0F},
        {10.0F, 22.0F, -2.0F, 22.0F},   {10.0F, 22.0F, -1.0F, -1.0F}};
    struct task_work *work = lure(LURE_IN_WATER);
    int i;

    for (i = 0; i < 6; i++) {
        work->pos.y = waters[i].at;
        plane(0, waters[i].first, WORLD_WATER);
        plane(1, waters[i].second, WORLD_WATER);
        find(SKIP_NOTHING);
        CHECK_FLOAT(found.water.height, waters[i].nearer);
    }
}

/* the turns */

/* the model's roll after a step from it, with the lure at 0x3000 about z */
static int swayed(int roll)
{
    works[0].work.ang.z = 0x3000;
    LURE(big_lure)->sway[SWAY_ROLL] = roll;
    fishing_lure_sway(big_lure);
    return LURE(big_lure)->sway[SWAY_ROLL];
}

TEST(the_sways_limits_are_where_they_say)
{
    int limit = NJM_DEG_ANG(355);

    lure(LURE_FLY); /* out of the rod's modes, just */
    /* opposite, it hangs */
    CHECK_INT(swayed(0x8000 - 0x3000), 0x5000);
    CHECK_INT(swayed(0x8001 - 0x3000), 0x5001 + 910);
    CHECK_INT(swayed(0x7fff - 0x3000), 0x4fff - 910);
    CHECK_INT(swayed(1000 - 0x3000), 90 - 0x3000);
    CHECK_INT(swayed(limit - 0x10000 - 0x3000), limit - 0x10000 - 0x3000 + 910);
    CHECK_INT(swayed(limit + 1 - 0x10000 - 0x3000), -0x3000);
    /* at a speed of just 0.1 it's still */
    motions[0].speed.x = 0.1F;
    CHECK_INT(swayed(0), -910);
    /* a fish sets each turn, and the bottom */
    child.ang[0] = child.ang[1] = child.ang[2] = 7;
    fishing_flags = FISHING_HOOKED;
    fishing_lure_sway(big_lure);
    CHECK_NEAR(child.ang[0], 14563, 1);
    CHECK_INT(child.ang[1], -0x4000);
    CHECK_INT(child.ang[2], 0);
    child.ang[0] = child.ang[1] = child.ang[2] = 7;
    fishing_flags = FISHING_BOTTOM;
    LURE(big_lure)->sway[SWAY_ROLL] = 5;
    LURE(big_lure)->sway[SWAY_BOTTOM_Z] = 6;
    fishing_lure_sway(big_lure);
    CHECK_INT(child.ang[0], 5);
    CHECK_INT(child.ang[1], 0);
    CHECK_INT(child.ang[2], 6);
}

TEST(the_model_sways_in_the_lure)
{
    struct task_work *work = lure(LURE_IN_WATER);
    Sint16 *sway = LURE(big_lure)->sway;

    child.evalflags = ~0;
    work->ang.z = 0x3000;
    fishing_lure_sway(big_lure);
    CHECK_INT(child.evalflags & NJD_EVAL_UNIT_ANG, 0);
    CHECK_INT(sway[SWAY_PHASE], 0x800);
    CHECK_INT(child.ang[0], (int)(njSin(0x800) * 4096.0F));
    CHECK_INT(sway[SWAY_ROLL], -910);
    CHECK_INT(child.ang[2], -910);
    sway[SWAY_ROLL] = -0x3000 - 800;
    fishing_lure_sway(big_lure);
    CHECK_INT(sway[SWAY_ROLL], -0x3000);
    sway[SWAY_ROLL] = 0x6000;
    fishing_lure_sway(big_lure);
    CHECK_INT(sway[SWAY_ROLL], 0x6000 + 910);
    /* moving, reeled or on the rod, it lies at 80 degrees */
    motions[0].speed.x = 0.2F;
    fishing_lure_sway(big_lure);
    CHECK_NEAR(sway[SWAY_ROLL], 14563, 1);
    motions[0].speed.x = 0.0F;
    sway[SWAY_ROLL] = 0;
    pad_records[0].press = JUMP;
    fishing_lure_sway(big_lure);
    CHECK_NEAR(sway[SWAY_ROLL], 14563, 1);
    pad_records[0].press = 0;
    sway[SWAY_ROLL] = 0;
    work->mode = LURE_WAIT;
    fishing_lure_sway(big_lure);
    CHECK_NEAR(sway[SWAY_ROLL], 14563, 1);
    fishing_flags = FISHING_BOTTOM;
    fishing_lure_sway(big_lure);
    CHECK_NEAR(child.ang[0], 14563, 1);
    CHECK_INT(child.ang[1], 0);
    CHECK_INT(child.ang[2], 0);
    fishing_flags = FISHING_HOOKED;
    fishing_lure_sway(big_lure);
    CHECK_INT(child.ang[1], -0x4000);
    big_catch = &caught;
    caught_work.ang.y = 0x100;
    work->ang.y = 0x20;
    fishing_lure_sway(big_lure);
    CHECK_INT(child.ang[1], 0xc120);
    CHECK_NEAR(child.ang[0], 14563, 1);
    child.ang[1] = 7;
    big_lure = NULL;
    fishing_lure_sway(&tasks[0]);
    CHECK_INT(child.ang[1], 7);
}

static int pitched(int from)
{
    works[0].work.ang.x = from;
    fishing_lure_pitch(&tasks[0]);
    return works[0].work.ang.x;
}

TEST(the_lure_pitches_as_it_moves)
{
    lure(LURE_IN_WATER);
    CHECK_INT(pitched(0x100), 0x80);
    CHECK_INT(pitched(0x40), 0);
    CHECK_INT(pitched(0xff00), 0xff80);
    CHECK_INT(pitched(0xffc0), 0);
    CHECK_INT(motions[0].aim.y, 0);
    works[0].work.pos.x = 0.0F;
    works[0].work.pos.z = 9.0F;
    fishing_flags = FISHING_HOOKED;
    CHECK_INT(pitched(0x100), 0x80);
    CHECK_INT(pitched(0x80), 0);
    CHECK_INT(pitched(0xff00), 0xff80);
    CHECK_INT(pitched(0xff80), 0);
    CHECK_NEAR(motions[0].aim.y, 0x4000, 1);
    fishing_flags = FISHING_BOTTOM;
    CHECK_INT(pitched(0), 0x80);
    CHECK_INT(pitched(0x17c0), 0x1800);
    /* @bug: a tilt below level jumps there too */
    CHECK_INT(pitched(0xff00), 0x1800);
    fishing_flags = 0;
    motions[0].speed.z = 1.0F;
    CHECK_INT(pitched(0), 0x200);
    CHECK_INT(pitched(0x900), 0x700);
    CHECK_INT(motions[0].aim.x, 0xf800);
    CHECK_INT(pitched(0xf900), 0xf700);
    CHECK_INT(pitched(0xf700), 0xf900);
    CHECK_INT(motions[0].aim.x, 0x800);
    pad_records[0].on = ACTION;
    CHECK_INT(pitched(0), 0x200);
    pad_records[0].on = JUMP;
    CHECK_INT(pitched(0x1000), 0x1c00);
    CHECK_INT(pitched(0x1500), 0x900);
    CHECK_INT(pitched(0xeb00), 0xf700);
    big_lure = NULL;
    CHECK_INT(pitched(0x100), 0x100);
}

TEST(the_pitchs_limits_are_where_they_say)
{
    /* the aim before the step, the pitch, and both after. moving, the pitch
     * swings about 0x800 either way with no jump button held */
    static const struct {
        int button, aim, from, to, then;
    } swings[] = {
        {0, 0, 0x800, 0xa00, 0},
        {0, 0, 0x801, 0x601, 0xf800},
        {0, 0, 0x37ff, 0x35ff, 0xf800},
        {0, 0, 0x3800, 0x3a00, 0},
        {0, 0x9000, 0xc800, 0xc600, 0x9000},
        {0, 0x9000, 0xc801, 0xca01, 0x800},
        {0, 0x9000, 0xf7ff, 0xf9ff, 0x800},
        {0, 0x9000, 0xf800, 0xf600, 0x9000},
        {0, 0x7fff, 0, 0x200, 0x7fff},
        {0, 0x8000, 0x300, 0x100, 0x8000},
        {JUMP, 0, 0x1400, 0x2000, 0},
        {JUMP, 0, 0x1401, 0x801, 0xec00},
        {JUMP, 0x9000, 0xebff, 0xf7ff, 0x1400},
        {JUMP, 0x9000, 0xec00, 0xe000, 0x9000},
    };
    int i;

    lure(LURE_IN_WATER);
    for (i = 0; i < 2; i++) {
        /* hooked, and then still */
        fishing_flags = i == 0 ? FISHING_HOOKED : 0;
        CHECK_INT(pitched(0x81), 1);
        CHECK_INT(pitched(0x80), 0);
        CHECK_INT(pitched(0x8000), 0x7f80);
        CHECK_INT(pitched(0x8001), 0x8081);
        CHECK_INT(pitched(0xff7f), 0xffff);
        CHECK_INT(pitched(0xff80), 0);
        CHECK_INT(pitched(0xff81), 0);
    }
    fishing_flags = FISHING_BOTTOM;
    CHECK_INT(pitched(0x1780), 0x1800);
    CHECK_INT(pitched(0x1781), 0x1800);
    /* below level, as no store leaves it */
    CHECK_INT(pitched(-0x100), 0xfe80);
    CHECK_INT(pitched(-0x1781), 0xe800);
    CHECK_INT(pitched(-0x1700), 0xe880);
    fishing_flags = 0;
    motions[0].speed.x = 1.0F;
    for (i = 0; i < (int)(sizeof swings / sizeof *swings); i++) {
        pad_records[0].on = swings[i].button;
        motions[0].aim.x = swings[i].aim;
        CHECK_INT(pitched(swings[i].from), swings[i].to);
        CHECK_INT(motions[0].aim.x, swings[i].then);
    }
    /* its bearing is from Big, wherever he stands */
    player.pos.x = 90.0F;
    player.pos.z = 30.0F;
    works[0].work.pos.z = 30.0F;
    pitched(0);
    CHECK_NEAR(motions[0].aim.y, 0, 1);
    works[0].work.pos.x = 90.0F;
    works[0].work.pos.z = 40.0F;
    pitched(0);
    CHECK_NEAR(motions[0].aim.y, 0x4000, 1);
}

TEST(the_turns_limits_are_where_they_say)
{
    static const int yaws[][2] = {
        {0x8000, 0x8000}, {0x8001, 0x8041}, {0x7fff, 0x7fbf}, {0x80, 0x40},
        {0x7f, 0},        {0xff80, 0xffc0}, {0xff81, 0}};
    static const int rolls[][2] = {
        {0x8000, 0x8000}, {0x8001, 0x8081}, {0x7fff, 0x7f7f}, {0x81, 1},
        {0x80, 0},        {0xff7f, 0xffff}, {0xff80, 0},      {0xff81, 0}};
    struct task_work *work = lure(LURE_IN_WATER);
    int i;

    for (i = 0; i < 7; i++) {
        work->ang.y = yaws[i][0];
        fishing_lure_yaw(big_lure);
        CHECK_INT(work->ang.y, yaws[i][1]);
    }
    for (i = 0; i < 8; i++) {
        work->ang.z = rolls[i][0];
        fishing_lure_roll(big_lure);
        CHECK_INT(work->ang.z, rolls[i][1]);
    }
    /* at the pond, up the line from wherever it lies: the tip at 10, -0.6,
     * 10 lies 30, 50, 40 off */
    stage_act = ICECAP_POND;
    player.pos.x = player.pos.z = 10.0F;
    work->pos.x = -20.0F;
    work->pos.y = -50.6F;
    work->pos.z = -30.0F;
    fishing_lure_roll(big_lure);
    CHECK_NEAR(motions[0].aim.z, 0xe000, 1);
}

TEST(the_lure_turns_toward_its_aim)
{
    struct task_work *work = lure(LURE_IN_WATER);

    motions[0].aim.y = 0x1000;
    work->ang.y = 0x2000;
    fishing_lure_yaw(big_lure);
    CHECK_INT(work->ang.y, 0x1fc0);
    work->ang.y = 0;
    fishing_lure_yaw(big_lure);
    CHECK_INT(work->ang.y, 0x40);
    work->ang.y = 0x107f;
    fishing_lure_yaw(big_lure);
    CHECK_INT(work->ang.y, 0x1000);
    work->ang.y = 0xf81;
    fishing_lure_yaw(big_lure);
    CHECK_INT(work->ang.y, 0x1000);
    work->ang.z = 0x1000;
    motions[0].aim.z = 5;
    fishing_lure_roll(big_lure);
    CHECK_INT(work->ang.z, 0xf80);
    CHECK_INT(motions[0].aim.z, 0);
    work->ang.z = 0xf000;
    fishing_lure_roll(big_lure);
    CHECK_INT(work->ang.z, 0xf080);
    work->ang.z = 0xff90;
    fishing_lure_roll(big_lure);
    CHECK_INT(work->ang.z, 0);
    /* at Ice Cap's pond it points up the line */
    stage_act = ICECAP_POND;
    work->pos.y = -100.6F;
    fishing_lure_roll(big_lure);
    CHECK_NEAR(motions[0].aim.z, 0xe000, 1);
    CHECK_INT(work->ang.z, 0xff80);
    fishing_flags = FISHING_BOTTOM;
    fishing_lure_roll(big_lure);
    CHECK_INT(motions[0].aim.z, 0);
    big_lure = NULL;
    work->ang.z = 0x1000;
    fishing_lure_roll(&tasks[0]);
    CHECK_INT(work->ang.z, 0x1000);
}

TEST(points_of_the_lure_turn_with_it)
{
    struct task_work *work = lure(LURE_FISH);
    NJS_POINT3 pos;

    hook(1.0F);
    caught_work.pos.x = 50.0F;
    caught_work.pos.y = 7.0F;
    caught_work.pos.z = 9.0F;
    fishing_catch_point(&pos);
    CHECK_NEAR(pos.y, 8.5F, 0.001F);
    CHECK_NEAR(pos.z, 9.0F, 0.001F);
    caught_work.pos.y = caught_work.pos.z = 0.0F;
    fishing_hook_point(&pos);
    CHECK_NEAR(pos.x, 100.6F, 0.001F);
    CHECK_NEAR(pos.y, -10.45F, 0.001F);
    fishing_line_end(&pos);
    CHECK_NEAR(pos.x, 99.4F, 0.001F);
    CHECK_NEAR(pos.y, -9.7F, 0.001F);
    fishing_catch_point(&pos);
    CHECK_NEAR(pos.x, 48.0F, 0.001F);
    CHECK_NEAR(pos.y, 1.5F, 0.001F);
    /* turned by its heading, x goes to z */
    work->ang.y = 0x4000;
    fishing_hook_point(&pos);
    CHECK_NEAR(pos.x, 100.0F, 0.001F);
    CHECK_NEAR(pos.z, 0.6F, 0.001F);
    fishing_line_end(&pos);
    CHECK_NEAR(pos.z, -0.6F, 0.001F);
    fishing_catch_point(&pos);
    CHECK_NEAR(pos.z, -2.0F, 0.001F);
    big_lure = NULL;
    pos.x = pos.y = pos.z = 1.0F;
    fishing_hook_point(&pos);
    CHECK_FLOAT(pos.x + pos.y + pos.z, 0.0F);
    pos.x = pos.y = pos.z = 1.0F;
    fishing_line_end(&pos);
    CHECK_FLOAT(pos.x + pos.y + pos.z, 0.0F);
    pos.x = pos.y = pos.z = 1.0F;
    fishing_catch_point(&pos);
    CHECK_FLOAT(pos.x + pos.y + pos.z, 0.0F);
}

/* the camera */

TEST(the_camera_stands_50_behind_big_from_its_target)
{
    lure(LURE_BACK);
    camera_place.target.x = 100.0F;
    camera_place.target.y = 20.0F;
    camera.ang_z = 5;
    fishing_camera_step_point(NULL);
    CHECK_FLOAT(camera.target.x, 100.0F);
    CHECK_FLOAT(camera.pos.x, -50.0F);
    CHECK_FLOAT(camera.pos.y, 20.0F);
    CHECK_INT(camera.ang_z, 0);
}

TEST(the_lures_camera_follows_a_point_by_it)
{
    lure(LURE_IN_WATER);
    camera_place.target.x = 100.0F;
    fishing_lure_camera(big_lure);
    CHECK_FLOAT(camera_place.pos.x, 100.0F);
    /* away from Big it moves toward the point 10 out */
    CHECK(camera_place.target.x > 100.0F);
    works[0].work.pos.y = 0.0F;
    camera_place.target.x = 109.0F;
    camera_place.target.y = 0.0F;
    fishing_lure_camera(big_lure);
    CHECK_NEAR(camera_place.target.x, 110.0F, 0.001F);
    camera_place.target.x = 50.0F;
    fishing_lure_camera(big_lure);
    CHECK_NEAR(camera_place.target.x, 60.0F, 0.001F);
    /* a fish at the lure draws it */
    big_catch = &caught;
    caught_work.pos.x = 100.0F;
    caught_work.pos.y = 30.0F;
    camera_place.target.x = 100.0F;
    camera_place.target.y = 9.0F;
    fishing_lure_camera(big_lure);
    CHECK_NEAR(camera_place.target.y, 10.0F, 0.001F);
    big_lure = NULL;
    camera_place.pos.x = 1.0F;
    fishing_lure_camera(&tasks[0]);
    CHECK_FLOAT(camera_place.pos.x, 1.0F);
}

#define CHECK_POINT(at, to_x, to_y, to_z)                                      \
    do {                                                                       \
        CHECK_NEAR((at).x, (to_x), 2e-3F);                                     \
        CHECK_NEAR((at).y, (to_y), 2e-3F);                                     \
        CHECK_NEAR((at).z, (to_z), 2e-3F);                                     \
    } while (0)

/* the ways here run along 2, 3, 6, which is 7 long, or 3, 4 across */
TEST(each_camera_aims_along_every_axis)
{
    struct task_work *work = lure(LURE_IN_WATER);
    NJS_MATRIX before, after;

    player.pos.x = 10.0F;
    player.pos.y = 5.0F;
    player.pos.z = 20.0F;
    camera_place.target.x = -10.0F;
    camera_place.target.y = -5.0F;
    camera_place.target.z = -40.0F;
    fishing_camera_step_point(NULL);
    CHECK_POINT(camera.target, -10.0F, -5.0F, -40.0F);
    CHECK_POINT(camera.pos, 10.0F + (100.0F / 7.0F), 25.0F + (150.0F / 7.0F),
                20.0F + (300.0F / 7.0F));

    work->pos.x = 16.0F;
    work->pos.z = 28.0F;
    fishing_target_camera(big_lure);
    CHECK_POINT(camera_place.target, 28.0F, camera_place.target.y, 44.0F);
    work->pos.x = 40.0F;
    work->pos.z = 60.0F;
    fishing_target_camera(big_lure);
    CHECK_POINT(camera_place.target, 40.0F, camera_place.target.y, 60.0F);
    fishing_look_at_lure(big_lure);
    CHECK_POINT(camera_place.target, 28.0F, 5.0F, 44.0F);

    player.ang.y = 0x8000;
    njPushMatrix(NULL); /* so that a pop too many shows */
    njTranslate(NULL, 1.0F, 2.0F, 3.0F);
    njGetMatrix(&before);
    fishing_look_at_big(big_lure);
    njGetMatrix(&after);
    CHECK_MEM(&after, &before, sizeof after);
    njPopMatrix(1);
    CHECK_POINT(camera_place.target, 110.0F, 5.0F, 20.0F);
}

TEST(the_lures_camera_goes_along_every_axis)
{
    struct task_work *work = lure(LURE_IN_WATER);
    Float far = sqrtf(6400.0F + 100.0F + 3600.0F) / 10.0F;
    NJS_POINT3 point;

    player.pos.x = 20.0F;
    player.pos.z = -10.0F;
    work->pos.z = 50.0F;
    point.x = 100.0F + (80.0F / far);
    point.y = -10.0F + (10.0F / far);
    point.z = 50.0F + (60.0F / far);
    camera_place.target = point;
    camera_place.target.z += 4.9F;
    fishing_lure_camera(big_lure);
    CHECK_POINT(camera_place.target, point.x, point.y, point.z);
    camera_place.target.x = point.x - 20.0F;
    camera_place.target.y = point.y - 30.0F;
    camera_place.target.z = point.z - 60.0F;
    fishing_lure_camera(big_lure);
    CHECK_POINT(camera_place.target, point.x - 20.0F + (20.0F / 7.0F),
                point.y - 30.0F + (30.0F / 7.0F),
                point.z - 60.0F + (60.0F / 7.0F));
}

TEST(the_waters_camera_moves_along_every_axis)
{
    NJS_POINT3 from = {1.0F, 2.0F, 3.0F}, to = {11.0F, 22.0F, 33.0F};

    lure(LURE_IN_WATER);
    fishing_water = -1000.0F;
    camera_place.pos.x = 10.0F;
    camera_place.pos.y = 20.0F;
    camera_place.pos.z = 30.0F;
    camera_place.target.x = 30.0F;
    camera_place.target.y = 60.0F;
    camera_place.target.z = 70.0F; /* 60 apart */
    camera.pos.x = 40.0F;
    camera.pos.y = 70.0F;
    camera.pos.z = 110.0F; /* 70 from the middle, for 120 */
    fishing_camera_step_lure(NULL);
    CHECK_POINT(camera.target, 20.0F, 40.0F, 50.0F);
    CHECK_POINT(camera.pos, 40.0F + (40.0F / 7.0F), 70.0F + (60.0F / 7.0F),
                110.0F + (120.0F / 7.0F));
    camera.pos.x = 20.0F + (220.0F / 7.0F); /* 110 from it */
    camera.pos.y = 40.0F + (330.0F / 7.0F);
    camera.pos.z = 50.0F + (660.0F / 7.0F);
    fishing_camera_step_lure(NULL);
    CHECK_POINT(camera.pos, 20.0F + (240.0F / 7.0F), 40.0F + (360.0F / 7.0F),
                50.0F + (720.0F / 7.0F));

    fishing_camera_clear(&from, &to);
    CHECK_POINT(wall.asked, 10.0F, 20.0F, 30.0F);
    CHECK_POINT(to, 11.0F, 22.0F, 33.0F);
    wall.hit = TRUE;
    wall.move.x = 4.0F;
    wall.move.y = 5.0F;
    wall.move.z = 6.0F;
    fishing_camera_clear(&from, &to);
    CHECK_POINT(to, 5.0F, 7.0F, 9.0F);

    /* just 5 under the water, no wall stops it */
    memset(&camera_place, 0, sizeof camera_place);
    camera_place.pos.x = 10.0F;
    camera_place.target.x = 20.0F;
    camera.pos.x = 35.0F;
    camera.pos.y = camera.pos.z = 0.0F;
    fishing_water = 5.0F;
    fishing_camera_step_lure(NULL);
    CHECK_NEAR(camera.pos.x, 35.0F, 1e-3F);
}

TEST(looking_at_big_or_the_lure)
{
    lure(LURE_BACK);
    player.pos.y = 3.0F;
    player.ang.y = 0x4000;
    fishing_look_at_big(big_lure);
    CHECK_NEAR(camera_place.target.x, 0.0F, 0.001F);
    CHECK_NEAR(camera_place.target.y, 3.0F, 0.001F);
    CHECK_NEAR(camera_place.target.z, -100.0F, 0.001F);
    fishing_look_at_lure(big_lure);
    CHECK_FLOAT(camera_place.target.x, 30.0F);
    CHECK_FLOAT(camera_place.target.y, 3.0F);
    CHECK_FLOAT(camera_place.target.z, 0.0F);
}

TEST(the_waters_camera_keeps_twice_their_distance)
{
    lure(LURE_IN_WATER);
    camera_place.pos.x = 10.0F;
    camera_place.target.x = 20.0F;
    camera.pos.x = 45.0F;
    fishing_camera_step_lure(NULL);
    CHECK_FLOAT(camera.target.x, 15.0F);
    CHECK_NEAR(camera.pos.x, 35.0F, 0.001F);
    /* 20 a step at most */
    camera.pos.x = 95.0F;
    fishing_camera_step_lure(NULL);
    CHECK_NEAR(camera.pos.x, 75.0F, 0.001F);
    /* never below what it looks at */
    camera.pos.x = 15.0F;
    camera.pos.y = -30.0F;
    fishing_camera_step_lure(NULL);
    CHECK_FLOAT(camera.pos.y, 0.0F);
    /* 5 under the water, it keeps clear of walls */
    fishing_water = 5.1F;
    camera_task.pos.x = 1.0F;
    camera.pos.y = 0.0F;
    camera.pos.x = 35.0F;
    wall.hit = TRUE;
    wall.move.x = 6.0F;
    fishing_camera_step_lure(NULL);
    CHECK_FLOAT(camera.pos.x, 7.0F);
    CHECK_FLOAT(wall.radius, 4.0F);
    fishing_water = 4.9F;
    camera.pos.x = 35.0F;
    fishing_camera_step_lure(NULL);
    CHECK_NEAR(camera.pos.x, 35.0F, 0.001F);
}

/* the hud */

TEST(the_hud_shows_the_score_the_lives_and_the_rings)
{
    lure(LURE_DANGLE);
    fishing_score = 1234;
    life_count = 4;
    ring_total = 7;
    hud_hidden = 0;
    fishing_hud_show(big_lure);
    CHECK_INT(sprite_count, 3);
    CHECK_INT(sprites[0].n, SPRITE_SCORE_LABEL);
    CHECK_FLOAT(sprites[0].sprite.p.x, 48.0F);
    CHECK_INT(sprites[1].n, SPRITE_UNIT);
    CHECK_FLOAT(sprites[1].sprite.p.x, 184.0F);
    CHECK_PTR(sprites[2].sprite.tlist, &fishing_regular_texlist);
    CHECK_FLOAT(sprites[0].pri, -1.8F - 0.02F);
    CHECK_FLOAT(sprites[1].pri, -1.8F - 0.02F);
    CHECK_INT(sprites[2].n, 0);
    CHECK_FLOAT(sprites[2].pri, -2.0F);
    CHECK_INT(number_count, 3);
    CHECK_INT(numbers[0].value, 1234);
    CHECK_INT(numbers[0].max, 99999);
    CHECK_INT(numbers[0].flags, NUMBER_CLAMPED);
    CHECK_INT(numbers[0].place, NUMBER_LEFT | NUMBER_TOP | NUMBER_DEPTH);
    CHECK_INT(numbers[0].unk_02, 0);
    CHECK_INT(numbers[0].color, 0xffc0c0c0);
    CHECK_INT(numbers[1].value, 4);
    CHECK_INT(numbers[1].max, 99);
    CHECK_FLOAT(numbers[1].pos.y, 432.0F);
    CHECK_INT(numbers[1].flags, NUMBER_CLAMPED | NUMBER_ZEROS);
    CHECK_INT(numbers[2].value, 7);
    CHECK_INT(numbers[2].max, 999);
    CHECK_FLOAT(numbers[2].pos.y, 57.0F);
    CHECK_INT(numbers[2].color, 0xffc0c0c0);
    CHECK_INT(untimed, 0);
    CHECK_FLOAT(port_wide_anchor, 0.0F);
}

TEST(the_huds_draw_lays_out_as_its_step)
{
    lure(LURE_DANGLE);
    hud_hidden = 0;
    rings_shown = 0;
    lives_shown = 0;
    fishing_hud_draw(big_lure);
    CHECK_INT(sprite_count, 3);
    CHECK_INT(sprites[0].n, SPRITE_SCORE_LABEL);
    CHECK_FLOAT(sprites[0].pri, -1.8F - 0.02F);
    CHECK_INT(sprites[1].n, SPRITE_UNIT);
    CHECK_FLOAT(sprites[1].pri, -1.8F - 0.02F);
    CHECK_INT(sprites[2].n, 0);
    CHECK_FLOAT(sprites[2].pri, -2.0F);
    /* a ring count shown hides the label and the unit */
    sprite_count = 0;
    rings_shown = 1;
    lives_shown = -1;
    fishing_hud_draw(big_lure);
    CHECK_INT(sprite_count, 0);
    /* a field has its own label. the draw before set lives_shown to 0 */
    sprite_count = 0;
    rings_shown = 0;
    stage_act = STAGE_ACT(26, 0);
    fishing_hud_draw(big_lure);
    CHECK_INT(sprite_count, 2);
    CHECK_INT(sprites[0].n, SPRITE_FIELD_LABEL);
    CHECK_FLOAT(sprites[0].pri, -1.8F - 0.02F);
    CHECK_INT(rings_shown, -1);
    CHECK_INT(lives_shown, -1);
}

TEST(parts_of_the_hud_hide)
{
    lure(LURE_DANGLE);
    ring_total = 7;
    rings_shown = 1;
    lives_shown = -1;
    hud_hidden = 3;
    fishing_hud_show(big_lure);
    CHECK_INT(sprite_count, 0);
    CHECK_INT(number_count, 0);
    CHECK_INT(rings_shown, 3);
    CHECK_INT(lives_shown, 3);
    rings_shown = 0;
    hud_hidden = -1;
    fishing_hud_show(big_lure);
    fishing_hud_draw(big_lure);
    hud_hidden = 0;
    cart = TRUE;
    fishing_hud_show(big_lure);
    fishing_hud_draw(big_lure);
    cart = FALSE;
    frame_step = 1;
    fishing_hud_show(big_lure);
    fishing_hud_draw(big_lure);
    frame_step = 0;
    frame_redrawing = TRUE;
    fishing_hud_draw(big_lure);
    frame_redrawing = FALSE;
    stage_act = STAGE_ACT(STAGE_STATION_SQUARE, 0);
    fishing_hud_show(big_lure);
    CHECK_INT(sprite_count, 0);
    CHECK_INT(number_count, 0);
    CHECK_INT(rings_shown, 0);
}

TEST(a_split_frames_second_picture_gets_the_hud_too)
{
    lure(LURE_DANGLE);
    frame_step = 1;
    frame_later_draws = TRUE;
    lives_shown = rings_shown = 0;
    hud_hidden = 1;
    fishing_ring_blink = 0x3e00;
    fishing_hud_show(big_lure);
    CHECK_INT(sprite_count, 3);
    CHECK_INT(number_count, 3);
    CHECK_INT(numbers[0].flags, NUMBER_CLAMPED | NUMBER_LATER);
    CHECK_INT(numbers[2].flags, NUMBER_CLAMPED | NUMBER_ZEROS | NUMBER_LATER);
    CHECK_INT(numbers[2].color, 0xffc00000);
    /* it changes nothing */
    CHECK_INT(fishing_ring_blink, 0x3e00);
    CHECK_INT(rings_shown, 0);
    CHECK_INT(untimed, 0);
}

TEST(no_rings_pulse_red)
{
    lure(LURE_DANGLE);
    fishing_ring_blink = 0x3c00;
    fishing_draw_score(0);
    CHECK_INT(numbers[2].color, 0xffc00000);
    fishing_ring_blink = 0x7c00;
    fishing_draw_score(0);
    CHECK_INT(numbers[5].color, 0xffc0c0c0);
    CHECK_INT(fishing_ring_blink, 0x8000);
}

TEST(a_field_shows_its_label_and_the_rings)
{
    lure(LURE_DANGLE);
    stage_act = STAGE_ACT(STAGE_STATION_SQUARE, 0);
    lives_shown = -1;
    fishing_hud_draw(big_lure);
    CHECK_INT(sprite_count, 1);
    CHECK_INT(sprites[0].n, SPRITE_FIELD_LABEL);
    CHECK_FLOAT(sprites[0].sprite.p.y, 54.0F);
    CHECK_INT(number_count, 1);
    CHECK_FLOAT(numbers[0].pos.y, 32.0F);
    CHECK_INT(numbers[0].max, 999);
    CHECK_INT(rings_shown, -1);
    CHECK_INT(lives_shown, -1);
    stage_act = 0;
    sprite_count = number_count = 0;
    lives_shown = 0;
    fishing_hud_draw(big_lure);
    CHECK_INT(sprite_count, 3);
    CHECK_INT(number_count, 3);
    CHECK_INT(rings_shown, 0);
}

TEST(the_huds_task_draws_from_its_second_step)
{
    struct task_work *work = lure(HUD_INIT);

    fishing_hud_step(big_lure);
    CHECK_INT(work->mode, HUD_SHOW);
    CHECK(tasks[0].draw == fishing_hud_draw);
    CHECK_INT(sprite_count, 0);
    fishing_hud_step(big_lure);
    CHECK_INT(sprite_count, 3);
}

TEST(the_reel_turns_only_in_the_water)
{
    struct task_work *work = lure(LURE_FLY);
    int mode;

    fishing_reel_ang = 0x1234;
    for (mode = LURE_FLY; mode <= LURE_CATCH; mode++) {
        sprite_count = 0;
        work->mode = mode;
        fishing_draw_reel();
        CHECK_INT(sprite_count, 1);
        CHECK_INT(sprites[0].n, SPRITE_REEL);
        CHECK_INT(sprites[0].sprite.ang,
                  mode >= LURE_LANDED && mode <= LURE_FISH ? 0x1234 : 0);
        CHECK_FLOAT(sprites[0].pri, -1.8F - 0.018F);
        CHECK_INT(sprites[0].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_ANGLE);
    }
    big_lure = NULL;
    fishing_draw_reel();
    CHECK_INT(sprite_count, 1);
}

TEST(the_tensions_bar_grows_and_reddens)
{
    fishing_tension = 0.5F;
    fishing_draw_tension();
    CHECK_INT(sprites[0].n, SPRITE_GAUGE);
    CHECK_INT(fishing_hud_texanims[SPRITE_BAR].v1, 128);
    CHECK_FLOAT(corners[0].y, 368.0F);
    CHECK_FLOAT(corners[2].y, 300.5F);
    CHECK_FLOAT(corners[0].x, 574.0F);
    CHECK_FLOAT(corners[1].x, 606.0F);
    CHECK_INT(colors[0].color, 0xff7fff80);
    CHECK_INT(colors[3].color, 0xff7f0080);
    CHECK_FLOAT(sprites[0].pri, -1.8F - 0.019F);
    CHECK_FLOAT(polygon_pri, -1.8F - 0.02F);
    CHECK_FLOAT(corners[1].y, 368.0F);
    CHECK_FLOAT(corners[2].x, 606.0F);
    CHECK_FLOAT(corners[3].x, 574.0F);
    /* at full tension the bar's top stays where it was */
    fishing_hud_texanims[SPRITE_BAR].v1 = 77;
    fishing_tension = 1.0F;
    fishing_draw_tension();
    CHECK_INT(fishing_hud_texanims[SPRITE_BAR].v1, 77);
    CHECK_FLOAT(corners[3].y, 233.0F);
    CHECK_INT(colors[1].color, 0xffffff00);
    CHECK_INT(colors[2].color, 0xffff0000);
    fishing_tension = 0.0F;
    fishing_draw_tension();
    CHECK_INT(colors[2].color, 0xff0000ff);
    /* at none, it goes to the bottom; below none it stays */
    CHECK_INT(fishing_hud_texanims[SPRITE_BAR].v1, 256);
    fishing_hud_texanims[SPRITE_BAR].v1 = 77;
    fishing_tension = -0.5F;
    fishing_draw_tension();
    CHECK_INT(fishing_hud_texanims[SPRITE_BAR].v1, 77);
}

TEST(the_line_out_stays_within_5_of_the_lure)
{
    NJS_POINT3 from = {0.0F, 0.0F, 0.0F}, to = {50.0F, 0.0F, 0.0F};

    fishing_line_out = 10.0F;
    fishing_measure_line(&from, &to);
    CHECK_FLOAT(fishing_get_distance(), 50.0F);
    CHECK_FLOAT(fishing_line_out, 50.0F);
    CHECK_INT(numbers[0].value, 5);
    CHECK_INT(numbers[0].max, 99);
    CHECK_INT(numbers[0].flags, NUMBER_CLAMPED | NUMBER_ZEROS);
    CHECK_INT(numbers[0].place, NUMBER_LEFT | NUMBER_TOP | NUMBER_DEPTH);
    CHECK_INT(numbers[0].unk_02, 0);
    CHECK_INT(numbers[0].color, 0xffc0c0c0);
    fishing_line_out = 54.0F;
    fishing_measure_line(&from, &to);
    CHECK_FLOAT(fishing_line_out, 54.0F);
    fishing_line_out = 60.0F;
    fishing_measure_line(&from, &to);
    CHECK_FLOAT(fishing_line_out, 55.0F);
}

TEST(the_lure_shows_with_its_line_once_cast)
{
    struct task_work *work = lure(LURE_DANGLE);

    flags_set = 3;
    fishing_lure_show(big_lure);
    CHECK_PTR(tree, &big_lure_2);
    CHECK_NEAR(tree_at[0], 0.3F, 0.0001F);
    CHECK_NEAR(tree_at[12], 100.6F, 0.001F);
    CHECK_NEAR(tree_at[13], -10.3F, 0.001F);
    CHECK_INT(line_draws + polygons, 0);
    work->mode = LURE_FLY;
    fishing_lure_show(big_lure);
    CHECK_NEAR(tree_at[12], 100.0F, 0.001F);
    CHECK_INT(line_draws, 1);
    CHECK_INT(polygons, 1);
    CHECK_INT(number_count, 1);
    /* a later step draws the lure, and its line for a second picture */
    frame_step = 1;
    fishing_lure_show(big_lure);
    CHECK_INT(trees, 3);
    CHECK_INT(line_draws, 1);
    frame_later_draws = TRUE;
    fishing_lure_show(big_lure);
    CHECK_INT(line_draws, 2);
    CHECK_INT(polygons, 1);
    CHECK_INT(untimed, 0);
    /* a snapped line has no lure */
    frame_step = 0;
    fishing_flags = FISHING_SNAPPED;
    fishing_lure_show(big_lure);
    CHECK_INT(trees, 4);
    CHECK_INT(line_draws, 3);
    big_lure = NULL;
    fishing_lure_show(&tasks[0]);
    CHECK_INT(line_draws, 3);
}

TEST(the_paused_lure_draws_as_it_was)
{
    struct task_work *work = lure(LURE_DANGLE);

    fishing_lure_draw(big_lure);
    CHECK_INT(trees, 1);
    CHECK_INT(line_draws, 0);
    CHECK_NEAR(tree_at[12], 100.6F, 0.001F);
    CHECK_INT(_stack_size_, 1);
    work->mode = LURE_FLY;
    fishing_lure_draw(big_lure);
    CHECK_NEAR(tree_at[12], 100.0F, 0.001F);
    CHECK_INT(line_draws, 1);
    CHECK_INT(polygons, 1);
    frame_redrawing = TRUE;
    fishing_lure_draw(big_lure);
    CHECK_INT(line_draws, 2);
    CHECK_INT(polygons, 1);
    fishing_flags = FISHING_SNAPPED;
    fishing_lure_draw(big_lure);
    CHECK_INT(trees, 3);
    big.step = NULL;
    fishing_flags = 0;
    fishing_lure_draw(big_lure);
    fishing_lure_show(big_lure);
#ifdef SA_US
    CHECK_INT(trees, 3);
#else
    CHECK_INT(trees, 5);
#endif
}

/* the banner and the splash */

TEST(a_fight_starts_with_a_banner)
{
    struct task_work *work;
    int i;

    fishing_strain = 1.0F;
    fishing_start_fight();
    CHECK_FLOAT(fishing_strain, 0.0F);
    CHECK_INT(music, MUSIC_FISHING);
    CHECK(tasks[0].step == fishing_banner_step);
    CHECK_INT(made_level, 3);
    work = tasks[0].work;
    fishing_banner_step(&tasks[0]);
    CHECK_FLOAT(work->pos.x, 420.0F);
    CHECK(tasks[0].draw == fishing_banner_draw);
    for (i = 0; i < 26; i++) {
        sprite_count = 0;
        fishing_banner_step(&tasks[0]);
        CHECK_INT(work->mode, BANNER_IN);
        CHECK_INT(sprite_count, i & 1 ? 2 : 0);
    }
    CHECK_FLOAT(sprites[0].sprite.p.x, 320.0F - 4.0F);
    CHECK_INT(sprites[0].n, SPRITE_HIT_LEFT);
    CHECK_FLOAT(sprites[1].sprite.p.x, 332.0F);
    CHECK_INT(sprites[1].n, SPRITE_HIT_RIGHT);
    CHECK_FLOAT(sprites[0].pri, -1.8F - 0.016F);
    CHECK_FLOAT(sprites[1].pri, -1.8F - 0.017F);
    fishing_banner_step(&tasks[0]);
    CHECK_FLOAT(work->pos.x, 0.0F);
    CHECK_INT(work->mode, BANNER_WAIT);
    for (i = 0; i < 60; i++) {
        CHECK_INT(work->mode, BANNER_WAIT);
        sprite_count = 0;
        fishing_banner_step(&tasks[0]);
    }
    CHECK_INT(work->mode, BANNER_OUT);
    for (i = 0; i < 26; i++) {
        sprite_count = 0;
        fishing_banner_step(&tasks[0]);
    }
    CHECK_INT(work->mode, BANNER_OUT);
    sprite_count = 0;
    fishing_banner_step(&tasks[0]);
    CHECK_INT(work->mode, BANNER_DONE);
    CHECK_INT(kills, 0);
    fishing_banner_step(&tasks[0]);
    CHECK_INT(kills, 1);
}

TEST(a_splash_plays_seven_sprites_and_fades)
{
    struct task_work *work = lure(LURE_IN_WATER), *splash;
    struct task *task;
    int i;

    work->ang.y = 5;
    task = fishing_splash_create(big_lure);
    splash = task->work;
    CHECK_INT(made_level, 2);
    CHECK_INT(TASK_TIMER(splash), 5);
    CHECK_FLOAT(splash->pos.x, 100.0F);
    CHECK_INT(splash->ang.y, 5);
    fishing_splash_step(task);
    CHECK(task->draw == fishing_splash_draw);
    fishing_flags = FISHING_SPLASH;
    for (i = 0; i < 35; i++) {
        CHECK_INT(SPLASH_VARS(splash)->frame, i / 5);
        sprite_count = 0;
        fishing_splash_step(task);
        CHECK_INT(sprite_count, 1);
        CHECK_FLOAT(material.a, 1.0F);
    }
    CHECK_INT(SPLASH_VARS(splash)->frame, 7);
    CHECK_FLOAT(sprites[0].sprite.sx, 0.1F);
    CHECK_INT(sprites[0].sprite.ang, 0);
    CHECK_INT(sprites[0].attr,
              NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
    CHECK_NEAR(tree_at[12], 100.0F, 0.001F);
    CHECK_INT(fishing_flags, FISHING_SPLASH);
    fishing_splash_step(task);
    CHECK_INT(splash->mode, SPLASH_FADE);
    CHECK_INT(TASK_TIMER(splash), 10);
    CHECK_INT(fishing_flags, 0);
    for (i = 0; i < 10; i++) {
        sprite_count = 0;
        fishing_splash_step(task);
    }
    CHECK_NEAR(material.a, 0.9F, 0.001F);
    for (i = 0; i < 200 && kills == 0; i++) {
        sprite_count = 0;
        fishing_splash_step(task);
    }
    CHECK_PTR(killed, task);
    CHECK(i >= 90 && i <= 101);
    no_tasks = TRUE;
    CHECK_PTR(fishing_splash_create(big_lure), NULL);
}

TEST(the_banners_ends_are_past_their_marks)
{
    fishing_start_fight();
    fishing_banner_step(&tasks[0]);
    tasks[0].work->pos.x = 16.0F;
    fishing_banner_step(&tasks[0]);
    CHECK_INT(tasks[0].work->mode, BANNER_IN);
    tasks[0].work->mode = BANNER_OUT;
    tasks[0].work->pos.x = 16.0F - 420.0F;
    fishing_banner_step(&tasks[0]);
    CHECK_INT(tasks[0].work->mode, BANNER_OUT);
}

TEST(a_splash_ends_at_no_alpha_and_keeps_the_matrix)
{
    struct task *task;
    NJS_MATRIX before, after;

    lure(LURE_IN_WATER);
    task = fishing_splash_create(big_lure);
    njPushMatrix(NULL);
    njTranslate(NULL, 1.0F, 2.0F, 3.0F);
    njGetMatrix(&before);
    fishing_splash_draw(task);
    njGetMatrix(&after);
    CHECK_MEM(&after, &before, sizeof after);
    task->work->mode = SPLASH_FADE;
    SPLASH_VARS(task->work)->alpha = 0.0F;
    fishing_splash_step(task);
    CHECK_PTR(killed, task);
}

/* the prizes, the score and the save */

TEST(a_task_near_big_is_in_reach)
{
    struct task_work work = {0};

    CHECK_INT(fishing_task_in_reach(&work), FALSE);
    near_tasks[0].work = near_tasks[1].work = near_tasks[2].work = &player;
    near_tasks[0].distance = near_tasks[2].distance = 9000.0F;
    near_tasks[1].distance = 2501.0F;
    CHECK_INT(fishing_task_in_reach(&work), FALSE);
    near_tasks[1].distance = 2500.0F;
    CHECK_INT(fishing_task_in_reach(&work), TRUE);
    PLAYER_VARS(&work)->player = 1;
    CHECK_INT(fishing_task_in_reach(&work), FALSE);
    near_tasks_player1[0].work = &player;
    CHECK_INT(fishing_task_in_reach(&work), TRUE);
}

TEST(prizes_come_by_their_chances)
{
    static const struct {
        Float chance;
        int kind, rings, lives;
    } draws[] = {
        {0.0F, ITEM_5RING, 5, 0},        {0.099F, ITEM_5RING, 5, 0},
        {0.101F, ITEM_10RING, 10, 0},    {0.149F, ITEM_10RING, 10, 0},
        {0.151F, ITEM_RANDOMRING, 1, 0}, {0.179F, ITEM_RANDOMRING, 5, 0},
        {0.181F, ITEM_1UP, 0, 1},        {0.189F, ITEM_1UP, 0, 1},
        {0.191F, PRIZE_NONE, 0, 0},      {0.999F, PRIZE_NONE, 0, 0}};
    int i;

    for (i = 0; i < 10; i++) {
        rings_added = lives_added = 0;
        random_value = (int)(draws[i].chance * 32768.0F);
        CHECK_INT(fishing_give_prize(), draws[i].kind);
        CHECK_INT(rings_added, draws[i].rings);
        CHECK_INT(lives_added, draws[i].lives);
    }
    CHECK_INT(sounds[SE_RING], 6);
    random_value = RAND_MAX;
    rings_added = 0;
    fishing_prize_random_rings();
    CHECK_INT(rings_added, 40);
}

TEST(a_pens_walls_stop_the_lure)
{
    NJS_POINT3 pos = {1470.0F, -28.0F, 99.0F};
    NJS_VECTOR speed = {-45.0F, 0.0F, 0.0F};
    struct angles ang = {0, 0, 0};

    stage_act = ICECAP_POND;
    CHECK_INT(fishing_in_pen(), FALSE);
    CHECK_INT(fishing_pen_sweep(&pos, &speed, &ang, 5.0F), FALSE);
    fishing_cast_pos = pos;
    fishing_cast_pos.x += 69.0F;
    CHECK_INT(fishing_in_pen(), TRUE);
    CHECK_INT(fishing_pen_sweep(&pos, &speed, &ang, 5.0F), TRUE);
    CHECK_FLOAT(speed.x, -35.0F);
    CHECK_INT(ang.z, 0xc000);
    speed.x = 36.0F;
    CHECK_INT(fishing_sweep(&pos, &speed, &ang, 5.0F), TRUE);
    CHECK_FLOAT(speed.x, 35.0F);
    CHECK_INT(ang.z, 0x4000);
    speed.x = 0.0F;
    speed.z = -36.0F;
    CHECK_INT(fishing_pen_sweep(&pos, &speed, &ang, 5.0F), TRUE);
    CHECK_FLOAT(speed.z, -35.0F);
    CHECK_INT(ang.x, 0x4000);
    speed.z = 36.0F;
    CHECK_INT(fishing_pen_sweep(&pos, &speed, &ang, 5.0F), TRUE);
    CHECK_FLOAT(speed.z, 35.0F);
    CHECK_INT(ang.x, 0xc000);
    speed.z = 34.0F;
    CHECK_INT(fishing_pen_sweep(&pos, &speed, &ang, 5.0F), FALSE);
    fishing_cast_pos.x += 2.0F;
    CHECK_INT(fishing_in_pen(), FALSE);
    /* the last pen isn't one a cast goes into */
    fishing_cast_pos = fishing_pens[3];
    CHECK_INT(fishing_in_pen(), FALSE);
    fishing_cast_pos = fishing_pens[2];
    CHECK_INT(fishing_in_pen(), TRUE);
    stage_act = 0;
    CHECK_INT(fishing_in_pen(), FALSE);
    speed.z = 90.0F;
    CHECK_INT(fishing_pen_sweep(&pos, &speed, &ang, 5.0F), FALSE);
}

TEST(a_pens_edges_are_where_they_say)
{
    NJS_POINT3 pos = {1470.0F, -28.0F, 99.0F};
    int i;

    stage_act = ICECAP_POND;
    fishing_cast_pos = fishing_pens[0];
    fishing_cast_pos.x += 70.0F;
    for (i = 0; i < 2; i++) {
        NJS_VECTOR speed = {0.0F, 0.0F, 36.0F};
        struct angles ang = {0, 0, 0};

        /* 70 itself is out */
        CHECK_INT(fishing_in_pen(), i);
        CHECK_INT(fishing_pen_sweep(&pos, &speed, &ang, 5.0F), i);
        fishing_cast_pos = fishing_pens[0];
    }
    pos = fishing_pens[0];
    for (i = 0; i < 8; i++) {
        /* to a wall just, and past it by less than the ball's width */
        Float far = (i & 1 ? 36.0F : 35.0F) * (i & 2 ? -1.0F : 1.0F);
        NJS_VECTOR speed = {0.0F, 0.0F, 0.0F};
        struct angles ang = {0, 0, 0};

        *(i & 4 ? &speed.z : &speed.x) = far;
        CHECK_INT(fishing_pen_sweep(&pos, &speed, &ang, 5.0F), TRUE);
        CHECK_FLOAT(i & 4 ? speed.z : speed.x, i & 2 ? -35.0F : 35.0F);
    }
}

TEST(a_sweeps_contact_is_near_along_each_axis)
{
    int axis;

    lure(LURE_IN_WATER);
    plane(1, 0.0F, 0);
    meets[0] = meets[1] = TRUE;
    for (axis = 0; axis < 3; axis++) {
        NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
        NJS_VECTOR speed = {0.0F, 0.0F, 0.0F};
        struct angles ang = {0, 0, 0};

        memset(hits, 0, sizeof hits);
        hits[0].normal.y = hits[1].normal.y = 1.0F;
        hits[1].ang_x = 9;
        (&pos.x)[axis] = 10.0F;
        (&hits[0].pos.x)[axis] = 11.0F;
        (&hits[1].pos.x)[axis] = 5.0F;
        CHECK_INT(fishing_sweep(&pos, &speed, &ang, 1.0F), TRUE);
        CHECK_FLOAT((&pos.x)[axis], 11.0F);
        CHECK_INT(ang.x, 0);
        CHECK_INT(ang.y, 0);
        CHECK_INT(ang.z, 0);
        /* of two as near, the first */
        (&pos.x)[axis] = 8.0F;
        CHECK_INT(fishing_sweep(&pos, &speed, &ang, 1.0F), TRUE);
        CHECK_FLOAT((&pos.x)[axis], 11.0F);
    }
}

TEST(a_ceilings_slope_about_each_axis)
{
    /* the slope before, the ceiling's normal, and the slope after. a wall
     * keeps the hit's own */
    static const struct {
        int x, z;
        Float normal_x, normal_y;
        int to_x, to_z;
    } slopes[] = {{0, 0, 0.0F, -1.0F, 0, 0x8000},
                  {0x8000, 0, 0.0F, -1.0F, 0x8000, 0},
                  {0, 0x8000, 0.5F, -0.866F, 0, 0x8000 + 5461},
                  {0x8000, 0, 0.5F, -0.866F, 0x8000, -5461},
                  {0, 0, 1.0F, 0.0F, 0x123, 0x456}};
    int i;

    lure(LURE_IN_WATER);
    meets[0] = TRUE;
    for (i = 0; i < 5; i++) {
        NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
        NJS_VECTOR speed = {0.0F, 9.0F, 0.0F};
        struct angles ang = {0, 0, 0};

        ang.x = slopes[i].x;
        ang.z = slopes[i].z;
        hits[0].normal.x = slopes[i].normal_x;
        hits[0].normal.y = slopes[i].normal_y;
        hits[0].ang_x = 0x123;
        hits[0].ang_z = 0x456;
        CHECK_INT(fishing_sweep(&pos, &speed, &ang, 1.0F), TRUE);
        CHECK_INT(ang.x, slopes[i].to_x);
        CHECK_NEAR(ang.z, slopes[i].to_z, i == 2 || i == 3 ? 1 : 0);
    }
}

TEST(a_sweep_takes_the_nearest_contact_but_no_water)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR speed = {9.0F, 0.0F, 0.0F};
    struct angles ang = {0, 7, 0};
    struct task owner = {0};
    struct task_force force = {0};
    int i;

    lure(LURE_IN_WATER);
    for (i = 0; i < 4; i++) {
        plane(i, 0.0F, i == 1 ? WORLD_WATER : 0);
        hits[i].normal.y = 1.0F;
        hits[i].pos.x = 10.0F - i;
        hits[i].speed.x = i;
        hits[i].ang_x = i * 0x100;
    }
    CHECK_INT(fishing_sweep(&pos, &speed, &ang, 1.0F), FALSE);
    CHECK_INT(swept, 3);
    CHECK_FLOAT(speed.x, 9.0F);
    meets[0] = meets[1] = meets[2] = TRUE;
    CHECK_INT(fishing_sweep(&pos, &speed, &ang, 1.0F), TRUE);
    CHECK_FLOAT(pos.x, 8.0F);
    CHECK_FLOAT(speed.x, 2.0F);
    CHECK_INT(ang.x, 0x200);
    CHECK_INT(ang.y, 7);
    /* a moving task's surface moves its contact, and turns it */
    pos.x = 0.0F;
    world_objects[0].owner = &owner;
    owner.force = (void *)&force;
    force.speed.x = -5.0F;
    force.turn.x = 0x11;
    force.turn.y = 0x22;
    force.turn.z = 0x33;
    CHECK_INT(fishing_sweep(&pos, &speed, &ang, 1.0F), TRUE);
    CHECK_FLOAT(pos.x, 5.0F);
    CHECK_INT(ang.x, 0x11);
    CHECK_INT(ang.y, 0x29);
    CHECK_INT(ang.z, 0x33);
    CHECK_INT(fishing_sweep(&pos, &speed, NULL, 1.0F), TRUE);
}

TEST(a_ceilings_slope_is_the_one_nearer_to_the_last)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR speed = {0.0F, 9.0F, 0.0F};
    struct angles ang = {0x8000, 0, 0};

    lure(LURE_IN_WATER);
    hits[0].normal.x = 0.0F;
    hits[0].normal.y = -0.866F;
    hits[0].normal.z = 0.5F;
    meets[0] = TRUE;
    CHECK_INT(fishing_sweep(&pos, &speed, &ang, 1.0F), TRUE);
    CHECK_NEAR(ang.x, 0x8000 - 5461, 1);
    CHECK_NEAR(ang.z, 0, 1);
    ang.x = 0;
    ang.z = 0x8000;
    CHECK_INT(fishing_sweep(&pos, &speed, &ang, 1.0F), TRUE);
    CHECK_NEAR(ang.x, 5461, 1);
    CHECK_NEAR(ang.z, 0x8000, 1);
}

TEST(a_catch_adds_to_the_score)
{
    fishing_score_catch(1000.0F, 3);
    fishing_score_catch(900.0F, 4);
    CHECK_INT(fishing_score, 1900);
    CHECK_INT(biggest_fish, 1000);
    CHECK_INT(biggest_fish_kind, 3);
    fishing_score_catch(1000.0F, 9); /* as heavy, and later */
    CHECK_INT(biggest_fish_kind, 3);
    fishing_score = 99990;
    fishing_score_catch(1.0F, 9);
    CHECK_INT(fishing_score, 99990);
    fishing_score = 99000;
    fishing_score_catch(1001.0F, 5);
    CHECK_INT(fishing_score, 99990);
    CHECK_INT(biggest_fish_kind, 5);
}

TEST(a_catch_shows_its_weight_and_leaves)
{
    struct task_work *work;
    int i;

    stage_act = STAGE_ACT(STAGE_TWINKLE, 0);
    fishing_show_catch(1500, 2);
    work = tasks[0].work;
    CHECK_INT(made_level, 3);
    fishing_catch_step(&tasks[0]);
    CHECK(tasks[0].draw == fishing_catch_draw);
    CHECK_INT(sprite_count, 0);
    fishing_catch_step(&tasks[0]);
    CHECK_INT(sprites[0].n, SPRITE_UNIT);
    CHECK_FLOAT(sprites[0].sprite.p.x, 604.0F);
    CHECK_FLOAT(sprites[0].sprite.p.y, 40.0F);
    CHECK_FLOAT(sprites[0].sprite.sx, 2.0F);
    CHECK_INT(numbers[0].value, 1500);
    CHECK_INT(numbers[0].max, 9999);
    CHECK_FLOAT(numbers[0].pos.x, 460.0F);
    CHECK_FLOAT(numbers[0].pos.y, 24.0F);
    CHECK_FLOAT(port_wide_anchor, 0.0F);
    CHECK_FLOAT(sprites[0].pri, HUD_DEPTH - 0.018F);
    CHECK_FLOAT(sprites[0].anchor, WIDE_RIGHT);
    CHECK_INT(numbers[0].flags, NUMBER_SCALED | NUMBER_CLAMPED);
    CHECK_INT(numbers[0].place, NUMBER_LEFT | NUMBER_TOP | NUMBER_DEPTH);
    CHECK_INT(numbers[0].unk_02, 0);
    CHECK_INT(numbers[0].color, 0xffc0c0c0);
    /* the pivot goes from the right edge to the left as it shrinks */
    work->scl.x = 1.25F;
    fishing_catch_draw(&tasks[0]);
    CHECK_NEAR(sprites[1].anchor, (WIDE_RIGHT * 0.25F) + (WIDE_LEFT * 0.75F),
               1e-4F);
    work->scl.x = 2.0F;
    sprite_count = 1;
    frame_step = 1;
    fishing_catch_draw(&tasks[0]);
    CHECK_INT(sprite_count, 1);
    for (i = 1; i < 60; i++) {
        CHECK_INT(work->mode, CATCH_SHOW);
        fishing_catch_step(&tasks[0]);
    }
    CHECK_INT(work->mode, CATCH_LEAVE);
    for (i = 0; i < 59; i++) {
        fishing_catch_step(&tasks[0]);
    }
    CHECK_INT(kills, 0);
    CHECK_FLOAT(work->pos.x, 604.0F - (59 * 7.0F));
    CHECK_NEAR(work->scl.x, 1.0F + (1.0F / 60.0F), 0.0001F);
    fishing_catch_step(&tasks[0]);
    CHECK_INT(kills, 1);
    CHECK_FLOAT(work->scl.x, 1.0F);
    CHECK_NEAR(work->pos.z, 47.0F, 0.001F);
    CHECK_INT(voice, 0);
    tasks[0].destructor(&tasks[0]);
    CHECK_INT(fishing_score, 1500);
    CHECK_INT(sounds[SE_RING], 1);
    no_tasks = TRUE;
    fishing_show_catch(1500, 2);
}

TEST(a_lost_fish_leaves_on_the_right_unscored)
{
    struct task_work *work;

    fishing_show_catch(1500, CATCH_SNAPPED);
    work = tasks[0].work;
    fishing_catch_step(&tasks[0]);
    CATCH_VARS(work)->steps = 1;
    work->mode = CATCH_LEAVE;
    fishing_catch_step(&tasks[0]);
    CHECK_FLOAT(work->pos.x, 609.0F);
    CHECK_FLOAT(work->scl.x, 2.0F);
    tasks[0].destructor(&tasks[0]);
    CHECK_INT(fishing_score, 0);
    CHECK_INT(sounds[SE_RING], 0);
}

TEST(the_frogs_catch_speaks_and_saves)
{
    static const struct {
        int stage, row;
    } stages[] = {{STAGE_BEACH, 0},
                  {STAGE_TWINKLE, 1},
                  {STAGE_ICECAP, 2},
                  {STAGE_SHELTER, 3}};
    int i;

    save_slot = 1;
    for (i = 0; i < 4; i++) {
        made = 0;
        voice = 0;
        memset(works, 0, sizeof works);
        stage_act = STAGE_ACT(stages[i].stage, 1);
        fishing_reset();
        CHECK_INT(fishing_record_weight, 0);
        fishing_show_catch(200 + i, FISH_FROG);
        fishing_catch_step(&tasks[0]);
        CATCH_VARS(tasks[0].work)->steps = 1;
        tasks[0].work->mode = CATCH_LEAVE;
        sprite_count = number_count = 0;
        fishing_catch_step(&tasks[0]);
        CHECK_INT(voice, i == 1 || i == 2 ? VOICE_FROG : 0);
        tasks[0].destructor(&tasks[0]);
        CHECK_INT(saves[1].fishing_scores[stages[i].row][0], 20);
        CHECK_INT(saves[1].biggest_fish[stages[i].row].weight, 200 + i);
        CHECK_INT(saves[1].biggest_fish[stages[i].row].kind, FISH_FROG);
        CHECK_INT(saves[0].fishing_scores[stages[i].row][0], 0);
        biggest_fish_kind = 5;
        fishing_reset();
        CHECK_INT(biggest_fish_kind, 0);
        CHECK_INT(fishing_score, 0);
        CHECK_INT(biggest_fish, 0);
        CHECK_INT(fishing_record_weight, 200 + i);
    }
}

TEST(the_save_keeps_the_best_three)
{
    struct save *save = &saves[0];
    Sint16 *best = save->fishing_scores[2];

    fishing_save_score(save, 2, 50);
    fishing_save_score(save, 2, 70);
    fishing_save_score(save, 2, 60);
    CHECK_INT(best[0], 70);
    CHECK_INT(best[1], 60);
    CHECK_INT(best[2], 50);
    fishing_save_score(save, 2, 55);
    CHECK_INT(best[2], 55);
    fishing_save_score(save, 2, 55);
    fishing_save_score(save, 2, 70);
    CHECK_INT(best[0], 70);
    CHECK_INT(best[1], 70);
    CHECK_INT(best[2], 60);
    fishing_save_score(save, 1, 50);
    fishing_save_score(save, 1, 60);
    fishing_save_score(save, 1, 70);
    fishing_save_score(save, 1, 80);
    CHECK_INT(save->fishing_scores[1][0], 80);
    CHECK_INT(save->fishing_scores[1][1], 70);
    CHECK_INT(save->fishing_scores[1][2], 60);
    fishing_save_score(save, 1, 75);
    CHECK_INT(save->fishing_scores[1][1], 75);
    CHECK_INT(save->fishing_scores[1][2], 70);
    memset(save->fishing_scores[1], 0, sizeof save->fishing_scores[1]);
    fishing_save_score(save, 2, 10);
    CHECK_INT(best[2], 60);
    CHECK_INT(save->fishing_scores[1][2], 0);
    CHECK_INT(save->fishing_scores[3][0], 0);
    fishing_save_fish(save, 2, 90, 4);
    fishing_save_fish(save, 2, 90, 5);
    CHECK_INT(save->biggest_fish[2].kind, 4);
}
