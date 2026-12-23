/* the track a cart's tests drive on: the cart's task and record, player 0
 * with his record and shape, the pad, a floor and up to four walls, and
 * fakes that log what the cart asks. include it after the game's file */
#ifndef TESTS_GAME_STG03_RIDE_H
#define TESTS_GAME_STG03_RIDE_H

#include <math.h>

#include "system/frame.h"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#define TRACK_WALLS 4
#define PER_DEGREE (65536.0F / 360.0F)

static NJS_MATRIX stack[16];
static struct task hero_task;
static struct task_motion hero_motion;
static struct player hero_state;
static struct collision_work hero_collision;
static struct collision_shape hero_shapes[4];
static int stage_act, character, purse, clock_now;
static Bool editing, far, hidden;
static int allocated, given_back, trees, puffs, sprays, shadows, turned;
static int collides;
static Float shadow_scale, stop_x; /* where player_collide stops him */
static NJS_POINT3 puff_at;

/* the sides polygon_find_sides finds of each wall */
static struct surface wall_sides[TRACK_WALLS][SIDES];
static NJS_OBJECT walls[TRACK_WALLS];

struct near_task near_tasks[NEAR_TASKS + 1];
struct near_task near_tasks_player1[NEAR_TASKS + 1];
struct world_object world_objects[WORLD_OBJECTS];
Sint16 world_count;

/* ---- the angles ---------------------------------------------------------- */

Angle angle_forward_distance(Angle angle, Angle target)
{
    return (Uint16)(target - angle);
}

Angle angle_shortest_distance(Angle angle, Angle target)
{
    int turn = (Sint16)(target - angle);

    return turn < 0 ? -turn : turn;
}

Angle angle_turn_toward(Angle angle, Angle target, Uint32 delta)
{
    return angle_approach(angle, target, (Angle)delta);
}

void vector_aim_x(NJS_VECTOR *vector, Angle *ang_y, Angle *ang_z)
{
    *ang_y = -(Angle)(atan2f(vector->z, vector->x) * ANGLE_PER_RADIAN);
    *ang_z = (Angle)(atan2f(vector->y, hypotf(vector->x, vector->z)) *
                     ANGLE_PER_RADIAN);
}

void vector_aim_z(NJS_VECTOR *vector, Angle *ang_x, Angle *ang_y)
{
    *ang_x = -(Angle)(atan2f(vector->y, vector->z) * ANGLE_PER_RADIAN);
    *ang_y = (Angle)(atan2f(vector->x, hypotf(vector->y, vector->z)) *
                     ANGLE_PER_RADIAN);
}

Bool spheres_overlap(NJS_POINT3 *center1, NJS_POINT3 *center2, Float radius1,
                     Float radius2)
{
    Float x = center1->x - center2->x, y = center1->y - center2->y,
          z = center1->z - center2->z, reach = radius1 + radius2;

    return (x * x) + (y * y) + (z * z) <= reach * reach;
}

/* ---- the world ----------------------------------------------------------- */

void world_list_near(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK(radius > 0.0F);
}

Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    (void)flags;
    CHECK(object >= walls);
    CHECK(object < walls + TRACK_WALLS);
    memcpy(query->sides, wall_sides[object - walls], sizeof query->sides);
    return TRUE;
}

/* wall i has a side at level */
static void put_wall(int i, enum side side, Float level)
{
    wall_sides[i][side].found = TRUE;
    wall_sides[i][side].level = level;
    world_objects[i].object = &walls[i];
    if (world_count <= i) {
        world_count = (Sint16)(i + 1);
    }
}

/* ---- the task, its record and its place ---------------------------------- */

/* the real one runs the destructor and unlinks the task */
void task_destroy(struct task *task)
{
    if (task->destructor != NULL) {
        task->destructor(task);
    }
    task->step = task_destroy;
}

/* heap_alloc's block holds whatever it held */
void *heap_alloc(int size)
{
    static union {
        void *pointer;
        char room[4096];
    } blocks[8];
    void *block = &blocks[allocated % 8];

    CHECK(size <= (int)sizeof blocks[0]);
    allocated++;
    memset(block, 0xcd, sizeof blocks[0]);
    return block;
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    given_back++;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

Bool placement_far_from_camera(struct task *task)
{
    CHECK(task != NULL);
    return far;
}

void placement_kill(struct task *task)
{
    CHECK(task != NULL);
    say("gone;");
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)stage_act;
}

int play_time_get(void)
{
    return clock_now;
}

/* ---- player 0 ------------------------------------------------------------ */

int get_character(void)
{
    return character;
}

struct task *player_get_task(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_task;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    hero.submode = (Sint8)mode;
    say("mode %d;", mode);
}

void player_ride_off(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    hero.submode = 0;
    say("off %g %g %g;", x, y, z);
}

int player_collide(struct task_work *work, struct task_motion *motion,
                   struct player *record)
{
    CHECK_PTR(work, &hero);
    CHECK_PTR(record, &hero_state);
    njAddVector(&work->pos, &motion->speed);
    if (work->pos.x > stop_x) {
        work->pos.x = stop_x;
    }
    collides++;
    return 0;
}

void player_turn_to_stick(struct task_work *work, struct task_motion *motion,
                          struct player *record)
{
    CHECK_PTR(work, &hero);
    CHECK_PTR(motion, &hero_motion);
    CHECK_PTR(record, &hero_state);
    turned++;
}

void player_down(int player)
{
    CHECK_INT(player, 0);
    say("down;");
}

int ring_count(void)
{
    return purse;
}

void ring_lose(Sint8 player)
{
    CHECK_INT(player, 0);
    say("lose rings;");
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(power, 6);
    CHECK_INT(freq, 30);
    CHECK_INT(time, 0);
    say("shake;");
}

void camera_override_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(adjust, CAMERA_ADJUST_TIME);
    say("camera %d;", mode);
}

void camera_restore(void)
{
    say("restore;");
}

/* ---- what it draws and leaves -------------------------------------------- */

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    (void)x;
    (void)y;
    (void)z;
    say("sound %x;", se);
    return 0;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(speed->y, 1.0F);
    CHECK_FLOAT(scale, 1.0F);
    puff_at = *pos;
    puffs++;
}

void snow_create_from(struct dust_params *params)
{
    puff_at = params->pos;
    sprays++;
}

void explosion_create(struct task_work *work, Float scale)
{
    CHECK(work != NULL);
    CHECK_FLOAT(scale, 1.0F);
    say("explode;");
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK_FLOAT(radius, 20.0F);
    return !hidden;
}

Bool draw_in_view_any_step(Float x, Float y, Float z, Float radius)
{
    return draw_in_view(x, y, z, radius);
}

void shadow_draw_at(struct angles *ang, NJS_POINT3 *pos, Float scale)
{
    CHECK(ang != NULL);
    CHECK(pos != NULL);
    shadow_scale = scale;
    shadows++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    trees++;
}

/* an empty track on Twinkle Park's third act, Sonic on foot at 100 along x
 * and the pad at rest */
static void ride_begin(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero_task, 0, sizeof hero_task);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&hero_state, 0, sizeof hero_state);
    memset(&hero_collision, 0, sizeof hero_collision);
    memset(hero_shapes, 0, sizeof hero_shapes);
    memset(wall_sides, 0, sizeof wall_sides);
    memset(near_tasks, 0, sizeof near_tasks);
    memset(near_tasks_player1, 0, sizeof near_tasks_player1);
    memset(&pad_records[0], 0, sizeof pad_records[0]);
    world_count = 0;
    hero_task.work = &hero;
    hero_task.motion = &hero_motion;
    hero_motion.record = &hero_state;
    hero_collision.shapes = hero_shapes;
    hero_collision.count = 1;
    hero_shapes[0].radius = 3.0F;
    hero.collision = &hero_collision;
    hero.submode = 0;
    player_motion[0] = &hero_motion;
    stage_act = STAGE_ACT(STAGE_TWINKLE, 3);
    character = CHARACTER_SONIC;
    purse = clock_now = 0;
    editing = far = hidden = FALSE;
    allocated = given_back = trees = puffs = sprays = shadows = turned = 0;
    collides = 0;
    stop_x = 1e9F;
    frame_step = 0;
}

/* the stick along x as a share of its 32 thousand */
static void push_stick(int x)
{
    pad_records[0].x1 = (Sint16)(x / 256);
}

/* a placed cart at x, y, z whose step is start */
static struct task *place(void (*start)(struct task *task), Float x, Float y,
                          Float z)
{
    struct task *task = task_create(TASK_WORK, 1, start);

    task->extra = &((struct child *)task)->record;
    task->work->pos.x = x;
    task->work->pos.y = y;
    task->work->pos.z = z;
    return task;
}

#endif
