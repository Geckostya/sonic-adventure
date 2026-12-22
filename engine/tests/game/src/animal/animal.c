/* src/animal/animal.c: the small animals. they run on the real task system,
 * over a floor and beside a wall the fakes give, with rand held to a number
 * each test sets */
#include "check.h"

#include "animal/animal.c"

#define SMOKE_OWN_PLAYER
#include "src/smoke/smoke.h"

static int random_value;
static int character;
static Uint16 stage;
static Bool in_view, leaving;
static int bodies, barriers, sparks, flashes, icons, last_icon;
static Bool sparks_grounded;
static int sounds[8], sound_count;
static Bool floor_there, wall_there, water;
static Float floor_level, wall_level, floor_up;
static Float shadow_level;
static Angle last_turn;
static int destroyed;
static int sound_args[3];
static int look_player, look_steps;
static NJS_MATRIX body_matrix, barrier_matrix;
/* where the test sets them, the sides each object gives in turn */
static struct surface given[2][SIDES];
static int given_count, given_next;
static int dusts;
static Angle approach_target, approach_step;
static NJS_POINT3 dust_pos;
static NJS_VECTOR dust_speed;

int rand(void)
{
    return random_value;
}

int player_get_character(Uint8 player)
{
    return player == 0 ? character : -1;
}

struct task *player_get_task(Uint8 player)
{
    return player_tasks[player];
}

struct player *player_get(Uint8 player)
{
    return player_records[player];
}

Uint16 stage_get_stage_act(void)
{
    return stage;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    return in_view;
}

Bool placement_try_leave(struct task *task)
{
    return leaving;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    njGetMatrix(&body_matrix);
    bodies++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &al_barria_object);
    njGetMatrix(&barrier_matrix);
    barriers++;
}

int sound_play(int se, int id, int priority, int volume)
{
    sounds[sound_count++ & 7] = se;
    sound_args[0] = id;
    sound_args[1] = priority;
    sound_args[2] = volume;
    return 0;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    sounds[sound_count++ & 7] = se;
    sound_args[0] = id;
    sound_args[1] = priority;
    sound_args[2] = volume;
    return 0;
}

void player_look_at_task(Uint8 player, struct task *task, int steps)
{
    look_player = player;
    look_steps = steps;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    dusts++;
    dust_pos = *pos;
    dust_speed = *speed;
    CHECK_FLOAT(scale, 0.005F);
}

/* logs the turn asked for, and makes it at once */
Angle angle_approach(Angle ang, Angle target, Angle step)
{
    approach_target = target;
    approach_step = step;
    return target;
}

Float shadow_draw(struct task_work *work, Float scale)
{
    return shadow_level;
}

/* a floor whose level the test sets, below the point or above it, and a wall
 * on the plus x side that faces minus x */
Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    struct surface *side;

    if (given_count > 0) {
        memcpy(query->sides, given[given_next++ % given_count],
               sizeof query->sides);
        return TRUE;
    }
    memset(query->sides, 0, sizeof query->sides);
    if (floor_there) {
        side =
            &query
                 ->sides[floor_level <= query->pos.y ? SIDE_BELOW : SIDE_ABOVE];
        side->found = TRUE;
        side->level = floor_level;
        side->normal.y = floor_up;
    }
    if (wall_there) {
        side = &query->sides[SIDE_PLUS_X];
        side->found = TRUE;
        side->level = wall_level;
        side->normal.x = -1.0F;
    }
    return floor_there || wall_there;
}

static NJS_MOTION motion_30;

static NJS_ACTION *const actions[ANIMAL_KINDS] = {
    &goma_action, &pen_action,  &rako_action, &kuja_action, &tuba_action,
    &oum_action,  &banb_action, &usa_action,  &wara_action, &gori_action,
    &lion_action, &zou_action,  &mogu_action, &koar_action, &suka_action,
};

static void (*const starts[ANIMAL_KINDS])(struct task *task) = {
    animal_start_goma, animal_start_pen,  animal_start_rako, animal_start_kuja,
    animal_start_tuba, animal_start_oum,  animal_start_banb, animal_start_usa,
    animal_start_wara, animal_start_gori, animal_start_lion, animal_start_zou,
    animal_start_mogu, animal_start_koar, animal_start_suka,
};

static void (*const moves[ANIMAL_KINDS])(struct animal *animal,
                                         struct task_work *work) = {
    animal_walk,   animal_chase,  animal_walk, animal_fly,  animal_fly,
    animal_fly,    animal_gallop, animal_hop,  animal_hop,  animal_walk,
    animal_gallop, animal_walk,   animal_walk, animal_walk, animal_chase,
};

static void setup(void)
{
    int i;

    smoke_boot();
    random_value = 0;
    character = CHARACTER_SONIC;
    stage = 0x0100;
    in_view = TRUE;
    leaving = FALSE;
    bodies = barriers = sparks = flashes = icons = sound_count = 0;
    last_icon = -1;
    sparks_grounded = FALSE;
    floor_there = TRUE;
    wall_there = water = FALSE;
    floor_level = 0.0F;
    floor_up = 1.0F;
    shadow_level = -1000.0F;
    last_turn = 0;
    destroyed = 0;
    look_player = look_steps = -1;
    sound_args[0] = sound_args[1] = sound_args[2] = -1;
    memset(given, 0, sizeof given);
    given_count = given_next = dusts = 0;
    frame_step = 0;
    world_count = 1;
    memset(world_objects, 0, sizeof world_objects);
    motion_30.nbFrame = 30;
    for (i = 0; i < ANIMAL_KINDS; i++) {
        actions[i]->motion = &motion_30;
    }
}

void animal_flash_create(NJS_POINT3 *pos, int color)
{
    flashes++;
}

void animal_sparks_create(NJS_POINT3 *pos, int color, int grounded)
{
    sparks++;
    sparks_grounded = grounded != 0;
}

void animal_icon_add(Sint8 kind)
{
    icons++;
    last_icon = kind;
}

static struct task *only_task(void)
{
    struct task *task = task_levels[4];

    CHECK(task != NULL);
    return task;
}

/* an animal of kind made at x, y, z and started, one step in */
static struct task_work *started(int kind, Float x, Float y, Float z)
{
    struct task_work *work = animal_create(x, y, z, starts[kind]);

    CHECK(work != NULL);
    task_step_all();
    CHECK(VARS(work)->animal->kind == kind);
    return work;
}

static void steps(int count)
{
    while (count-- > 0) {
        task_step_all();
    }
}

TEST(create_without_a_start_makes_nothing)
{
    setup();
    CHECK_PTR(animal_create(0.0F, 0.0F, 0.0F, NULL), NULL);
    CHECK_PTR(task_levels[4], NULL);
    CHECK_PTR(animal_create_custom(NULL, NULL), NULL);
}

TEST(the_player_looks_at_a_new_animal)
{
    setup();
    animal_create(0.0F, 0.0F, 0.0F, animal_start_goma);
    CHECK_INT(look_player, 0);
    CHECK_INT(look_steps, 300);
}

/* an animal and its work with no task, out of its barrier in the open */
static struct animal lone;
static struct task_work lone_work;

static void still(struct animal *animal, struct task_work *work)
{
}

static void alone(int kind)
{
    setup();
    memset(&lone, 0, sizeof lone);
    memset(&lone_work, 0, sizeof lone_work);
    lone.kind = kind;
    lone.spec = &animal_specs[kind];
    lone.move = still;
    lone.barrier_scale.x = lone.barrier_scale.y = lone.barrier_scale.z = 1.0F;
    lone_work.mode = 99; /* aims nowhere */
    VARS(&lone_work)->animal = &lone;
    floor_there = FALSE;
}

TEST(what_it_starts_with)
{
    alone(ANIMAL_GOMA);
    memset(&lone, 0x5a, sizeof lone);
    lone_work.pos.x = 7.0F;
    random_value = (RAND_MAX + 1) / 2;
    CHECK_INT(animal_init(&lone, &lone_work, ANIMAL_GOMA), TRUE);
    CHECK_INT(lone.bumps, 0);
    CHECK_FLOAT(lone.frame, 15.0F);
    CHECK_INT(lone.seed, 127);
    CHECK_FLOAT(lone.radius, 10.0F);
    CHECK(lone.target.x != 7.0F); /* only one that stays aims here yet */
    CHECK_INT(FLAGS(&lone_work), ANIMAL_BARRIER);
}

TEST(a_blocked_flag_is_told_by_the_words_size)
{
    setup();
    started(ANIMAL_GOMA, 0.0F, 30.0F, 0.0F);
    leaving = TRUE;
    FLAGS(only_task()->work) = 1500;
    task_step_all();
    CHECK(task_levels[4] != NULL);
    CHECK_INT(FLAGS(only_task()->work), 1500);
    FLAGS(only_task()->work) = 1501;
    task_step_all();
    CHECK(task_levels[4] == NULL || only_task()->step != animal_step);
}

/* the turn toward its speed: a quarter of the shorter way */
static int turned(int from, Float x, Float z)
{
    lone_work.ang.y = from;
    lone.speed.x = x;
    lone.speed.y = 0.0F;
    lone.speed.z = z;
    animal_move(&lone, &lone_work);
    return lone_work.ang.y - from;
}

TEST(it_turns_a_quarter_of_the_shorter_way)
{
    int east = (int)(atan2f(0.5F, 0.0F) * ANGLE_PER_RADIAN);

    alone(ANIMAL_GOMA);
    CHECK(abs(east - 0x4000) <= 1);
    CHECK_INT(turned(east - 0x1001, 0.5F, 0.0F), 0x400);
    CHECK_INT(turned(east - 0x1000, 0.5F, 0.0F), 0x400);
    CHECK_INT(turned(east + 0x1000, 0.5F, 0.0F), -0x400);
    CHECK_INT(turned(east + 0x7000, 0.5F, 0.0F), -0x1c00);
    CHECK_INT(turned(east + 0xb000, 0.5F, 0.0F), 0x1400);
    CHECK_INT(turned(east - 0x1c000, 0.5F, 0.0F), -0x1000);
    CHECK_INT(turned(east - 0x13000, 0.5F, 0.0F), 0xc00);
    CHECK_INT(turned(east - 0x1000, 0.02F, 0.0F), 0); /* too slow to turn */
    CHECK_INT(turned(east - 0x1000, 0.021F, 0.0F), 0x400);
}

TEST(its_speed_moves_it_and_wears_off)
{
    alone(ANIMAL_GOMA);
    lone_work.pos.x = 5.0F;
    lone.speed.x = 1.0F;
    lone.speed.z = -2.0F;
    lone.accel.x = 0.5F;
    animal_move(&lone, &lone_work);
    CHECK_FLOAT(lone.last_pos.x, 5.0F);
    CHECK_FLOAT(lone_work.pos.x, 6.0F);
    CHECK_FLOAT(lone_work.pos.z, -2.0F);
    CHECK_NEAR(lone.speed.x, 1.5F * 0.66413F, 1e-5F);
    CHECK_NEAR(lone.speed.z, -2.0F * 0.66413F, 1e-5F);
    CHECK_FLOAT(lone.accel.x, 0.0F);
}

TEST(only_its_flags_change_how_it_is_hit)
{
    alone(ANIMAL_GOMA);
    lone_work.collision = &smoke_player_collision;
    smoke_player_collision.flags = COLLISION_HIT;
    smoke_player_collision.hit = &smoke_player_collision;
    smoke_player_collision.kind = COLLISION_PLAYER;
    VARS(&lone_work)->age = HIT_AGE;
    animal_take_hit(&lone, &lone_work, NULL);
    CHECK_INT(sparks, 0);
    VARS(&lone_work)->age = HIT_AGE + 1;
    animal_take_hit(&lone, &lone_work, NULL);
    CHECK_INT(sparks, 1);
    CHECK(!sparks_grounded);
    CHECK_INT(sound_args[0] | sound_args[1] | sound_args[2], 0);
}

TEST(a_barrier_gone_wobbles_no_more)
{
    alone(ANIMAL_GOMA);
    lone.barrier_scale.x = 1.4F;
    animal_barrier_step(&lone, &lone_work);
    CHECK_FLOAT(lone.barrier_scale.x, 1.4F);
}

TEST(only_one_staying_in_its_barrier_keeps_its_target)
{
    static const int flags[3] = {0, ANIMAL_STAY, ANIMAL_BARRIER};
    int i;

    alone(ANIMAL_GOMA);
    lone_work.mode = MODE_FOLLOW;
    for (i = 0; i < 3; i++) {
        lone.target.x = 0.0F;
        FLAGS(&lone_work) = flags[i];
        animal_aim(&lone, &lone_work);
        CHECK_FLOAT(lone.target.x, 20.0F);
    }
    lone.target.x = 0.0F;
    FLAGS(&lone_work) = ANIMAL_STAY | ANIMAL_BARRIER;
    animal_aim(&lone, &lone_work);
    CHECK_FLOAT(lone.target.x, 0.0F);
}

/* the target's move at random 0: -4 against a speed above 0, 1 otherwise */
TEST(a_blocked_wanderer_turns_against_its_speed)
{
    static const Float speeds[3] = {-1.0F, 0.0F, 1.0F};
    int x, z;

    alone(ANIMAL_GOMA);
    lone_work.mode = MODE_WANDER;
    for (x = 0; x < 3; x++) {
        for (z = 0; z < 3; z++) {
            lone.target.x = lone.target.z = 100.0F;
            lone.speed.x = speeds[x];
            lone.speed.z = speeds[z];
            FLAGS(&lone_work) = ANIMAL_AIMED | ANIMAL_BLOCKED;
            animal_aim(&lone, &lone_work);
            CHECK_FLOAT(lone.target.x, x == 2 ? 96.0F : 101.0F);
            CHECK_FLOAT(lone.target.z, z == 2 ? 96.0F : 101.0F);
        }
    }
}

/* CHECK where a fleeing animal at dx, dz from the player aims, from itself */
#define CHECK_FLEES(flee, dx, dz, aim_x, aim_z)                                \
    do {                                                                       \
        lone_work.mode = (flee);                                               \
        lone_work.pos.x = player_work[0]->pos.x + (dx);                        \
        lone_work.pos.y = player_work[0]->pos.y;                               \
        lone_work.pos.z = player_work[0]->pos.z + (dz);                        \
        animal_aim(&lone, &lone_work);                                         \
        CHECK_INT(lone_work.mode, (flee)); /* it isn't blocked */              \
        CHECK_NEAR(lone.target.x - lone_work.pos.x, (aim_x), 1e-4F);           \
        CHECK_NEAR(lone.target.y - lone_work.pos.y, 0.0F, 1e-4F);              \
        CHECK_NEAR(lone.target.z - lone_work.pos.z, (aim_z), 1e-4F);           \
    } while (0)

TEST(each_way_to_flee)
{
    alone(ANIMAL_GOMA);
    random_value = RAND_MAX;
    CHECK_FLEES(MODE_FLEE, 0.0F, 10.0F, 0.0F, 8.0F);
    CHECK_FLEES(MODE_FLEE_90, 0.0F, 10.0F, 8.0F, 0.0F);
    CHECK_FLEES(MODE_FLEE_270, 0.0F, 10.0F, -8.0F, 0.0F);
    CHECK_FLEES(MODE_FLEE_90, -10.0F, 0.0F, 0.0F, 8.0F);
    /* from 5 away in, along the world's axes */
    CHECK_FLEES(MODE_FLEE, 0.0F, 5.0F, 8.0F, 0.0F);
    CHECK_FLEES(MODE_FLEE_90, 0.0F, 3.0F, 0.0F, -8.0F);
    CHECK_FLEES(MODE_FLEE_270, 0.0F, 3.0F, 0.0F, 8.0F);
}

static Float turn_sin(int ang)
{
    return sinf(ang * (6.2831853F / 65536.0F));
}

static Float turn_cos(int ang)
{
    return cosf(ang * (6.2831853F / 65536.0F));
}

#define DEGREE (65536.0F / 360.0F)

TEST(a_walker_weaves_round_its_target)
{
    int seed;

    alone(ANIMAL_GOMA); /* turns 5 degrees */
    for (seed = 0; seed < 16; seed++) {
        int orbit = 0x1000 + (seed * 0x1100);
        int next = orbit + (int)(((seed & 1) + (seed & 4) + 5) * DEGREE);
        Float to_x = 3.0F + (10.0F * turn_cos(orbit));
        Float to_z = -4.0F + (10.0F * turn_sin(orbit));
        Float ang = atan2f(to_z, to_x) + (turn_sin(next) * 0.7853982F);

        lone.seed = seed;
        lone.orbit = orbit;
        lone.radius = 10.0F;
        lone.target.x = 53.0F;
        lone.target.z = 56.0F;
        lone_work.pos.x = 50.0F;
        lone_work.pos.z = 60.0F;
        lone.accel.y = 0.0F;
        lone.speed.x = lone.speed.z = 9.0F;
        animal_walk(&lone, &lone_work);
        CHECK_INT(lone.orbit, next);
        CHECK_FLOAT(lone.radius, 10.0F);
        if ((to_x * to_x) + (to_z * to_z) > 25.0F) {
            CHECK_NEAR(lone.speed.x, 0.25F * cosf(ang), 2e-4F);
            CHECK_NEAR(lone.speed.z, 0.25F * sinf(ang), 2e-4F);
        } else {
            CHECK_FLOAT(lone.speed.x, 9.0F);
        }
        CHECK_NEAR(lone.accel.y, GRAVITY, 1e-6F);
    }
    /* just 5 away is there; the step its barrier breaks clears the radius */
    FLAGS(&lone_work) = ANIMAL_BREAKING;
    lone.speed.x = 9.0F;
    lone.target.x = 55.0F;
    lone.target.z = 60.0F;
    animal_walk(&lone, &lone_work);
    CHECK_FLOAT(lone.radius, 0.0F);
    CHECK_FLOAT(lone.speed.x, 9.0F);
    lone.target.x = 55.1F;
    animal_walk(&lone, &lone_work);
    CHECK(lone.speed.x != 9.0F);
}

TEST(a_chaser_circles_its_target)
{
    int seed, reverse;

    alone(ANIMAL_PEN); /* turns 1 degree */
    for (seed = 0; seed < 16; seed++) {
        for (reverse = 0; reverse < 2; reverse++) {
            int step = (int)(((seed & 3) + 1) * DEGREE);
            int orbit = 0x2000 + (seed * 0x1500);
            Float radius;

            lone.seed = seed;
            lone.orbit = orbit;
            FLAGS(&lone_work) = reverse ? ANIMAL_REVERSE : 0;
            lone.target.x = 53.0F;
            lone.target.z = 56.0F;
            lone_work.pos.x = 40.0F;
            lone_work.pos.z = 65.0F;
            lone.accel.x = 1.0F;
            lone.accel.y = 0.0F;
            lone.accel.z = -1.0F;
            animal_chase(&lone, &lone_work);
            orbit += ((seed & 4) != 0) != reverse ? -step : step;
            CHECK_INT(lone.orbit, orbit);
            radius = 18.0F + (5.0F * turn_cos(orbit / 4));
            CHECK_NEAR(lone.radius, radius, 0.01F);
            CHECK_NEAR(lone.accel.x,
                       1.0F + ((13.0F + (radius * turn_cos(orbit))) * 0.01F),
                       2e-4F);
            CHECK_NEAR(lone.accel.y, GRAVITY, 1e-6F);
            CHECK_NEAR(lone.accel.z,
                       -1.0F + ((-9.0F + (radius * turn_sin(orbit))) * 0.01F),
                       2e-4F);
        }
    }
}

/* across just STRIDE_SQUARED squared, with a rise */
static void at_a_stride(NJS_VECTOR *speed)
{
    int i;

    speed->x = 0.5F;
    speed->y = 1.0F;
    speed->z = 0.748F;
    for (i = 0; ACROSS_SQUARED(speed) != STRIDE_SQUARED; i++) {
        CHECK(i < 100000);
        speed->z = nextafterf(speed->z, 1.0F);
    }
}

static void check_strided(void)
{
    CHECK_NEAR(sqrtf(VECTOR_SQUARED(&lone.speed)), STRIDE_SPEED, 1e-5F);
#ifdef SA_US
    CHECK_INT(dusts, 0);
#else
    CHECK_INT(dusts, 1);
    CHECK_FLOAT(dust_pos.y, lone_work.pos.y - 0.2F);
    CHECK_NEAR(dust_speed.x, lone.speed.z * -0.8F, 1e-6F);
    CHECK_NEAR(dust_speed.y, 0.0001F, 1e-7F);
    CHECK_NEAR(dust_speed.z, lone.speed.x * -0.8F, 1e-6F);
#endif
}

TEST(a_galloper_in_the_air_neither_stops_nor_strides)
{
    alone(ANIMAL_LION);
    lone.frame = 14.0F;
    lone.speed.x = 3.0F;
    animal_gallop(&lone, &lone_work);
    CHECK_INT(FLAGS(&lone_work), 0);
    CHECK_FLOAT(lone.speed.x, 3.0F);

    FLAGS(&lone_work) = ANIMAL_GROUND;
    lone.frame = 15.0F; /* the pause's last */
    animal_gallop(&lone, &lone_work);
    CHECK_INT(FLAGS(&lone_work), ANIMAL_GROUND | ANIMAL_STOP);

    FLAGS(&lone_work) = ANIMAL_GROUND;
    lone.frame = 16.0F;
    at_a_stride(&lone.speed);
    animal_gallop(&lone, &lone_work);
    check_strided();
}

TEST(a_hopper_leaps_toward_its_circle)
{
    static const int kinds[2] = {ANIMAL_USA, ANIMAL_WARA};
    static const Float up[2] = {2.25F, 3.6F}, across[2] = {2.8F, 3.6F};
    int i;

    for (i = 0; i < 2; i++) {
        Float to_x, to_z, far;

        alone(kinds[i]);
        lone.frame = 4.0F;
        lone.target.x = 53.0F;
        lone.target.z = 56.0F;
        lone_work.pos.x = 20.0F;
        lone_work.pos.y = 10.0F;
        lone_work.pos.z = 90.0F;
        animal_hop(&lone, &lone_work); /* not in the air */
        CHECK_INT(FLAGS(&lone_work), 0);
        CHECK_FLOAT(lone_work.pos.y, 10.0F);
        CHECK_NEAR(lone.accel.y, GRAVITY, 1e-6F);

        FLAGS(&lone_work) = ANIMAL_GROUND;
        lone.accel.y = 0.0F;
        at_a_stride(&lone.speed);
        lone.speed.y = 5.0F; /* the leap clears it */
        animal_hop(&lone, &lone_work);
        CHECK_NEAR(lone_work.pos.y, 10.01F, 1e-5F);
        to_x = 33.0F + (lone.radius * turn_cos(lone.orbit));
        to_z = -34.0F + (lone.radius * turn_sin(lone.orbit));
        far = sqrtf((to_x * to_x) + (to_z * to_z));
        CHECK_NEAR(lone.accel.x, across[i] * to_x / far, 1e-3F);
        CHECK_NEAR(lone.accel.y, GRAVITY + up[i], 1e-5F);
        CHECK_NEAR(lone.accel.z, across[i] * to_z / far, 1e-3F);
        check_strided();
    }
}

TEST(a_flier_bobs_round_its_target)
{
    int seed, way;

    for (seed = 0; seed < 16; seed++) {
        /* in its barrier, out of it, and fleeing reversed */
        for (way = 0; way < 3; way++) {
            int kind = seed & 1 ? ANIMAL_TUBA : ANIMAL_KUJA;
            int turn = way == 0 ? 1 : seed & 1 ? 3 : 2;
            int step = (int)(((seed & 3) + turn) * DEGREE);
            Float pull = (seed & 1) && way != 0 ? 0.05F : 0.01F;
            int orbit = 0x1000 + (seed * 0x1500);
            Float radius;

            alone(kind);
            lone.seed = seed;
            lone.orbit = orbit;
            FLAGS(&lone_work) = way == 0   ? ANIMAL_BARRIER | ANIMAL_FLEES
                                : way == 1 ? 0
                                           : ANIMAL_REVERSE | ANIMAL_FLEES;
            lone.target.x = 53.0F;
            lone.target.y = 30.0F;
            lone.target.z = 56.0F;
            lone_work.pos.x = 40.0F;
            lone_work.pos.y = 25.0F;
            lone_work.pos.z = 65.0F;
            animal_fly(&lone, &lone_work);
            orbit += ((seed & 8) != 0) != (way == 2) ? -step : step;
            CHECK_INT(lone.orbit, orbit);
            radius = 22.0F + (5.0F * turn_cos(orbit / 4));
            CHECK_NEAR(lone.radius, radius, 0.01F);
            CHECK_NEAR(lone.accel.x,
                       (13.0F + (radius * turn_cos(orbit))) * pull, 1e-3F);
            CHECK_NEAR(lone.accel.y,
                       (13.0F + (4.0F * turn_sin(orbit * 2))) * pull, 1e-3F);
            CHECK_NEAR(lone.accel.z,
                       (-9.0F + (radius * turn_sin(orbit))) * pull, 1e-3F);
            CHECK_FLOAT(lone.target.y, way == 2 ? 30.0F + 0.08F : 30.0F);
        }
    }
}

/* the lone animal, at 10, 50, 20 with speed on both axes, against one wall
 * at level whose normal is out along the axis and up. TRUE where it bumps */
static Bool bumps_wall(enum side side, Float out, Float up, Float level,
                       Float speed)
{
    struct surface *wall = &given[0][side];
    Bool on_x = side == SIDE_MINUS_X || side == SIDE_PLUS_X;

    memset(given, 0, sizeof given);
    given_count = 1;
    wall->found = TRUE;
    wall->level = level;
    wall->normal.y = up;
    *(on_x ? &wall->normal.x : &wall->normal.z) = out;
    random_value = RAND_MAX;
    lone.bumps = 0;
    lone_work.pos.x = 10.0F;
    lone_work.pos.y = 50.0F;
    lone_work.pos.z = 20.0F;
    lone.speed.x = lone.speed.z = speed;
    memset(&lone.accel, 0, sizeof lone.accel);
    lone.barrier_scale.x = 1.0F;
    lone.barrier_scale.y = 1.0F;
    lone.barrier_scale.z = 0.5F;
    animal_collide(&lone, &lone_work);
    CHECK_FLOAT(on_x ? lone.speed.z : lone.speed.x, speed);
    if (lone.bumps != 0) {
        CHECK_INT(lone.bumps, 1);
        CHECK_FLOAT(on_x ? lone.accel.x : lone.accel.z, out);
    } else {
        CHECK_FLOAT(on_x ? lone.speed.x : lone.speed.z, speed);
        CHECK_FLOAT(lone.accel.x, 0.0F);
        CHECK_FLOAT(lone.accel.z, 0.0F);
    }
    return lone.bumps != 0;
}

TEST(each_wall_meets_the_near_edge_of_its_box)
{
    static const enum side sides[4] = {SIDE_MINUS_X, SIDE_PLUS_X, SIDE_MINUS_Z,
                                       SIDE_PLUS_Z};
    int i, barrier;

    alone(ANIMAL_KUJA);
    lone.move = animal_fly;
    for (barrier = 0; barrier < 2; barrier++) {
        FLAGS(&lone_work) = barrier ? ANIMAL_BARRIER : 0;
        for (i = 0; i < 4; i++) {
            Bool on_x = i < 2, minus = !(i & 1);
            Float at = on_x ? 10.0F : 20.0F;
            Float reach = !barrier ? 2.0F : on_x ? 8.0F : 4.0F;
            /* what a speed of 0.5 toward the wall and away moves */
            Float toward = minus ? -0.5F : 0.5F, kept = on_x ? -0.1F : -0.5F;
            /* facing up the axis, the wall stops the box's low edge, and
             * facing down it, the high edge */
            Float low = at - reach + 0.5F, high = at + reach + 0.5F;

            CHECK(bumps_wall(sides[i], 1.0F, 0.0F, low + 0.25F, 0.5F));
            CHECK_NEAR(on_x ? lone.speed.x : lone.speed.z,
                       minus ? 0.5F : 0.5F * kept, 1e-6F);
            CHECK(!bumps_wall(sides[i], 1.0F, 0.0F, low, 0.5F));
            CHECK(bumps_wall(sides[i], -1.0F, 0.0F, high - 0.25F, 0.5F));
            CHECK(!bumps_wall(sides[i], -1.0F, 0.0F, high, 0.5F));
            CHECK(bumps_wall(sides[i], minus ? 1.0F : -1.0F, 0.0F, at, toward));
            CHECK_NEAR(on_x ? lone.speed.x : lone.speed.z, toward * kept,
                       1e-6F);
            CHECK(bumps_wall(sides[i], minus ? 1.0F : -1.0F, 0.0F, at, 0.0F));
            CHECK(!signbit(on_x ? lone.speed.x : lone.speed.z));
            /* a wall that faces neither way is taken for the side it's on */
            if (minus) {
                CHECK(bumps_wall(sides[i], 0.0F, 0.0F, low + 0.25F, 0.5F));
                CHECK(!bumps_wall(sides[i], 0.0F, 0.0F, low, 0.5F));
            } else {
                CHECK(bumps_wall(sides[i], 0.0F, 0.0F, high - 0.25F, 0.5F));
                CHECK(!bumps_wall(sides[i], 0.0F, 0.0F, high, 0.5F));
            }
            /* and one that leans just 25 degrees is no wall */
            CHECK(!bumps_wall(sides[i], minus ? 1.0F : -1.0F, njCos(STEEP), at,
                              0.5F));
        }
    }
}

/* the lone animal at 0, 10, 0, falling 1, over the sides given */
static void drops_on(int objects)
{
    given_count = world_count = objects;
    given_next = 0;
    random_value = RAND_MAX;
    lone_work.pos.x = lone_work.pos.z = 0.0F;
    lone_work.pos.y = 10.0F;
    lone.speed.y = -1.0F;
    lone.bumps = 0;
    animal_collide(&lone, &lone_work);
}

TEST(a_floor_holds_it_from_two_above)
{
    struct surface *below, *above;

    alone(ANIMAL_KUJA);
    lone.move = animal_fly;
    below = &given[0][SIDE_BELOW];
    above = &given[0][SIDE_ABOVE];
    below->found = TRUE;
    below->level = 7.0F; /* it comes to just 2 above */
    below->normal.y = 1.0F;
    drops_on(1);
    CHECK_INT(FLAGS(&lone_work), ANIMAL_FLOOR);
    CHECK_FLOAT(lone_work.pos.y, 10.0F);
    below->level = 7.5F;
    drops_on(1);
    CHECK_INT(FLAGS(&lone_work), ANIMAL_FLOOR | ANIMAL_GROUND);
    CHECK_FLOAT(lone_work.pos.y, 9.5F);
    CHECK_FLOAT(lone.speed.y, 0.0F);
    CHECK_FLOAT(lone.barrier_scale.y, 1.0F); /* it has no barrier */
    below->normal.y = 0.0F; /* no floor faces sideways */
    drops_on(1);
    CHECK_INT(FLAGS(&lone_work), 0);
    below->normal.y = 1.0F;
    below->found = FALSE;
    drops_on(1);
    CHECK_INT(FLAGS(&lone_work), 0);
    above->found = TRUE;
    above->level = 11.0F;
    drops_on(1);
    CHECK_INT(FLAGS(&lone_work), 0);
    above->normal.y = 1.0F;
    drops_on(1);
    CHECK_INT(FLAGS(&lone_work), ANIMAL_FLOOR | ANIMAL_GROUND);
    CHECK_FLOAT(lone_work.pos.y, 13.0F);
}

TEST(a_floor_presses_the_barrier_flat)
{
    alone(ANIMAL_KUJA);
    lone.move = animal_fly;
    FLAGS(&lone_work) = ANIMAL_BARRIER;
    given[0][SIDE_BELOW].found = TRUE;
    given[0][SIDE_BELOW].level = 9.0F;
    given[0][SIDE_BELOW].normal.y = 1.0F;
    drops_on(1);
    CHECK_NEAR(lone.barrier_scale.x, 1.3F, 1e-5F);
    CHECK_NEAR(lone.barrier_scale.y, 0.85F, 1e-5F);
    CHECK_NEAR(lone.barrier_scale.z, 0.85F, 1e-5F);
    /* on the wall too, every axis is pressed as much as widened */
    given[0][SIDE_PLUS_X].found = TRUE;
    given[0][SIDE_PLUS_X].normal.x = -1.0F;
    lone.barrier_scale.x = lone.barrier_scale.y = lone.barrier_scale.z = 1.0F;
    drops_on(1);
    CHECK_NEAR(lone.barrier_scale.x, 1.0F, 1e-5F);
    CHECK_NEAR(lone.barrier_scale.y, 1.0F, 1e-5F);
    CHECK_NEAR(lone.barrier_scale.z, 1.0F, 1e-5F);
}

TEST(the_first_of_two_level_floors_is_the_one_it_stands_on)
{
    alone(ANIMAL_GOMA);
    given[0][SIDE_BELOW].found = given[1][SIDE_BELOW].found = TRUE;
    given[0][SIDE_BELOW].normal.y = 1.0F;
    given[1][SIDE_BELOW].normal.y = 0.5F;
    FLAGS(&lone_work) = ANIMAL_GROUND;
    drops_on(2);
    CHECK_INT(FLAGS(&lone_work), ANIMAL_FLOOR);
    given[1][SIDE_BELOW].level = 1.0F; /* a higher one too steep */
    FLAGS(&lone_work) = ANIMAL_GROUND;
    drops_on(2);
    CHECK(FLAGS(&lone_work) & ANIMAL_BLOCKED);
    /* just 50 degrees is not too steep */
    given[0][SIDE_BELOW].normal.y = njCos(TOO_STEEP);
    FLAGS(&lone_work) = ANIMAL_GROUND;
    drops_on(1);
    CHECK_INT(FLAGS(&lone_work), ANIMAL_FLOOR);
}

TEST(no_bumps_reverse_nothing)
{
    alone(ANIMAL_KUJA);
    lone.move = animal_fly;
    given_count = 1;
    animal_collide(&lone, &lone_work); /* random 0, and 0 bumps */
    CHECK_INT(FLAGS(&lone_work), 0);
}

TEST(the_barrier_springs_toward_the_other_axes)
{
    alone(ANIMAL_GOMA);
    lone.barrier_scale.x = 0.8F;
    lone.barrier_scale.y = 1.0F;
    lone.barrier_scale.z = 1.4F;
    lone.barrier_speed.x = 0.1F;
    wobble_barrier(&lone, &lone_work);
    /* means of 1.2, 1.1 and 0.9 */
    CHECK_NEAR(lone.barrier_speed.x, 0.12F * 0.832065F, 1e-5F);
    CHECK_NEAR(lone.barrier_speed.y, 0.005F * 0.832065F, 1e-5F);
    CHECK_NEAR(lone.barrier_speed.z, -0.025F * 0.832065F, 1e-5F);
    CHECK_NEAR(lone.barrier_scale.x, 0.8F + (0.12F * 0.832065F), 1e-5F);
    CHECK_NEAR(lone.barrier_scale.y, 1.0F + (0.005F * 0.832065F), 1e-5F);
    CHECK_NEAR(lone.barrier_scale.z, 1.4F - (0.025F * 0.832065F), 1e-5F);
}

/* CHECK that two matrices send the axes and the origin alike */
#define CHECK_MATRIX(actual, expected)                                         \
    do {                                                                       \
        int corner;                                                            \
        for (corner = 0; corner < 4; corner++) {                               \
            NJS_POINT3 from = {0.0F, 0.0F, 0.0F}, one, two;                    \
            if (corner < 3) {                                                  \
                (&from.x)[corner] = 1.0F;                                      \
            }                                                                  \
            njCalcPoint((actual), &from, &one);                                \
            njCalcPoint((expected), &from, &two);                              \
            CHECK_NEAR(one.x, two.x, 1e-3F);                                   \
            CHECK_NEAR(one.y, two.y, 1e-3F);                                   \
            CHECK_NEAR(one.z, two.z, 1e-3F);                                   \
        }                                                                      \
    } while (0)

TEST(where_and_how_it_draws)
{
    struct animal_spec spec = {0, 0, 0x1000, 2.0F, 1.0F, NULL};
    NJS_MATRIX expected, before, after;

    alone(ANIMAL_GOMA);
    lone.spec = &spec;
    VARS(&lone_work)->action = &goma_action;
    FLAGS(&lone_work) = ANIMAL_BARRIER;
    lone_work.pos.x = 10.0F;
    lone_work.pos.y = 20.0F;
    lone_work.pos.z = 30.0F;
    lone_work.ang.y = 0x2000;
    lone.orbit = 0x0800;
    lone.barrier_scale.x = 0.8F;
    lone.barrier_scale.y = 1.2F;
    lone.barrier_scale.z = 0.9F;
    njUnitMatrix(NULL);
    njPushMatrix(NULL); /* so that a pop too many shows */
    njTranslate(NULL, 1.0F, 2.0F, 3.0F);
    njGetMatrix(&before);
    animal_draw(&lone, &lone_work);
    njGetMatrix(&after);
    CHECK_MEM(&after, &before, sizeof after);
    CHECK_INT(bodies, 1);
    CHECK_INT(barriers, 1);

    njSetMatrix(&expected, &before);
    njTranslate(&expected, 10.0F, 18.0F, 30.0F);
    njRotateY(&expected, 0x3000);
    njScale(&expected, 2.0F, 2.0F, 2.0F);
    CHECK_MATRIX(&body_matrix, &expected);

    /* a point is turned about x, y and z in turn, then scaled */
    njSetMatrix(&expected, &before);
    njTranslate(&expected, 10.0F, 21.2F, 30.0F);
    njScale(&expected, 0.8F, 1.2F, 0.9F);
    njRotateZ(&expected, 0x3000);
    njRotateY(&expected, 0x3800);
    njRotateX(&expected, 0x0800);
    CHECK_MATRIX(&barrier_matrix, &expected);
    njPopMatrix(1);
}

TEST(only_a_record_of_its_own_is_freed)
{
    static struct {
        Uint8 before[64];
        struct animal_spec spec;
        Uint8 after[64];
    } held, kept;
    struct task_work *work;

    setup();
    work = started(ANIMAL_GOMA, 0.0F, 30.0F, 0.0F);
    memset(&held, 0x5a, sizeof held);
    kept = held;
    VARS(work)->animal->spec = &held.spec;
    animal_destroy(only_task());
    CHECK_MEM(&held, &kept, sizeof held);
}

/* loose and thrown alike, but that a loose one sinks 1 more */
TEST(what_a_garden_step_does)
{
    int thrown;

    for (thrown = 0; thrown < 2; thrown++) {
        struct task_work *work;
        struct task_motion *motion;
        Float sunk = thrown ? 0.0F : 1.0F;

        setup();
        stage = STAGE_ALIFE_SS << 8;
        work = started(ANIMAL_GOMA, 0.0F, 30.0F, 0.0F);
        motion = only_task()->motion;
        work->mode = thrown ? GARDEN_THROWN : GARDEN_LOOSE;
        work->pos.x = 0.0F;
        work->pos.y = 30.0F;
        work->ang.x = work->ang.z = 77;
        motion->speed.x = motion->speed.z = 2.0F;
        motion->speed.y = 1.0F;
        steps(1);
        CHECK_INT(work->mode, thrown ? GARDEN_THROWN : GARDEN_LOOSE);
        CHECK_INT(work->ang.x, 0);
        CHECK_INT(work->ang.z, 0);
        CHECK_FLOAT(work->pos.x, 2.0F);
        CHECK_NEAR(work->pos.y, 30.95F - sunk, 1e-4F);
        CHECK_NEAR(motion->speed.y, 0.95F, 1e-6F);
        CHECK_FLOAT(motion->speed.x, 2.0F);

        /* just on the floor, it doesn't bounce */
        work->pos.y = 30.0F;
        shadow_level = 28.0F - sunk;
        motion->speed.y = 0.05F;
        steps(1);
        CHECK_FLOAT(work->pos.y, 30.0F - sunk);
        CHECK_FLOAT(motion->speed.x, 2.0F);

        /* in it, it's set on it, and slowed; at no speed it doesn't turn */
        work->pos.y = 30.0F;
        shadow_level = 29.0F;
        motion->speed.y = 0.05F;
        steps(1);
        CHECK_FLOAT(work->pos.y, 31.0F);
        CHECK_NEAR(motion->speed.x, 1.4F, 1e-6F);
        CHECK_NEAR(motion->speed.z, 1.4F, 1e-6F);
        CHECK(!signbit(motion->speed.y));
        motion->speed.y = -0.95F;
        steps(1);
        CHECK_NEAR(motion->speed.y, 0.6F, 1e-6F);
        task_destroy_all();
    }
}

TEST(a_garden_animates_it_too)
{
    struct task_work *work;
    struct animal *animal;

    setup();
    stage = STAGE_ALIFE_SS << 8;
    work = started(ANIMAL_TUBA, 0.0F, 30.0F, 0.0F); /* a frame a step */
    animal = VARS(work)->animal;
    animal->frame = 28.0F;
    steps(1);
    CHECK_FLOAT(animal->frame, 29.0F);
    steps(1);
    CHECK_FLOAT(animal->frame, 30.0F);
    steps(1);
    CHECK_FLOAT(animal->frame, 1.0F);
}

TEST(held_it_comes_to_just_the_players_way)
{
    alone(ANIMAL_GOMA);
    lone_work.flags = CARRY_HELD;
    player_work[0]->ang.y = 0x1000;
    animal_garden_held(&lone, &lone_work);
    CHECK_INT(approach_target, 0x3000);
    CHECK_INT(approach_step, 0x800);
    CHECK_INT(lone_work.ang.y, 0x3000);
}

TEST(a_custom_animals_own_record)
{
    struct animal_model model = {{0.0F, 0.0F, 0.0F}, 0.5F, NULL, NULL};
    struct task_work *work;
    const struct animal_spec *spec;

    setup();
    random_value = RAND_MAX;
    work = animal_create_custom(&model, NULL);
    spec = VARS(work)->animal->spec;
    CHECK_INT(spec->color, 7);
    CHECK_INT(spec->turn, 1);
    CHECK_INT(spec->ang, 0);
    CHECK_FLOAT(spec->scale, 1.0F);
}

/* the found store tells whether the collision changed any axis's scale */
TEST(a_squash_is_known_from_any_axis)
{
    struct collision_work collision = {0};
    struct task task = {0};
    int i, tall_alone = 0, wide_alone = 0;

    alone(ANIMAL_KUJA);
    lone.move = still;
    lone_work.collision = &collision;
    given_count = 1;
    given[0][SIDE_BELOW].normal.y = 1.0F;
    given[0][SIDE_BELOW].level = 1000.0F;
    given[0][SIDE_PLUS_X].normal.x = -1.0F;
    given[0][SIDE_PLUS_X].level = -1000.0F;
    for (i = 0; i < 400; i++) {
        /* alike on every axis, it doesn't wobble. pressed by a floor and a
         * wall, each axis changes only as its sums round */
        Float scale = 0.6F + (i / 4 * 0.007F);
        const struct found_animal *found;
        Bool wide, tall;

        given[0][SIDE_BELOW].found = i & 1;
        given[0][SIDE_PLUS_X].found = (i & 2) != 0;
        play_time = i + 1;
        lone.barrier_scale.x = lone.barrier_scale.y = lone.barrier_scale.z =
            scale;
        memset(&lone.barrier_speed, 0, sizeof lone.barrier_speed);
        lone_work.pos.x = lone_work.pos.y = 0.0F;
        lone_work.ang.y = i * 80;
        lone.orbit = i * 50;
        FLAGS(&lone_work) = ANIMAL_BARRIER | ANIMAL_KEEP_BARRIER;
        VARS(&lone_work)->age = 0;
        VARS(&lone_work)->action = NULL;
        animal_update(&lone, &lone_work, &task);
        found = animal_found(&task);
        CHECK(found != NULL);
        wide = lone.barrier_scale.x != scale || lone.barrier_scale.z != scale;
        tall = lone.barrier_scale.y != scale;
        CHECK_INT(found->squashed != 0, wide || tall);
        CHECK_INT(found->ang, i * 80);
        CHECK_INT(found->orbit, i * 50);
        CHECK_FLOAT(found->shown_scale.x, lone.barrier_scale.x);
        wide_alone += wide && !tall;
        tall_alone += tall && !wide;
    }
    CHECK(wide_alone > 0);
    CHECK(tall_alone > 0);
}

TEST(create_places_and_turns_the_animal)
{
    struct task_work *work;

    setup();
    random_value = 0x1234;
    work = animal_create(1.0F, 2.0F, 3.0F, animal_start_goma);
    CHECK_FLOAT(work->pos.x, 1.0F);
    CHECK_FLOAT(work->pos.y, 2.0F);
    CHECK_FLOAT(work->pos.z, 3.0F);
    CHECK_INT(work->ang.y, 0x2468);
    CHECK_INT(FLAGS(work), 0);
    work = animal_create_staying(0.0F, 0.0F, 0.0F, animal_start_goma);
    CHECK_INT(FLAGS(work), ANIMAL_STAY | ANIMAL_KEEP_BARRIER);
}

TEST(each_kind_starts_with_its_move_action_and_spec)
{
    int kind;

    for (kind = 0; kind < ANIMAL_KINDS; kind++) {
        struct task_work *work;
        struct animal *animal;

        setup();
        work = started(kind, 0.0F, 30.0F, 0.0F);
        animal = VARS(work)->animal;
        CHECK_PTR(VARS(work)->action, actions[kind]);
        CHECK_PTR(animal->spec, &animal_specs[kind]);
        CHECK(animal->move == moves[kind]);
        CHECK(FLAGS(work) & ANIMAL_BARRIER);
        CHECK_PTR(only_task()->step, animal_step);
        CHECK_INT(work->collision->count, 2);
        CHECK_INT(work->collision->kind, COLLISION_PICKUP);
        task_destroy_all();
    }
}

TEST(no_player_destroys_the_animal)
{
    setup();
    CHECK(animal_create(0.0F, 0.0F, 0.0F, animal_start_goma) != NULL);
    player_work[0] = NULL;
    steps(2);
    CHECK_PTR(task_levels[4], NULL);
}

TEST(e102_makes_it_flee_once_out_of_the_barrier)
{
    struct task_work *work;

    setup();
    character = CHARACTER_E102;
    work = started(ANIMAL_GOMA, 0.0F, 30.0F, 0.0F);
    CHECK(FLAGS(work) & ANIMAL_FLEES);
    VARS(work)->age = BARRIER_AGE - 2;
    steps(1);
    CHECK_INT(work->mode, MODE_FOLLOW);
    CHECK(FLAGS(work) & ANIMAL_BARRIER);
    steps(1);
    CHECK(!(FLAGS(work) & ANIMAL_BARRIER));
    CHECK(FLAGS(work) & ANIMAL_BREAKING);
    CHECK_INT(flashes, 1);
    steps(1);
    CHECK_INT(work->mode, MODE_FLEE);
    CHECK(!(FLAGS(work) & ANIMAL_BREAKING));
    steps(600);
    CHECK_INT(work->mode, MODE_FLEE);
}

TEST(a_follower_wanders_past_its_age)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_PEN, 0.0F, 30.0F, 0.0F);
    VARS(work)->age = WANDER_AGE - 1;
    steps(1);
    CHECK_INT(work->mode, MODE_FOLLOW);
    steps(1);
    CHECK_INT(work->mode, MODE_WANDER);
    CHECK(FLAGS(work) & ANIMAL_AIMED);
}

TEST(the_age_stops_at_its_most)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_PEN, 0.0F, 30.0F, 0.0F);
    VARS(work)->age = AGE_MAX - 1;
    steps(1);
    CHECK_INT(VARS(work)->age, AGE_MAX);
    steps(3);
    CHECK_INT(VARS(work)->age, AGE_MAX);
}

TEST(it_sounds_once_as_it_appears)
{
    struct task_work *work;

    setup();
    /* the start is a step of its own, which doesn't age the animal */
    work = started(ANIMAL_PEN, 0.0F, 30.0F, 0.0F);
    CHECK_INT(VARS(work)->age, 0);
    steps(APPEAR_AGE - 1);
    CHECK_INT(sound_count, 0);
    steps(1);
    CHECK_INT(sound_count, 1);
    CHECK_INT(sounds[0], SE_APPEAR);
    CHECK_INT(sound_args[0] | sound_args[1] | sound_args[2], 0);
    steps(20);
    CHECK_INT(sound_count, 1);
}

TEST(the_motion_wraps_at_its_length)
{
    struct task_work *work;
    struct animal *animal;

    setup();
    work = started(ANIMAL_TUBA, 0.0F, 30.0F, 0.0F); /* a frame a step */
    animal = VARS(work)->animal;
    animal->frame = 29.0F;
    steps(1);
    CHECK_FLOAT(animal->frame, 30.0F); /* only past the length wraps */
    steps(1);
    CHECK_FLOAT(animal->frame, 1.0F);
}

TEST(a_players_hit_frees_it_past_its_first_age)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_WARA, 0.0F, 30.0F, 0.0F);
    smoke_hits = TRUE;
    /* the hit of a step's register is read the step after */
    VARS(work)->age = HIT_AGE - 1;
    steps(1);
    CHECK_INT(icons, 0);
    steps(1);
    CHECK_INT(icons, 1);
    CHECK_INT(last_icon, ANIMAL_WARA);
    CHECK_INT(sparks, 1);
    CHECK_INT(flashes, 1); /* it was in its barrier */
    CHECK_INT(sounds[sound_count - 1], SE_FREED);
    CHECK(FLAGS(work) & ANIMAL_GONE);
    steps(2);
    CHECK_PTR(task_levels[4], NULL);
}

TEST(freed_out_of_its_barrier_it_does_not_flash)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_WARA, 0.0F, 30.0F, 0.0F);
    FLAGS(work) &= ~ANIMAL_BARRIER;
    FLAGS(work) |= ANIMAL_GROUND;
    VARS(work)->age = HIT_AGE + 5;
    work->collision->flags |= COLLISION_HIT;
    work->collision->hit = &smoke_player_collision;
    animal_take_hit(VARS(work)->animal, work, only_task());
    CHECK_INT(flashes, 0);
    CHECK_INT(sparks, 1);
    CHECK(sparks_grounded);
}

TEST(a_custom_animal_leaves_no_icon)
{
    static NJS_TEXLIST texlist;
    struct animal_model model = {{1.0F, 2.0F, 3.0F}, 0.5F, NULL, &texlist};
    struct task_work *work;

    setup();
    work = animal_create_custom(&model, NULL);
    CHECK(work != NULL);
    CHECK_FLOAT(work->pos.z, 3.0F);
    CHECK_INT(FLAGS(work), ANIMAL_STAY | ANIMAL_OWN_SPEC | ANIMAL_KEEP_BARRIER);
    steps(1);
    CHECK_INT(VARS(work)->animal->kind, ANIMAL_CUSTOM);
    CHECK(VARS(work)->animal->move == animal_fly);
    CHECK_FLOAT(VARS(work)->animal->spec->speed, 0.5F);
    CHECK_PTR(VARS(work)->animal->spec->texlist, &texlist);
    VARS(work)->age = HIT_AGE;
    smoke_hits = TRUE;
    steps(2);
    CHECK_INT(sparks, 1);
    CHECK_INT(icons, 0);
}

static void count_destroyed(struct task *task)
{
    destroyed++;
}

TEST(a_custom_animal_calls_its_destructor)
{
    struct animal_model model = {{0.0F, 0.0F, 0.0F}, 1.0F, NULL, NULL};

    setup();
    CHECK(animal_create_custom(&model, count_destroyed) != NULL);
    steps(3);
    task_destroy_all();
    CHECK_INT(destroyed, 1);
}

TEST(another_hit_squashes_the_barrier)
{
    static struct collision_work enemy;
    struct task_work *work;
    struct animal *animal;

    setup();
    enemy.kind = COLLISION_ENEMY;
    work = started(ANIMAL_WARA, 0.0F, 30.0F, 0.0F);
    animal = VARS(work)->animal;
    VARS(work)->age = HIT_AGE + 1;
    work->collision->flags = COLLISION_HIT | COLLISION_HIT_SIDE;
    work->collision->hit = &enemy;
    animal->barrier_scale.x = animal->barrier_scale.y =
        animal->barrier_scale.z = 1.0F;
    animal_take_hit(animal, work, only_task());
    CHECK_NEAR(animal->barrier_scale.x, 0.7F, 0.0001F);
    CHECK_NEAR(animal->barrier_scale.y, 1.15F, 0.0001F);
    CHECK_NEAR(animal->barrier_scale.z, 1.15F, 0.0001F);
    work->collision->flags = COLLISION_HIT;
    animal->barrier_scale.x = animal->barrier_scale.y =
        animal->barrier_scale.z = 1.0F;
    animal_take_hit(animal, work, only_task());
    CHECK_NEAR(animal->barrier_scale.x, 1.3F, 0.0001F);
    CHECK_NEAR(animal->barrier_scale.y, 0.85F, 0.0001F);
    CHECK_NEAR(animal->barrier_scale.z, 0.85F, 0.0001F);
    CHECK_INT(icons, 0);
    CHECK(!(FLAGS(work) & ANIMAL_GONE));
}

TEST(squash_by_axes)
{
    NJS_VECTOR scale = {1.0F, 1.0F, 1.0F};

    squash_barrier(&scale, 0);
    CHECK_FLOAT(scale.x, 1.0F);
    CHECK_FLOAT(scale.y, 1.0F);
    CHECK_FLOAT(scale.z, 1.0F);
    squash_barrier(&scale, PRESS_X | PRESS_Z);
    CHECK_NEAR(scale.x, 0.85F, 0.0001F);
    CHECK_NEAR(scale.y, 1.3F, 0.0001F);
    CHECK_NEAR(scale.z, 0.85F, 0.0001F);
    scale.x = scale.y = scale.z = 1.0F;
    squash_barrier(&scale, PRESS_X | PRESS_Y | PRESS_Z);
    CHECK_NEAR(scale.x, 1.0F, 0.0001F);
    CHECK_NEAR(scale.y, 1.0F, 0.0001F);
    CHECK_NEAR(scale.z, 1.0F, 0.0001F);
}

TEST(the_wobble_settles_and_stays_in_bounds)
{
    struct animal animal = {0};
    struct task_work work = {0};
    int i;

    animal.barrier_scale.x = 9.0F;
    animal.barrier_scale.y = -9.0F;
    animal.barrier_scale.z = 1.0F;
    wobble_barrier(&animal, &work);
    CHECK_FLOAT(animal.barrier_scale.x, BARRIER_MOST);
    CHECK_FLOAT(animal.barrier_scale.y, BARRIER_LEAST);
    for (i = 0; i < 1000; i++) {
        wobble_barrier(&animal, &work);
        CHECK(animal.barrier_scale.x >= BARRIER_LEAST &&
              animal.barrier_scale.x <= BARRIER_MOST);
        CHECK(animal.barrier_scale.y >= BARRIER_LEAST &&
              animal.barrier_scale.y <= BARRIER_MOST);
        CHECK(animal.barrier_scale.z >= BARRIER_LEAST &&
              animal.barrier_scale.z <= BARRIER_MOST);
    }
    CHECK_NEAR(animal.barrier_scale.x, animal.barrier_scale.y, 0.001F);
    CHECK_NEAR(animal.barrier_scale.y, animal.barrier_scale.z, 0.001F);
}

TEST(a_kept_barrier_never_breaks)
{
    struct task_work *work;

    setup();
    work = animal_create_staying(0.0F, 30.0F, 0.0F, animal_start_goma);
    steps(BARRIER_AGE + 20);
    CHECK(FLAGS(work) & ANIMAL_BARRIER);
    CHECK_INT(flashes, 0);
    /* it circles where it was made */
    CHECK_FLOAT(VARS(work)->animal->target.y, 30.0F);
    CHECK_FLOAT(VARS(work)->animal->target.x, 0.0F);
}

TEST(it_moves_on_a_frames_first_step_alone)
{
    struct task_work *work;
    NJS_POINT3 pos;

    setup();
    work = started(ANIMAL_KUJA, 0.0F, 30.0F, 0.0F);
    steps(3);
    pos = work->pos;
    frame_step = 1;
    steps(1);
    CHECK_FLOAT(work->pos.x, pos.x);
    CHECK_FLOAT(work->pos.y, pos.y);
    CHECK_FLOAT(work->pos.z, pos.z);
    frame_step = 0;
    steps(1);
    CHECK(work->pos.x != pos.x || work->pos.y != pos.y);
}

TEST(a_walker_falls_to_the_floor_and_stands)
{
    struct task_work *work;
    int i;

    setup();
    work = started(ANIMAL_GOMA, 0.0F, 12.0F, 0.0F);
    FLAGS(work) &= ~ANIMAL_BARRIER;
    for (i = 0; i < 200 && !(FLAGS(work) & ANIMAL_GROUND); i++) {
        steps(1);
        CHECK(work->pos.y >= STAND_HEIGHT - 1.0F);
    }
    CHECK(FLAGS(work) & ANIMAL_GROUND);
    CHECK(FLAGS(work) & ANIMAL_FLOOR);
}

TEST(a_floor_just_above_lifts_it)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_GOMA, 0.0F, 5.0F, 0.0F);
    FLAGS(work) &= ~ANIMAL_BARRIER;
    floor_level = 6.0F;
    animal_collide(VARS(work)->animal, work);
    CHECK_FLOAT(work->pos.y, 6.0F + STAND_HEIGHT);
    CHECK(FLAGS(work) & ANIMAL_GROUND);
    /* one STAND_HEIGHT above or more is a ceiling */
    work->pos.y = 4.0F;
    animal_collide(VARS(work)->animal, work);
    CHECK_FLOAT(work->pos.y, 4.0F);
    CHECK(!(FLAGS(work) & ANIMAL_GROUND));
}

TEST(water_holds_nothing_up)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_GOMA, 0.0F, 1.0F, 0.0F);
    FLAGS(work) &= ~ANIMAL_BARRIER;
    world_objects[0].flags = WORLD_WATER;
    animal_collide(VARS(work)->animal, work);
    CHECK(!(FLAGS(work) & (ANIMAL_GROUND | ANIMAL_FLOOR)));
    CHECK_FLOAT(work->pos.y, 1.0F);
}

TEST(a_wall_turns_its_speed_and_counts_a_bump)
{
    struct task_work *work;
    struct animal *animal;

    setup();
    work = started(ANIMAL_KUJA, 0.0F, 30.0F, 0.0F);
    animal = VARS(work)->animal;
    FLAGS(work) &= ~ANIMAL_BARRIER;
    random_value = RAND_MAX; /* no reversal until the fifth bump */
    wall_there = TRUE;
    wall_level = 2.5F;
    animal->speed.x = 1.0F;
    animal->accel.x = 0.0F;
    animal->bumps = 0;
    animal_collide(animal, work);
    CHECK_NEAR(animal->speed.x, -0.1F, 0.0001F);
    CHECK_FLOAT(animal->accel.x, -1.0F);
    CHECK_INT(animal->bumps, 1);
    CHECK(!(FLAGS(work) & ANIMAL_REVERSE));
    /* out of reach, nothing */
    animal->speed.x = 0.0F;
    animal->accel.x = 0.0F;
    wall_level = 2.5F;
    animal_collide(animal, work);
    CHECK_FLOAT(animal->accel.x, 0.0F);
    CHECK_INT(animal->bumps, 1);
}

TEST(bumps_reverse_its_circling_and_back)
{
    struct task_work *work;
    struct animal *animal;

    setup();
    work = started(ANIMAL_KUJA, 0.0F, 30.0F, 0.0F);
    animal = VARS(work)->animal;
    FLAGS(work) &= ~(ANIMAL_BARRIER | ANIMAL_REVERSE);
    wall_there = TRUE;
    wall_level = 1.0F;
    animal->speed.x = 0.0F;
    animal->bumps = 0;
    animal_collide(animal, work);
    CHECK(FLAGS(work) & ANIMAL_REVERSE);
    CHECK_INT(animal->bumps, 0);
    animal_collide(animal, work);
    CHECK(!(FLAGS(work) & ANIMAL_REVERSE));
}

TEST(a_wall_in_the_barrier_squashes_it)
{
    struct task_work *work;
    struct animal *animal;

    setup();
    floor_there = FALSE;
    work = started(ANIMAL_KUJA, 0.0F, 30.0F, 0.0F);
    animal = VARS(work)->animal;
    wall_there = TRUE;
    wall_level = 8.0F; /* reached by the barrier alone */
    animal->speed.x = 0.0F;
    animal->barrier_scale.x = animal->barrier_scale.y =
        animal->barrier_scale.z = 1.1F;
    animal_collide(animal, work);
    CHECK_NEAR(animal->barrier_scale.x, 0.8F, 0.0001F);
    CHECK_NEAR(animal->barrier_scale.y, 1.25F, 0.0001F);
}

static struct task_work *at_an_edge(int kind)
{
    struct task_work *work = started(kind, 0.0F, 2.0F, 0.0F);
    struct animal *animal = VARS(work)->animal;

    FLAGS(work) &= ~(ANIMAL_BARRIER | ANIMAL_STOP | ANIMAL_BLOCKED);
    FLAGS(work) |= ANIMAL_GROUND;
    animal->last_pos.x = -1.0F;
    animal->last_pos.y = 2.0F;
    animal->last_pos.z = -1.0F;
    animal->speed.y = 0.0F;
    animal->bumps = 0;
    work->pos.x = 5.0F;
    random_value = RAND_MAX;
    return work;
}

TEST(an_edge_steps_it_back)
{
    struct task_work *work;

    setup();
    work = at_an_edge(ANIMAL_GOMA);
    floor_level = 2.0F - EDGE_DROP - 0.5F;
    animal_collide(VARS(work)->animal, work);
    CHECK_FLOAT(work->pos.x, -1.0F);
    CHECK_FLOAT(work->pos.z, -1.0F);
    CHECK(FLAGS(work) & ANIMAL_STOP);
    CHECK(FLAGS(work) & ANIMAL_BLOCKED);
    CHECK_INT(VARS(work)->animal->bumps, 1);
}

TEST(a_drop_of_exactly_the_edge_is_walked)
{
    struct task_work *work;

    setup();
    work = at_an_edge(ANIMAL_GOMA);
    floor_level = 2.0F - EDGE_DROP;
    animal_collide(VARS(work)->animal, work);
    CHECK_FLOAT(work->pos.x, 5.0F);
    CHECK(!(FLAGS(work) & ANIMAL_BLOCKED));
}

TEST(no_floor_and_a_steep_floor_are_edges)
{
    struct task_work *work;

    setup();
    work = at_an_edge(ANIMAL_GOMA);
    floor_there = FALSE;
    animal_collide(VARS(work)->animal, work);
    CHECK(FLAGS(work) & ANIMAL_BLOCKED);
    task_destroy_all();

    setup();
    work = at_an_edge(ANIMAL_GOMA);
    floor_up = 0.6F; /* 53 degrees */
    animal_collide(VARS(work)->animal, work);
    CHECK(FLAGS(work) & ANIMAL_BLOCKED);
    task_destroy_all();

    setup();
    work = at_an_edge(ANIMAL_GOMA);
    floor_up = 0.7F; /* 46 degrees */
    animal_collide(VARS(work)->animal, work);
    CHECK(!(FLAGS(work) & ANIMAL_BLOCKED));
}

TEST(a_flier_and_a_faller_ignore_edges)
{
    struct task_work *work;

    setup();
    work = at_an_edge(ANIMAL_KUJA);
    floor_there = FALSE;
    animal_collide(VARS(work)->animal, work);
    CHECK_FLOAT(work->pos.x, 5.0F);
    task_destroy_all();

    setup();
    work = at_an_edge(ANIMAL_GOMA);
    FLAGS(work) &= ~(ANIMAL_GROUND | ANIMAL_LEAP);
    floor_there = FALSE;
    animal_collide(VARS(work)->animal, work);
    CHECK_FLOAT(work->pos.x, 5.0F);
}

TEST(a_blocked_wanderer_moves_its_target)
{
    struct task_work *work;
    struct animal *animal;

    setup();
    work = started(ANIMAL_GOMA, 0.0F, 2.0F, 0.0F);
    animal = VARS(work)->animal;
    work->mode = MODE_WANDER;
    FLAGS(work) &= ~ANIMAL_BARRIER;
    FLAGS(work) |= ANIMAL_AIMED | ANIMAL_BLOCKED;
    animal->target.x = animal->target.z = 0.0F;
    animal->speed.x = 1.0F;
    animal->speed.z = -1.0F;
    animal_aim(animal, work);
    CHECK_FLOAT(animal->target.x, -4.0F);
    CHECK_FLOAT(animal->target.z, 1.0F);
    CHECK(!(FLAGS(work) & ANIMAL_BLOCKED));
}

TEST(a_wandering_walker_aims_where_it_stands_and_others_at_the_player)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_GOMA, 3.0F, 2.0F, 4.0F);
    work->pos.x = 3.0F;
    work->pos.z = 4.0F;
    work->mode = MODE_WANDER;
    animal_aim(VARS(work)->animal, work);
    CHECK_FLOAT(VARS(work)->animal->target.x, 3.0F);
    CHECK_FLOAT(VARS(work)->animal->target.z, 4.0F);
    work = started(ANIMAL_PEN, 3.0F, 2.0F, 4.0F);
    work->mode = MODE_WANDER;
    animal_aim(VARS(work)->animal, work);
    CHECK_FLOAT(VARS(work)->animal->target.x, 20.0F);
}

TEST(fleeing_aims_away_from_the_player)
{
    struct task_work *work;
    struct animal *animal;

    setup();
    work = started(ANIMAL_GOMA, 0.0F, 0.0F, 0.0F);
    animal = VARS(work)->animal;
    work->pos.x = work->pos.y = work->pos.z = 0.0F; /* the player is at x 20 */
    work->mode = MODE_FLEE;
    animal_aim(animal, work);
    CHECK_NEAR(animal->target.x, -FLEE_AHEAD, 0.001F);
    CHECK_NEAR(animal->target.z, 0.0F, 0.001F);
    work->mode = MODE_FLEE_90;
    animal_aim(animal, work);
    CHECK_NEAR(animal->target.x, 0.0F, 0.001F);
    CHECK_NEAR(fabsf(animal->target.z), FLEE_AHEAD, 0.001F);
    /* within FLEE_NEAR, along the world's axes */
    work->pos.x = 19.0F;
    work->mode = MODE_FLEE;
    animal_aim(animal, work);
    CHECK_NEAR(animal->target.x, 19.0F + FLEE_AHEAD, 0.001F);
    /* blocked, it picks its way again */
    FLAGS(work) |= ANIMAL_BLOCKED;
    random_value = RAND_MAX;
    animal_aim(animal, work);
    CHECK_INT(work->mode, MODE_FLEE_270);
    CHECK(!(FLAGS(work) & ANIMAL_BLOCKED));
}

TEST(the_swallow_flies_harder_out_of_its_barrier)
{
    struct task_work *work;
    struct animal *animal;
    Float in, out;

    setup();
    work = started(ANIMAL_TUBA, 0.0F, 0.0F, 0.0F);
    animal = VARS(work)->animal;
    memset(&animal->accel, 0, sizeof animal->accel);
    memset(&work->pos, 0, sizeof work->pos);
    animal->orbit = 0;
    animal->seed = 0;
    animal->target.x = 100.0F;
    animal_fly(animal, work);
    in = animal->accel.x;
    memset(&animal->accel, 0, sizeof animal->accel);
    animal->orbit = 0;
    FLAGS(work) &= ~ANIMAL_BARRIER;
    animal_fly(animal, work);
    out = animal->accel.x;
    CHECK_NEAR(in, 1.27F, 0.01F);
    CHECK_NEAR(out, 6.35F, 0.05F);
}

TEST(seed_and_reverse_turn_a_flier_the_other_way)
{
    struct animal animal = {0};
    struct task_work work = {0};

    animal.spec = &animal_specs[ANIMAL_KUJA]; /* turns 2 degrees */
    animal.kind = ANIMAL_KUJA;
    animal_fly(&animal, &work);
    CHECK_INT(animal.orbit, (int)(2 * ANGLE_PER_DEGREE));
    animal.orbit = 0;
    animal.seed = 8 | 3;
    animal_fly(&animal, &work);
    CHECK_INT(animal.orbit, -(int)(5 * ANGLE_PER_DEGREE));
    animal.orbit = 0;
    FLAGS(&work) = ANIMAL_REVERSE;
    animal_fly(&animal, &work);
    CHECK_INT(animal.orbit, (int)(5 * ANGLE_PER_DEGREE));
}

TEST(a_hopper_leaps_only_on_its_frames)
{
    struct animal animal = {0};
    struct task_work work = {0};

    animal.spec = &animal_specs[ANIMAL_USA];
    animal.kind = ANIMAL_USA;
    animal.target.x = 100.0F;
    FLAGS(&work) = ANIMAL_GROUND | ANIMAL_LEAP;
    animal.frame = 2.0F; /* past 2 and up to 4 */
    animal_hop(&animal, &work);
    CHECK(FLAGS(&work) & ANIMAL_STOP);
    CHECK(!(FLAGS(&work) & ANIMAL_LEAP));
    CHECK_NEAR(animal.accel.y, GRAVITY, 0.0001F);
    animal.frame = 4.0F;
    animal.accel.y = 0.0F;
    animal_hop(&animal, &work);
    CHECK(!(FLAGS(&work) & ANIMAL_STOP));
    CHECK(FLAGS(&work) & ANIMAL_LEAP);
    CHECK_NEAR(animal.accel.y, 2.25F + GRAVITY, 0.0001F);
    CHECK_NEAR(sqrtf(ACROSS_SQUARED(&animal.accel)), 2.8F, 0.01F);
    animal.frame = 4.5F;
    animal_hop(&animal, &work);
    CHECK(FLAGS(&work) & ANIMAL_STOP);
}

TEST(a_galloper_pauses_and_holds_its_stride)
{
    struct animal animal = {0};
    struct task_work work = {0};

    animal.spec = &animal_specs[ANIMAL_LION];
    animal.kind = ANIMAL_LION;
    FLAGS(&work) = ANIMAL_GROUND;
    animal.frame = 14.0F;
    animal.speed.x = 3.0F;
    animal_gallop(&animal, &work);
    CHECK(FLAGS(&work) & ANIMAL_STOP);
    CHECK_FLOAT(animal.speed.x, 3.0F);
    FLAGS(&work) = ANIMAL_GROUND;
    animal.frame = 13.0F;
    animal_gallop(&animal, &work);
    CHECK(!(FLAGS(&work) & ANIMAL_STOP));
    CHECK(FLAGS(&work) & ANIMAL_LEAP);
    CHECK_NEAR(animal.speed.x, STRIDE_SPEED, 0.0001F);
}

TEST(out_of_range_it_leaves_only_when_blocked)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_GOMA, 0.0F, 30.0F, 0.0F);
    leaving = TRUE;
    steps(1);
    CHECK_INT(VARS(work)->age, 0);
    CHECK(!(FLAGS(work) & ANIMAL_GONE));
    FLAGS(work) |= ANIMAL_BLOCKED;
    steps(2);
    CHECK_PTR(task_levels[4], NULL);
}

TEST(it_draws_its_body_and_barrier_in_view)
{
    struct task_work *work;

    setup();
    work = started(ANIMAL_GOMA, 0.0F, 30.0F, 0.0F);
    animal_draw(VARS(work)->animal, work);
    CHECK_INT(bodies, 1);
    CHECK_INT(barriers, 1);
    FLAGS(work) &= ~ANIMAL_BARRIER;
    animal_draw(VARS(work)->animal, work);
    CHECK_INT(bodies, 2);
    CHECK_INT(barriers, 1);
    in_view = FALSE;
    animal_draw(VARS(work)->animal, work);
    CHECK_INT(bodies, 2);
}

TEST(the_tasks_draw_draws_in_us_alone)
{
    setup();
    started(ANIMAL_GOMA, 0.0F, 30.0F, 0.0F);
    bodies = 0;
    frame_redrawing = FALSE;
    task_draw_all();
#ifdef SA_US
    CHECK_INT(bodies, 1);
#else
    CHECK_INT(bodies, 0);
#endif
}

#ifndef SA_US
TEST(the_second_picture_draws_halfway_and_puts_it_back)
{
    struct task_work *work;
    NJS_POINT3 pos;
    Angle ang, orbit;

    setup();
    work = started(ANIMAL_KUJA, 0.0F, 30.0F, 0.0F);
    steps(5);
    pos = work->pos;
    ang = work->ang.y;
    orbit = VARS(work)->animal->orbit;
    bodies = 0;
    frame_redrawing = TRUE;
    task_draw_all();
    frame_redrawing = FALSE;
    CHECK_INT(bodies, 1);
    CHECK_MEM(&work->pos, &pos, sizeof pos);
    CHECK_INT(work->ang.y, ang);
    CHECK_INT(VARS(work)->animal->orbit, orbit);
    CHECK_PTR(animal_drawing, NULL);
}

TEST(the_second_picture_is_half_a_move_on)
{
    /* the move, and whether it's short enough to halve */
    static const struct {
        NJS_VECTOR move;
        Bool halved;
    } moves[4] = {
        {{2.0F, -1.0F, 3.0F}, TRUE},
        {{0.0F, 0.0F, 8.0F}, TRUE},
        {{0.0F, 8.5F, 0.0F}, FALSE},
        {{6.0F, 0.0F, -6.0F}, FALSE},
    };
    struct task task = {0};
    int i, garden, found;

    alone(ANIMAL_KUJA);
    VARS(&lone_work)->action = &kuja_action;
    FLAGS(&lone_work) = ANIMAL_BARRIER;
    task.work = &lone_work;
    for (i = 0; i < 16; i++) {
        NJS_MATRIX expected;
        const NJS_VECTOR *move = &moves[i & 3].move;
        Float half = moves[i & 3].halved ? 0.5F : 0.0F;
        Angle ang, orbit;

        garden = (i >> 2) & 1;
        found = i >> 3;
        if (garden) {
            half = 0.0F;
        }
        task.step = garden ? animal_garden_step : animal_step;
        play_time = i + 10;
        if (found) {
            struct found_animal *slot = animal_claim(&task);

            slot->ang = (Sint16)0xf000;
            slot->orbit = 0x2000;
            slot->squashed = FALSE;
        }
        lone_work.pos.x = 10.0F;
        lone_work.pos.y = 20.0F;
        lone_work.pos.z = 30.0F;
        lone.last_pos.x = 10.0F - move->x;
        lone.last_pos.y = 20.0F - move->y;
        lone.last_pos.z = 30.0F - move->z;
        lone_work.ang.y = 0x1000; /* turned 0x2000 through 0 */
        lone.orbit = 0x1400; /* and back 0xc00 */
        ang = found ? 0x2000 : 0x1000;
        orbit = found ? 0x0e00 : 0x1400;
        njUnitMatrix(NULL);
        animal_draw_halfway(&task, &lone, &lone_work);
        njUnitMatrix(&expected);
        njTranslate(&expected, 10.0F + (move->x * half),
                    18.0F + (move->y * half), 30.0F + (move->z * half));
        njRotateY(&expected, ang);
        njScale(&expected, 0.97F, 0.97F, 0.97F);
        CHECK_MATRIX(&body_matrix, &expected);
        njUnitMatrix(&expected);
        njTranslate(&expected, 10.0F + (move->x * half),
                    21.2F + (move->y * half), 30.0F + (move->z * half));
        njRotateZ(&expected, ang);
        njRotateY(&expected, orbit + ang);
        njRotateX(&expected, orbit);
        CHECK_MATRIX(&barrier_matrix, &expected);
        CHECK_FLOAT(lone_work.pos.x, 10.0F);
        CHECK_INT(lone_work.ang.y, 0x1000);
        CHECK_INT(lone.orbit, 0x1400);
    }
}

TEST(the_found_store_fills_and_starts_over)
{
    struct task tasks[FOUND_ANIMALS + 1];
    int i;

    setup();
    play_time = 100;
    for (i = 0; i < FOUND_ANIMALS; i++) {
        CHECK(animal_claim(&tasks[i]) != NULL);
    }
    CHECK_PTR(animal_claim(&tasks[FOUND_ANIMALS]), NULL);
    CHECK(animal_found(&tasks[0]) != NULL);
    CHECK_PTR(animal_claim(&tasks[0]), NULL); /* and voids its slot */
    CHECK_PTR(animal_found(&tasks[0]), NULL);
    play_time = 101;
    CHECK_PTR(animal_found(&tasks[1]), NULL);
    CHECK(animal_claim(&tasks[1]) != NULL);
    CHECK_INT(found_animals_held, 1);
}
#endif

static struct task_work *in_a_garden(int kind)
{
    stage = STAGE_ALIFE_SS << 8;
    return started(kind, 0.0F, 30.0F, 0.0F);
}

TEST(a_garden_starts_it_loose_with_no_barrier)
{
    static const int gardens[3] = {STAGE_ALIFE_SS, STAGE_ALIFE_EG,
                                   STAGE_ALIFE_MR};
    int i;

    for (i = 0; i < 3; i++) {
        struct task_work *work;

        setup();
        stage = gardens[i] << 8;
        work = started(ANIMAL_GOMA, 0.0F, 30.0F, 0.0F);
        CHECK_PTR(only_task()->step, animal_garden_step);
        CHECK_INT(FLAGS(work), 0);
        CHECK_INT(work->mode, GARDEN_LOOSE);
        CHECK_INT(work->collision->kind, COLLISION_ENEMY);
        task_destroy_all();
    }
}

TEST(a_garden_takes_no_custom_animal)
{
    struct animal_model model = {{0.0F, 0.0F, 0.0F}, 1.0F, NULL, NULL};

    setup();
    stage = STAGE_ALIFE_MR << 8;
    CHECK(animal_create_custom(&model, NULL) != NULL);
    steps(2);
    CHECK_PTR(task_levels[4], NULL);
}

TEST(loose_in_a_garden_it_bounces_and_rests)
{
    struct task_work *work;
    int i;

    setup();
    work = in_a_garden(ANIMAL_GOMA);
    shadow_level = 0.0F;
    only_task()->motion->speed.x = 1.0F;
    for (i = 0; i < 300; i++) {
        steps(1);
        CHECK(work->pos.y >= STAND_HEIGHT - 0.0001F);
    }
    CHECK_FLOAT(work->pos.y, STAND_HEIGHT);
    CHECK_NEAR(only_task()->motion->speed.x, 0.0F, 0.0001F);
}

TEST(held_it_turns_as_the_player_and_then_is_thrown)
{
    struct task_work *work;
    int i;

    setup();
    work = in_a_garden(ANIMAL_GOMA);
    work->flags |= CARRY_HELD;
    steps(1);
    CHECK_INT(work->mode, GARDEN_HELD);
    CHECK_INT(COUNT(work), 0);
    smoke_player_work.ang.y = 0x3000;
    for (i = 0; i <= HELD_STEPS; i++) {
        steps(1);
    }
    CHECK_INT((Uint16)work->ang.y, 0x1000);
    work->flags &= ~CARRY_HELD;
    steps(1);
    CHECK_INT(work->mode, GARDEN_THROWN);
    CHECK_INT(COUNT(work), 0);
    steps(THROWN_STEPS + 1);
    CHECK_INT(work->mode, GARDEN_THROWN);
    steps(1);
    CHECK_INT(work->mode, GARDEN_LOOSE);
    CHECK_INT(COUNT(work), 0);
}

TEST(a_long_held_animal_frees_only_its_own_record)
{
    struct task_work *work;

    setup();
    work = in_a_garden(ANIMAL_GOMA);
    COUNT(work) = ANIMAL_OWN_SPEC; /* the count reaches the flag's bit */
    task_destroy_all();
    CHECK_PTR(task_levels[4], NULL);
}
