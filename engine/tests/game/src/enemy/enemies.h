/* the world an enemy's test stands it in: a task with its work and record,
 * a player, a floor, and fakes that note what the enemy draws, plays and
 * registers. include it after the game's files, enemy/enemy.c among them,
 * whose helpers then run as they are */
#ifndef TESTS_GAME_ENEMY_ENEMIES_H
#define TESTS_GAME_ENEMY_ENEMIES_H

#include "collision/collision.h"
#include "fakes/xmtrx.h"
#include "player/player.h"

#define UNIT (RAND_MAX + 1)
#define FAR_OFF 1.0e6F

static NJS_MATRIX stack[16];

/* the enemy */
static struct task self;
static struct task_work work;
static struct lockon_target *record; /* what heap_calloc gave it */

/* the player, and the camera */
static struct task_work players[2], camera;
static struct task player_task;
static struct player player_record;

/* memory */
static struct lockon_target record_block;
static Bool no_memory;

void *heap_calloc(int count, int size)
{
    if (no_memory) {
        return NULL;
    }
    if (count * size == (int)sizeof record_block) {
        memset(&record_block, 0, sizeof record_block);
        record = &record_block;
        return record;
    }
    return calloc(count, size);
}

/* tasks it creates */
#define TASKS 64
static struct task tasks[TASKS];
static struct task_work works[TASKS];
static struct task_motion motions[TASKS];
static int made, room, kills, leaves;
static Bool leaving;
static Float leave_range;

static struct task *task_make(Uint16 flags, void (*step)(struct task *of))
{
    if (made >= room) {
        return NULL;
    }
    memset(&tasks[made], 0, sizeof tasks[0]);
    memset(&works[made], 0, sizeof works[0]);
    memset(&motions[made], 0, sizeof motions[0]);
    tasks[made].work = flags & TASK_WORK ? &works[made] : NULL;
    tasks[made].motion = flags & TASK_MOTION ? &motions[made] : NULL;
    tasks[made].step = step;
    return &tasks[made++];
}

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    return task_make(flags, step);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *of),
                               struct task *parent)
{
    struct task *task = task_make(flags, step);

    if (task != NULL) {
        task->parent = parent;
    }
    return task;
}

void task_kill(struct task *of)
{
    kills++;
}

void placement_kill(struct task *of)
{
    CHECK_PTR(of, &self);
    kills++;
}

Bool placement_try_leave_by(struct task *of, Float range)
{
    leave_range = range;
    leaves++;
    return leaving;
}

Bool placement_try_leave(struct task *of)
{
    return placement_try_leave_by(of, 0.0F);
}

/* collision */
static struct collision_work collision, touching;
static struct collision_shape own_shapes[16], touching_shapes[2];
static int registers;

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(of, &self);
    CHECK(count <= 16);
    memset(&collision, 0, sizeof collision);
    memcpy(own_shapes, shapes, sizeof *shapes * count);
    collision.shapes = own_shapes;
    collision.kind = kind;
    collision.count = count;
    collision.owner = of;
    of->work->collision = &collision;
}

void collision_register(struct task_work *of)
{
    CHECK_PTR(of, &work);
    registers++;
}

/* a hit by the player, or by a record of another kind */
static void hit_by(int kind)
{
    memset(&touching, 0, sizeof touching);
    memset(touching_shapes, 0, sizeof touching_shapes);
    touching.kind = kind;
    touching.shapes = touching_shapes;
    touching.owner = &player_task;
    player_task.work = &players[0];
    collision.hit = &touching;
    collision.hit_shape = 0;
    work.flags |= COLLISION_DAMAGED;
}

/* angles */
Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 turn = (Sint16)(to - from);

    if (turn > step) {
        return from + step;
    }
    return turn < -step ? from - step : to;
}

Angle angle_distance(Angle from, Angle to)
{
    int turn = (Sint16)(to - from);

    return turn < 0 ? -turn : turn;
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

/* the ground: a level floor at floor_y, and what a probe finds */
static Float floor_y;
static struct surface sides[6];
static NJS_POINT3 probed;
static int shadows;
static Float shadow_scale;

static void probe(struct sides_query *query)
{
    probed = query->pos;
    memcpy(query->sides, sides, sizeof sides);
}

Bool ground_find_sides(struct sides_query *query)
{
    probe(query);
    return TRUE;
}

Bool ground_find_sides_water(struct sides_query *query)
{
    probe(query);
    return FALSE;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    if (slope != NULL) {
        memset(slope, 0, sizeof *slope);
    }
    return floor_y;
}

Float shadow_draw(struct task_work *of, Float scale)
{
    shadow_scale = scale;
    shadows++;
    return floor_y;
}

Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    return ((p->x - pl->px) * pl->vx) + ((p->y - pl->py) * pl->vy) +
           ((p->z - pl->pz) * pl->vz);
}

/* what is drawn, of any kind */
#define DRAWS 64
static struct drawn {
    const void *what;
    Float frame;
    NJS_TEXLIST *texlist;
    NJS_POINT3 at;
    NJS_VECTOR x, y, z;
    Float material[4];
} drawn[DRAWS];
static int draws;
static Bool in_view;
static NJS_TEXLIST *texture_now;
static Float material[4];

static void draw_note(const void *what, Float frame)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR axis[3] = {
        {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}};
    struct drawn *to = &drawn[draws++ % DRAWS];

    to->what = what;
    to->frame = frame;
    to->texlist = texture_now;
    memcpy(to->material, material, sizeof material);
    njCalcPoint(NULL, &zero, &to->at);
    njCalcVector(NULL, &axis[0], &to->x);
    njCalcVector(NULL, &axis[1], &to->y);
    njCalcVector(NULL, &axis[2], &to->z);
}

void draw_model(NJS_MODEL *model)
{
    draw_note(model, 0.0F);
}

void draw_tree(NJS_OBJECT *object)
{
    draw_note(object, 0.0F);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    draw_note(action, frame);
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    draw_note(object, 0.0F);
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    material[0] = a;
    material[1] = r;
    material[2] = g;
    material[3] = b;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texture_now = list;
    return 1;
}

static NJS_POINT3 view_asked;
static Float view_radius;

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    view_asked.x = x;
    view_asked.y = y;
    view_asked.z = z;
    view_radius = radius;
    return in_view;
}

Bool draw_in_view_any_step(Float x, Float y, Float z, Float radius)
{
    return draw_in_view(x, y, z, radius);
}

/* the marks an enemy leaves as it goes */
static int explosions, animals, points;
static NJS_POINT3 explosion_at, animal_at;
static Float explosion_scale;

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    explosion_at.x = x;
    explosion_at.y = y;
    explosion_at.z = z;
    explosion_scale = scale;
    explosions++;
}

void animal_create_random(int unused, Float x, Float y, Float z)
{
    animal_at.x = x;
    animal_at.y = y;
    animal_at.z = z;
    animals++;
}

void score_add_bonus(int more)
{
    points += more;
}

/* sounds: a bit of each played, and the last */
static int sounds, sound_last, sound_id;

static int sound_note(int se, int id)
{
    sound_last = se;
    sound_id = id;
    sounds++;
    return 0;
}

int sound_play(int se, int id, int priority, int volume)
{
    return sound_note(se, id);
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_FLOAT(x, work.pos.x);
    CHECK_FLOAT(y, work.pos.y);
    CHECK_FLOAT(z, work.pos.z);
    return sound_note(se, id);
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_FLOAT(x, work.pos.x);
    CHECK_FLOAT(y, work.pos.y);
    CHECK_FLOAT(z, work.pos.z);
    return sound_note(se, id);
}

/* the emerald piece it may hold */
static int piece_found, piece_taken, finds, takes;

Bool knuckles_find_piece(int id, NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &work.pos);
    piece_found = id;
    finds++;
    return TRUE;
}

Bool knuckles_take_piece(int id, NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &work.pos);
    piece_taken = id;
    takes++;
    return TRUE;
}

/* the player's own answers */
static NJS_VECTOR sent, bounced;
static Angle sent_ang[3];
static int sent_steps, sends, bounces;

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 0);
    sent = *speed;
    memcpy(sent_ang, ang, sizeof sent_ang);
    sent_steps = steps;
    sends++;
}

void player_bounce(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    bounced.x = x;
    bounced.y = y;
    bounced.z = z;
    bounces++;
}

/* text */
static int prints;

void njPrintC(Int loc, const char *s)
{
    prints++;
}

static int placing;

Bool placement_editing(struct task *of)
{
    return placing;
}

/* an enemy at the origin on a floor at 0, and a player far off */
static void world_setup(void)
{
    int i;

    memset(&self, 0, sizeof self);
    memset(&work, 0, sizeof work);
    memset(players, 0, sizeof players);
    memset(&camera, 0, sizeof camera);
    memset(sides, 0, sizeof sides);
    memset(material, 0, sizeof material);
    memset(&collision, 0, sizeof collision);
    memset(drawn, 0, sizeof drawn);
    memset(&player_record, 0, sizeof player_record);
    self.work = &work;
    record = NULL;
    camera_work = &camera;
    player_work[0] = &players[0];
    player_work[1] = NULL;
    players[0].pos.x = FAR_OFF;
    sides[SIDE_ABOVE].level = FAR_OFF;
    sides[SIDE_BELOW].level = -FAR_OFF;
    floor_y = 0.0F;
    made = kills = leaves = registers = shadows = draws = 0;
    explosions = animals = points = sounds = finds = takes = 0;
    sends = bounces = prints = placing = 0;
    sound_last = sound_id = piece_found = piece_taken = -1;
    room = TASKS;
    leaving = no_memory = FALSE;
    in_view = TRUE;
    texture_now = NULL;
    frame_step = 0;
    frame_later_draws = FALSE;
    edit_mode = 0;
    random_count = random_next = 0;
    for (i = 0; i < 8; i++) {
        randoms[i] = 0;
    }
    njInitMatrix(stack, 16, 0);
}

static void place(NJS_POINT3 *point, Float x, Float y, Float z)
{
    point->x = x;
    point->y = y;
    point->z = z;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

#endif
