/* the world an enemy's test stands it in: a task with its work and record,
 * a player, a floor, and fakes that note what the enemy draws, plays and
 * registers. include it after the game's files, enemy/enemy.c among them,
 * whose helpers then run as they are.
 *
 * a test may first say how its file asks for things, and each ask is checked:
 * SOUND_RULES     {sound, whether it has an id, priority, volume}, ...
 * TASK_RULES      {step, level}, ...
 * SHAKE_POWERS    the powers it shakes the pad with, each at 15 and for 0 */
#ifndef TESTS_GAME_ENEMY_ENEMIES_H
#define TESTS_GAME_ENEMY_ENEMIES_H

#include "collision/collision.h"
#include "effect/dust.h"
#include "fakes/xmtrx.h"
#include "player/player.h"

#define UNIT (RAND_MAX + 1)
#define FAR_OFF 1.0e6F

static NJS_MATRIX stack[16];
#define DEPTH 4 /* the matrix stack's, as each test starts */

/* the enemy */
static struct task self;
static struct task_work work;
static struct lockon_target *record; /* what heap_calloc gave it */

/* the player, and the camera */
static struct task_work players[2], camera;
static struct task player_task;
static struct player player_zero;

static void place(NJS_POINT3 *point, Float x, Float y, Float z)
{
    point->x = x;
    point->y = y;
    point->z = z;
}

/* the value that a step of plus takes to just sum */
static inline Float just_before(Float sum, Float plus)
{
    volatile Float value = sum - plus, after;
    int i;

    value = nextafterf(nextafterf(value, -FAR_OFF), -FAR_OFF);
    for (i = 0; i < 5; i++) {
        after = value + plus;
        if (after == sum) {
            return value;
        }
        value = nextafterf(value, FAR_OFF);
    }
    CHECK(FALSE);
    return 0.0F;
}

/* memory */
#define RECORDS 16
static struct lockon_target record_blocks[RECORDS];
static int recorded;
static Bool no_memory;

void *heap_calloc(int count, int size)
{
    if (no_memory) {
        return NULL;
    }
    if (count * size == (int)sizeof record_blocks[0]) {
        struct lockon_target *block = &record_blocks[recorded++ % RECORDS];

        memset(block, 0, sizeof *block);
        if (record == NULL) {
            record = block;
        }
        return block;
    }
    return calloc(count, size);
}

static void *freed;
static int frees;

void *heap_alloc(int size)
{
    return no_memory ? NULL : malloc(size);
}

void heap_free(void *mem)
{
    freed = mem;
    frees++;
}

/* tasks it creates */
#define TASKS 64
static struct task tasks[TASKS];
static struct task_work works[TASKS];
static struct task_motion motions[TASKS];
static int made, room, kills, leaves, stops;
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
#ifdef TASK_RULES
    static const struct {
        void (*step)(struct task *of);
        int level;
    } rules[] = {TASK_RULES};
    int i;

    for (i = 0; i < (int)(sizeof rules / sizeof rules[0]); i++) {
        if (rules[i].step == step) {
            CHECK_INT(level, rules[i].level);
        }
    }
#endif
    return task_make(flags, step);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *of),
                               struct task *parent)
{
    struct task *task = task_make(flags, step);

    if (task != NULL) {
        task->parent = parent;
        task->next = parent->child;
        if (parent->child != NULL) {
            parent->child->prev = task;
        }
        parent->child = task;
        if (task->work != NULL && parent->work != NULL) {
            task->work->pos = parent->work->pos;
            task->work->ang = parent->work->ang;
        }
    }
    return task;
}

void task_step_children(struct task *of)
{
    struct task *child, *next;

    for (child = of->child; child != NULL; child = next) {
        next = child->next;
        if (child->step != NULL) {
            child->step(child);
        }
    }
}

static struct task *destroyed;
static int destroys, child_destroys;

void task_destroy(struct task *of)
{
    destroyed = of;
    destroys++;
}

void task_destroy_children(struct task *of)
{
    CHECK_PTR(of, &self);
    child_destroys++;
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

void placement_stop(struct task *of)
{
    CHECK_PTR(of, &self);
    stops++;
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
#define SHAPES 16
static struct collision_work collision, touching;
static struct collision_shape own_shapes[SHAPES], touching_shapes[2];
static struct collision_work others[TASKS];
static struct collision_shape other_shapes[TASKS][4];
static int registers, other_count;
static struct task_work *registered;

/* the enemy's own record is collision, its children's are others */
void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    struct collision_work *to = &collision;
    struct collision_shape *copy = own_shapes;

    CHECK_INT(unused, 1);
    if (of == &self) {
        CHECK(count <= SHAPES);
    } else {
        CHECK(count <= 4 && other_count < TASKS);
        to = &others[other_count];
        copy = other_shapes[other_count++];
    }
    memset(to, 0, sizeof *to);
    memcpy(copy, shapes, sizeof *shapes * count);
    to->shapes = copy;
    to->kind = kind;
    to->count = count;
    to->owner = of;
    of->work->collision = to;
}

void collision_register(struct task_work *of)
{
    registered = of;
    registers++;
}

/* a hit by the player, or by a record of another kind */
static void hit_task_by(struct task_work *of, int kind)
{
    memset(&touching, 0, sizeof touching);
    memset(touching_shapes, 0, sizeof touching_shapes);
    touching.kind = kind;
    touching.shapes = touching_shapes;
    touching.owner = &player_task;
    player_task.work = &players[0];
    of->collision->hit = &touching;
    of->collision->hit_shape = 0;
    of->flags |= COLLISION_DAMAGED;
}

static void hit_by(int kind)
{
    hit_task_by(&work, kind);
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
static Bool on_water;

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
    return on_water;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    if (slope != NULL) {
        memset(slope, 0, sizeof *slope);
    }
    return floor_y;
}

Float ground_nearest(Float x, Float y, Float z, struct angles *slope)
{
    return ground_below(x, y, z, slope);
}

Float shadow_draw_slope(struct task_work *of, Float scale, struct angles *slope)
{
    memset(slope, 0, sizeof *slope);
    shadow_scale = scale;
    shadows++;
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
static Bool in_view, in_view_any;
static NJS_TEXLIST *texture_now;
static Float material[4];

static void (*draw_hook)(void); /* a test's own look at each draw */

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
    if (draw_hook != NULL) {
        draw_hook();
    }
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

/* the last blend drawn, noted by its object and ratio */
static NJS_MOTION_LINK linked;
static Float link_ratio;

void draw_action_link(NJS_ACTION_LINK *link, Float ratio)
{
    linked = *link->motionlink;
    link_ratio = ratio;
    draw_note(link->object, ratio);
}

/* the lines drawn */
static struct {
    NJS_POINT3 from, to;
} lines[64];
static int line_count;

void draw_line_v(NJS_POINT3 *from, NJS_POINT3 *to)
{
    lines[line_count % 64].from = *from;
    lines[line_count++ % 64].to = *to;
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
    draw_in_view(x, y, z, radius);
    return in_view_any;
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

void explosion_create(struct task_work *of, Float scale)
{
    explosion_create_at(of->pos.x, of->pos.y, of->pos.z, scale);
}

static int animal_kind;

void animal_create_random(int unused, Float x, Float y, Float z)
{
    animal_kind = unused;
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
static NJS_POINT3 sound_at;

static void sound_check(int se, int id, int priority, int volume)
{
#ifdef SOUND_RULES
    static const struct {
        int se, has_id, priority, volume;
    } rules[] = {SOUND_RULES};
    int i;

    for (i = 0; i < (int)(sizeof rules / sizeof rules[0]); i++) {
        if (rules[i].se == se) {
            CHECK_INT(id != 0, rules[i].has_id);
            CHECK_INT(priority, rules[i].priority);
            CHECK_INT(volume, rules[i].volume);
        }
    }
#endif
}

static int sound_note(int se, int id, int priority, int volume)
{
    sound_check(se, id, priority, volume);
    sound_last = se;
    sound_id = id;
    sounds++;
    return 0;
}

int sound_play(int se, int id, int priority, int volume)
{
    return sound_note(se, id, priority, volume);
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    sound_at.x = x;
    sound_at.y = y;
    sound_at.z = z;
    return sound_note(se, id, priority, volume);
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(updates, 1);
    sound_at.x = x;
    sound_at.y = y;
    sound_at.z = z;
    return sound_note(se, id, priority, volume);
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

/* flames */
static struct {
    NJS_POINT3 pos;
    NJS_VECTOR speed;
    Float scale;
} flames[DRAWS];
static int flame_count;

void flame_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale)
{
    flames[flame_count % DRAWS].pos = *pos;
    flames[flame_count % DRAWS].speed = *speed;
    flames[flame_count++ % DRAWS].scale = scale;
}

/* puffs of dust */
static struct {
    NJS_POINT3 pos;
    NJS_VECTOR speed;
    Float scale;
} dust[DRAWS];
static int dusts;

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    dust[dusts % DRAWS].pos = *pos;
    dust[dusts % DRAWS].speed = *speed;
    dust[dusts++ % DRAWS].scale = scale;
}

/* the puffs made from params, as given */
static struct dust_params puffs[256];
static const struct dust_params *puff_kinds[256];
static int puff_count;

void dust_create_from(struct dust_params *params)
{
    puff_kinds[puff_count % 256] = params;
    puffs[puff_count++ % 256] = *params;
}

/* where the screen has every point, unless it shows each at its x and y */
static NJS_POINT3 on_screen_at;
static Bool screen_shows_xy;

void njProjectScreen(NJS_MATRIX *matrix, NJS_POINT3 *point, NJS_POINT2 *out)
{
    out->x = screen_shows_xy ? point->x : on_screen_at.x;
    out->y = screen_shows_xy ? point->y : on_screen_at.y;
}

Float port_view_x(Float x)
{
    return x;
}

/* a ball's bounce off a beaten enemy */
static int sped_player, speeds, shakes;
static NJS_VECTOR sped;

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    place(&sped, x, y, z);
    sped_player = player;
    speeds++;
}

void vibration_start(int pad, int power, int freq, int time)
{
#ifdef SHAKE_POWERS
    static const int powers[] = {SHAKE_POWERS};
    int i, known = FALSE;

    for (i = 0; i < (int)(sizeof powers / sizeof powers[0]); i++) {
        known |= powers[i] == power;
    }
    CHECK(known);
    CHECK_INT(pad, 0);
    CHECK_INT(freq, 15);
    CHECK_INT(time, 0);
#endif
    shakes++;
}

/* text */
static int prints;
static struct {
    Int loc;
    const char *text;
} printed[32];

void njPrintC(Int loc, const char *s)
{
    printed[prints % 32].loc = loc;
    printed[prints++ % 32].text = s;
}

static inline void check_print(int at, int column, int row, const char *text)
{
    CHECK_INT(printed[at].loc, NJM_LOCATION(column, row));
    CHECK_STR(printed[at].text, text);
}

/* the notes beside the editor's values, one to a row, from printed[at] on */
static inline void check_notes(int at, const char *const *texts)
{
    int i;

    for (i = 0; i < 6; i++) {
        check_print(at + i, 17, 16 + i, texts[i]);
    }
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
    memset(&player_zero, 0, sizeof player_zero);
    self.work = &work;
    record = NULL;
    camera_work = &camera;
    player_work[0] = &players[0];
    player_work[1] = NULL;
    players[0].pos.x = FAR_OFF;
    sides[SIDE_ABOVE].level = FAR_OFF;
    sides[SIDE_BELOW].level = -FAR_OFF;
    floor_y = 0.0F;
    recorded = other_count = destroys = child_destroys = stops = 0;
    flame_count = line_count = puff_count = 0;
    destroyed = NULL;
    registered = NULL;
    made = kills = leaves = registers = shadows = draws = 0;
    explosions = animals = points = sounds = finds = takes = 0;
    sends = bounces = prints = placing = 0;
    sound_last = sound_id = piece_found = piece_taken = -1;
    room = TASKS;
    leaving = no_memory = on_water = screen_shows_xy = FALSE;
    in_view = in_view_any = TRUE;
    freed = NULL;
    frees = speeds = shakes = dusts = 0;
    place(&on_screen_at, FAR_OFF, 0.0F, 0.0F);
    texture_now = NULL;
    frame_step = 0;
    frame_later_draws = FALSE;
    edit_mode = 0;
    random_count = random_next = 0;
    for (i = 0; i < 8; i++) {
        randoms[i] = 0;
    }
    njInitMatrix(stack, 16, 0);
    /* some to spare, for a pop too many to show */
    for (i = 1; i < DEPTH; i++) {
        njPushMatrix(NULL);
    }
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

#endif
