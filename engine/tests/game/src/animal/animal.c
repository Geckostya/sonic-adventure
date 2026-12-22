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
    bodies++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &al_barria_object);
    barriers++;
}

int sound_play(int se, int id, int priority, int volume)
{
    sounds[sound_count++ & 7] = se;
    return 0;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    sounds[sound_count++ & 7] = se;
    return 0;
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
