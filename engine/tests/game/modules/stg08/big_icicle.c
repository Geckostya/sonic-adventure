/* modules/stg08/big_icicle.c: Ice Cap's big icicle, which falls after the
 * eleven small ones round it once the player leaves jump panel 3, with the
 * view's shake and the puffs; and the ice lids, which a carried thing or Big
 * breaks to pieces */
#include "check.h"

#include "stg08/big_icicle.c"

#define OWN_TASK_KILL
#define OWN_HEAP_CALLOC
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#define PUFFS 512
static NJS_MATRIX stack[16];
static struct task *placed;
static struct task_work *body;
static struct big_icicle *record;
static Bool leaves, editing, near_player, in_view;
static int last_panel, freed, objects_out, character;
static union {
    void *align;
    char room[4096];
} heap[4];
static int blocks;
static NJS_OBJECT world_object;
static Sint32 world_flags;
static NJS_POINT3 range_at;
static Float range;
static NJS_VECTOR swayed;
static int sways;
static struct particle puffs[PUFFS];
static struct particle_pool pool;
static struct particle_anim anim;
static int puff_count, puffs_killed;
static Bool no_puffs;
static int small_draws, big_draws, glint_draws, glint_frame;
static NJS_POINT3 drawn_at[32];
static NJS_MODEL *drawn_model[32];
static int draws, prints;
static NJS_POINT3 splash_at[32];
static NJS_VECTOR splash_speed[32];
static int splashes;
static NJS_VECTOR hit_normal;
static Bool hit_known;

/* the heap's memory is never clean, but calloc's */
void *heap_alloc(int size)
{
    CHECK(size <= (int)sizeof heap[0]);
    CHECK(blocks < 4);
    memset(&heap[blocks], 0xaa, sizeof heap[0]);
    return &heap[blocks++];
}

void *heap_calloc(int count, int size)
{
    void *block = heap_alloc(count * size);

    memset(block, 0, sizeof heap[0]);
    return block;
}

void heap_free(void *block)
{
    if (block != NULL) {
        freed++;
    }
}

Bool placement_try_leave_by(struct task *task, Float wide)
{
    CHECK_PTR(task, placed);
    CHECK(wide == 4410100.0F || wide == 1000100.0F);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, placed);
    return editing;
}

int panel_get_left(void)
{
    return last_panel;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_object, 0xaa, sizeof world_object);
    objects_out++;
    return &world_object;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_object);
    objects_out--;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, placed);
    CHECK_PTR(object, &world_object);
    world_flags = flags;
    say("in;");
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, placed);
    CHECK_PTR(object, &world_object);
    say("out;");
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    range_at = *pos;
    range = radius;
    return near_player;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

void collision_set_radius(struct collision_work *collision)
{
    CHECK_PTR(collision, body->collision);
}

Sint8 collision_get_hit_normal(struct task_work *work, NJS_VECTOR *normal)
{
    CHECK_PTR(work, body);
    *normal = hit_normal;
    return (Sint8)hit_known;
}

void camera_add_offset(NJS_VECTOR *offset)
{
    swayed = *offset;
    sways++;
}

struct particle *particle_alloc(struct particle_pool *from,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    struct particle *puff;

    CHECK_PTR(from, &pool);
    if (no_puffs) {
        return NULL;
    }
    CHECK(puff_count < PUFFS);
    puff = &puffs[puff_count++];
    memset(puff, 0xaa, sizeof *puff);
    puff->step = step;
    return puff;
}

void particle_kill(struct particle *particle)
{
    CHECK(particle != NULL);
    puffs_killed++;
}

void splash_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale)
{
    CHECK(splashes < 32);
    CHECK(scale == 1.0F || scale == 1.2F);
    splash_at[splashes] = *pos;
    splash_speed[splashes] = *speed;
    splashes++;
}

Bool draw_in_view_any_step(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, body->pos.x);
    CHECK_FLOAT(y, body->pos.y);
    CHECK_FLOAT(z, body->pos.z);
    CHECK_FLOAT(radius, FUTA(body)->futa->whole->model->r + 16.0F);
    return in_view;
}

static void see(NJS_MODEL *model)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK(draws < 32);
    drawn_model[draws] = model;
    njCalcPoint(NULL, &origin, &drawn_at[draws]);
    draws++;
}

void draw_model(NJS_MODEL *model)
{
    see(model);
}

void draw_tree(NJS_OBJECT *object)
{
    see(object->model);
    small_draws += object == &small_icicle_object;
    big_draws += object == &big_icicle_object;
    if (record != NULL && object == &record->glint_object) {
        glint_draws++;
        glint_frame = object->model->mats->attr_texId;
    }
}

/* the rumble */
int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    (void)id;
    CHECK_INT(se, 212);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 180);
    whirls++;
    return 0;
}

void njFogDisable(void)
{
}

void njFogEnable(void)
{
}

void njPrintC(Int place, const char *text)
{
    (void)place;
    CHECK(text != NULL);
    prints++;
}

/* ---- the setting --------------------------------------------------------- */

static NJS_MODEL big_model, glint_model;
static NJS_MATERIAL glint_material;

static void begin_world(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    leaves = editing = near_player = hit_known = no_puffs = FALSE;
    in_view = TRUE;
    last_panel = 0;
    character = CHARACTER_SONIC;
    freed = objects_out = blocks = sways = puff_count = puffs_killed = 0;
    small_draws = big_draws = glint_draws = draws = prints = splashes = 0;
    frame_step = 0;
    snow_pool.pool = &pool;
    pool.anim = &anim;
    anim.frames = 16;
    big_model.r = 100.0F;
    big_icicle_object.model = &big_model;
    glint_model.mats = &glint_material;
    big_icicle_glint_object.model = &glint_model;
    big_icicle_first = NULL;
    record = NULL;
    boss.work = NULL; /* fight.h's boss takes no part */
}

static void begin_new(void (*step)(struct task *task))
{
    begin_world();
    placed = task_create(TASK_WORK, 1, step);
    body = placed->work;
}

/* a big icicle that hangs, and one let go by the panel */
static void begin(void)
{
    begin_new(big_icicle_step);
    body->pos.x = 1000.0F;
    placed->step(placed);
    record = BIG_ICICLE(body)->icicle;
    fight_log[0] = 0;
}

static void let_go(void)
{
    int i;

    begin();
    record->enabled = TRUE;
    record->shake_turn = 0;
    for (i = 0; i < ICICLES; i++) {
        record->delays[i] = 1000000;
    }
}

static void step(void)
{
    draws = 0;
    placed->step(placed);
}

/* every small icicle down, the big one in mode */
static void let_big_go(int mode)
{
    int i;

    let_go();
    for (i = 0; i < ICICLES; i++) {
        record->phases[i] = ICICLE_DOWN;
    }
    record->mode = mode;
}

/* ---- the big icicle's start
 * -------------------------------------------------- */

TEST(it_hangs_with_eleven_small_ones)
{
    int i;

    begin_new(big_icicle_step);
    body->pos.x = 1000.0F;
    body->pos.y = 50.0F;
    body->ang.x = 5;
    body->ang.y = 0x1000;
    body->scl.y = 10.0F;
    body->scl.z = 100.0F;
    placed->step(placed);
    record = BIG_ICICLE(body)->icicle;
    CHECK_PTR(placed->step, big_icicle_run);
    CHECK_PTR(big_icicle_first, placed);
    CHECK_INT(body->ang.x, 0);
    CHECK_INT(record->mode, ICICLE_HANGING);
    CHECK(record->active);
    CHECK(!record->enabled);
    CHECK_NEAR(record->height, -149.19166F, 1e-3F);
    CHECK_NEAR(record->rest, 10.0F - 485.89563F, 1e-3F);
    CHECK_NEAR(record->landing,
               record->rest + (2.0F * sqrtf(1.6F * 326.70397F)), 0.01F);
    CHECK_INT(record->countdown, 16384 % 10);
    for (i = 0; i < ICICLES; i++) {
        CHECK_INT(record->delays[i], i == 0 ? 0 : 16384 % (100 + (10 * i)));
        CHECK_NEAR(record->landings[i], record->rest + 10.0F + 100.0F - 378.0F,
                   1e-3F);
        CHECK_INT(record->phases[i], ICICLE_HANGING);
        CHECK_INT(record->turns[i], 0);
        CHECK_FLOAT(record->pos[i].x, small_icicle_points[i].x - 8.0F);
        CHECK_FLOAT(record->pos[i].y, small_icicle_points[i].y - 826.0F);
    }
    CHECK_LOG("in;");
    CHECK_INT(world_flags, WORLD_LARGE | WORLD_MOVES | WORLD_SOLID);
    CHECK(body->flags & WORLD_TESTED);
    CHECK_FLOAT(world_object.pos[0], 1008.0F);
    CHECK_NEAR(world_object.pos[1], 50.0F - 149.19166F, 1e-3F);
    CHECK_INT(world_object.ang[1], 0x1000);
    CHECK_PTR(world_object.model, &big_model);
    CHECK_INT(body->collision->count, 4);
    /* the glint is its own copy */
    CHECK_PTR(record->glint_object.model, &record->glint_model);
    CHECK_PTR(record->glint_model.mats, &record->glint_material);
}

TEST(only_the_first_tells_the_level_it_landed)
{
    struct task *first;

    begin_world();
    CHECK_INT(big_icicle_landed(), FALSE);
    begin();
    CHECK_INT(big_icicle_landed(), FALSE);
    record->mode = ICICLE_FALLING;
    CHECK_INT(big_icicle_landed(), FALSE);
    record->mode = ICICLE_LANDING;
    CHECK_INT(big_icicle_landed(), TRUE);
    record->mode = ICICLE_DOWN;
    CHECK_INT(big_icicle_landed(), TRUE);
    record->mode = ICICLE_HANGING;
    record->active = FALSE;
    CHECK_INT(big_icicle_landed(), TRUE);
    first = placed;
    placed = task_create(TASK_WORK, 1, big_icicle_step);
    body = placed->work;
    placed->step(placed);
    CHECK_PTR(big_icicle_first, first);
    placed->destructor(placed); /* another's end leaves the first */
    CHECK_PTR(big_icicle_first, first);
    CHECK_LOG("in;out;");
}

TEST(its_end_gives_back_its_object_and_record)
{
    begin();
    placed->destructor(placed);
    CHECK_PTR(big_icicle_first, NULL);
    CHECK_LOG("out;");
    CHECK_INT(objects_out, 0);
    CHECK_INT(freed, 1);
}

TEST(one_left_behind_neither_starts_nor_runs)
{
    begin_new(big_icicle_step);
    leaves = TRUE;
    placed->step(placed);
    CHECK_PTR(placed->step, big_icicle_step);
    CHECK_PTR(big_icicle_first, NULL);
    begin();
    leaves = TRUE;
    step();
    placed->draw(placed);
    CHECK_INT(draws, 0);
    CHECK_INT(registered, 0);
}

TEST(the_set_editor_shows_it_down_with_its_labels)
{
    int i;

    begin_new(big_icicle_step);
    editing = TRUE;
    placed->step(placed);
    record = BIG_ICICLE(body)->icicle;
    CHECK_PTR(BIG_ICICLE(body)->object, NULL);
    CHECK_PTR(body->collision, NULL);
    body->scl.y = 100.0F;
    body->scl.z = 50.0F;
    step();
    CHECK_INT(prints, 2);
    CHECK_INT(record->mode, ICICLE_DOWN);
    CHECK_NEAR(record->height, 100.0F - 485.89563F, 1e-3F);
    CHECK_FLOAT(record->landing, record->height);
    for (i = 0; i < ICICLES; i++) {
        CHECK_NEAR(record->pos[i].y, record->rest + 10.0F + 50.0F - 378.0F,
                   1e-3F);
        CHECK_INT(record->phases[i], ICICLE_DOWN);
    }
    CHECK_INT(small_draws, 0);
    CHECK_INT(big_draws, 1);
    placed->destructor(placed);
    CHECK_LOG("");
}

/* ---- the fall
 * ------------------------------------------------------------------ */

TEST(only_panel_three_lets_it_go)
{
    int i;

    begin();
    for (i = 0; i < 5; i++) {
        last_panel = i == 3 ? 0 : i;
        step();
        CHECK(!record->enabled);
    }
    CHECK_INT(record->delays[1], 16384 % 110);
    last_panel = 3;
    step();
    CHECK(record->enabled);
    CHECK_INT(record->delays[1], 16384 % 110);
    last_panel = 4;
    step();
    CHECK_INT(record->delays[1], (16384 % 110) - 1);
}

TEST(a_small_one_falls_once_its_delay_is_out)
{
    let_go();
    record->delays[4] = 1;
    step();
    CHECK_INT(record->phases[4], ICICLE_HANGING);
    CHECK_INT(puff_count, 0);
    step();
    CHECK_INT(record->phases[4], ICICLE_FALLING);
    CHECK_INT(puff_count, 2);
    CHECK_NEAR(puffs[0].pos.x, 1000.0F + 47.0F, 1e-3F);
    CHECK_NEAR(puffs[0].pos.y, (481.0F - 826.0F) - 27.5F, 1e-3F);
    CHECK_NEAR(puffs[1].pos.y, puffs[0].pos.y - 27.5F, 1e-3F);
    CHECK_NEAR(puffs[0].color.a, 0.625F, 1e-5F);
    CHECK_PTR(ICICLE_PUFF(&puffs[0])->params, &small_icicle_puff);
    CHECK_NEAR(ICICLE_PUFF(&puffs[0])->ground, record->landing + 20.0F, 1e-3F);
    record->turns[4] = 7;
    step();
    CHECK_NEAR(record->pos[4].y, 481.0F - 826.0F, 1e-3F);
    CHECK_NEAR(record->speeds[4], -0.8F, 1e-5F);
    step();
    CHECK_NEAR(record->pos[4].y, 481.0F - 826.8F, 1e-3F);
    CHECK_INT(record->yaws[4], 14);
    record->speeds[4] = -1999.9F;
    record->landings[4] = -1e6F;
    step();
    CHECK_FLOAT(record->speeds[4], -2000.0F);
}

TEST(now_and_then_a_falling_one_leaves_a_puff)
{
    let_go();
    record->phases[2] = ICICLE_FALLING;
    record->speeds[2] = -10.0F;
    roll_all(0.0F); /* 0 of 30 */
    step();
    CHECK_INT(puff_count, 1);
    CHECK_NEAR(puffs[0].speed.y, -9.0F, 1e-5F);
    CHECK_FLOAT(puffs[0].speed.x, 0.0F);
    CHECK_NEAR(puffs[0].pos.y, 397.0F - 836.0F, 1e-3F);
    CHECK_NEAR(puffs[0].color.a, 0.7F, 1e-5F);
    CHECK_FLOAT(ICICLE_PUFF(&puffs[0])->ground, record->landing);
}

TEST(landing_it_rings_shakes_and_settles)
{
    int i;

    let_go();
    record->phases[0] = ICICLE_FALLING;
    record->speeds[0] = -20.0F;
    record->landings[0] = record->pos[0].y - 19.0F;
    record->turns[0] = 1000;
    step();
    CHECK_INT(record->phases[0], ICICLE_LANDING);
    CHECK_INT(puff_count, 3);
    CHECK_LOG("sound d2;");
    CHECK_INT(record->delays[0], 0);
    CHECK_INT(record->wobble_speeds[0], 1365);
    CHECK_INT(whirls, 1); /* the rumble */
    step();
    CHECK_INT(record->delays[0], 1);
    CHECK_INT(record->turns[0], 300);
    CHECK_INT(record->yaws[0], 1300);
    CHECK_INT(record->wobbles[0], 1365);
    CHECK_INT(record->wobble_speeds[0], (1365 - 955) / 2);
    CHECK_NEAR(record->speeds[0], -20.8F * 0.4F, 1e-4F);
    for (i = 0; record->phases[0] == ICICLE_LANDING; i++) {
        CHECK(i < 60);
        step();
    }
    CHECK(abs(record->wobble_speeds[0]) < 36);
    i = record->delays[0];
    step();
    CHECK_INT(record->delays[0], i + 1);
}

TEST(the_big_one_waits_for_the_last_small_one)
{
    int i;

    let_big_go(ICICLE_HANGING);
    record->countdown = 2;
    record->phases[10] = ICICLE_HANGING;
    step();
    CHECK_INT(record->countdown, 2);
    record->phases[10] = ICICLE_DOWN;
    step();
    step();
    CHECK_INT(record->countdown, 0);
    CHECK_INT(record->mode, ICICLE_HANGING);
    step();
    CHECK_INT(record->mode, ICICLE_FALLING);
    CHECK_INT(puff_count, 6);
    for (i = 0; i < 6; i++) {
        CHECK_NEAR(puffs[i].pos.y, record->height - (27.0F * (i + 1)), 1e-2F);
        CHECK_FLOAT(puffs[i].speed.y, 0.0F);
        CHECK_PTR(ICICLE_PUFF(&puffs[i])->params, &big_icicle_puff);
    }
}

TEST(the_big_one_falls_lands_with_a_ring_and_rests)
{
    let_big_go(ICICLE_FALLING);
    body->timer = 1;
    step();
    CHECK_NEAR(record->speed, -0.8F, 1e-5F);
    CHECK_NEAR(record->height, -149.19166F, 1e-3F);
    step();
    CHECK_NEAR(record->height, -149.99166F, 1e-3F);
    CHECK_INT(puff_count, 0);
    /* 16384 % 7 is 4, so every 16th step leaves a puff */
    body->timer = 15;
    step();
    CHECK_INT(puff_count, 1);
    CHECK_NEAR(puffs[0].speed.y, -2.4F * 0.9F, 1e-4F);
    CHECK_FLOAT(puffs[0].speed.x, 0.0F);
    record->height = record->landing + 1.0F;
    step();
    CHECK_INT(record->mode, ICICLE_LANDING);
    CHECK_INT(record->countdown, 0);
    CHECK(record->shake_speed > 0.5F);
    step(); /* its speed is down, below 0.1, so it rests at once */
    CHECK_INT(puff_count, 9);
    CHECK_NEAR(puffs[1].pos.y, record->landing - 50.4F, 1e-2F);
    CHECK_PTR(ICICLE_PUFF(&puffs[1])->params, &landing_puff);
    CHECK_INT(record->mode, ICICLE_DOWN);
    CHECK_FLOAT(record->height, record->rest);
    CHECK(record->active);
    step();
    CHECK(!record->active);
    CHECK_INT(body->timer, 0);
    CHECK_INT(record->countdown, 2);
}

TEST(from_the_panel_to_the_rest_it_all_comes_down)
{
    int i, steps;

    begin();
    last_panel = 3;
    for (steps = 0; record->active; steps++) {
        CHECK(steps < 1000);
        if (record->mode != ICICLE_HANGING) {
            for (i = 0; i < ICICLES; i++) {
                CHECK(record->phases[i] >= ICICLE_LANDING);
            }
        }
        puff_count = 0;
        step();
    }
    CHECK_FLOAT(record->height, record->rest);
    /* then the view shakes 200 steps more */
    sways = 0;
    for (i = 0; i < 300; i++) {
        step();
    }
    CHECK_INT(sways, 199);
}

TEST(the_view_sinks_and_sways_with_the_shake)
{
    let_go();
    record->shake_speed = 2.0F;
    record->shake_turn = 0x4000 - 2002;
    step();
    CHECK_NEAR(swayed.x, 0.6F, 1e-3F);
    CHECK_NEAR(swayed.y, 0.0F, 1e-5F);
    CHECK_NEAR(swayed.z, 0.0F, 1e-3F);
    CHECK_NEAR(record->shake, 2.0F, 1e-5F);
    CHECK_NEAR(record->shake_speed, (2.0F - 1.5F) * 0.7F, 1e-5F);
    CHECK_INT(whirls, 1);
    step();
    CHECK_NEAR(swayed.y, -2.0F, 1e-5F);
    record->shake = 0.5F;
    record->shake_speed = -1.0F; /* it would rise past level: it bounces */
    step();
    CHECK_FLOAT(swayed.y, 0.0F);
    CHECK_FLOAT(record->shake, 0.0F);
    CHECK_NEAR(record->shake_speed, 0.6F, 1e-5F);
    record->shake_speed = 0.0F;
    whirls = 0;
    step();
    CHECK_INT(whirls, 0); /* still, no rumble */
}

TEST(its_shapes_and_object_follow_its_height)
{
    begin();
    record->height = -349.19166F;
    near_player = TRUE;
    step();
    CHECK_NEAR(world_object.pos[1], -349.19166F, 1e-3F);
    CHECK_FLOAT(world_object.pos[0], 1000.0F);
    CHECK_NEAR(range_at.y, -349.19166F, 1e-3F);
    CHECK_FLOAT(range, 116.0F);
    CHECK_FLOAT(body->collision->shapes[0].center.y, -76.2F);
    CHECK_NEAR(body->collision->shapes[1].center.y, -409.2F, 1e-3F);
    CHECK_NEAR(body->collision->shapes[2].center.y, -539.2F, 1e-3F);
    CHECK_NEAR(body->collision->shapes[3].center.y, -675.2F, 1e-3F);
    CHECK(!(body->collision->shapes[1].flags & SHAPE_OFF));
    CHECK(!(body->flags & WORLD_TESTED)); /* until it is down */
    record->active = FALSE;
    step();
    CHECK(body->collision->shapes[1].flags & SHAPE_OFF);
    CHECK(body->flags & WORLD_TESTED);
    near_player = FALSE;
    step();
    CHECK(!(body->flags & WORLD_TESTED));
    CHECK_INT(registered, 3);
}

TEST(its_glint_runs_there_and_back_until_it_is_down)
{
    static const int frames[] = {1, 2, 3, 4, 4, 3, 2, 1, 0, 0, 1};
    int i;

    begin();
    for (i = 0; i < 11; i++) {
        step();
        CHECK_INT(glint_draws, i + 1);
        CHECK_INT(glint_frame, frames[i]);
    }
    CHECK_INT(small_draws, 11 * ICICLES);
    CHECK_NEAR(drawn_at[0].x, 1000.0F - 85.0F, 1e-3F);
    CHECK_NEAR(drawn_at[0].y, 791.0F - 826.0F, 1e-3F);
    CHECK_NEAR(drawn_at[ICICLES + 1].y, record->height, 1e-3F);
    frame_step = 1;
    step();
    CHECK_INT(glint_draws, 11);
    CHECK_INT(body->submode, 1);
    frame_step = 0;
    small_draws = 0;
    record->active = FALSE;
    record->phases[0] = ICICLE_LANDING;
    record->phases[1] = ICICLE_DOWN;
    record->phases[2] = ICICLE_FALLING;
    step();
    CHECK_INT(glint_draws, 11);
    CHECK_INT(small_draws, ICICLES - 2);
}

TEST(its_timer_stays_at_its_most)
{
    begin();
    body->timer = (Sint16)0xffff;
    step();
    CHECK_INT(TASK_TIMER(body), 0xffff);
}

/* ---- the rings and the puffs
 * ------------------------------------------------------ */

TEST(a_ring_flies_out_every_other_puff_slower)
{
    static const struct {
        void (*ring)(NJS_POINT3 *point, struct task_work *work, Float radius,
                     int count, Float speed);
        struct dust_params *params;
        Float even, even_up, odd, odd_up;
    } cases[] = {
        {small_icicle_ring, &small_icicle_puff, 11.0F, 14.0F, 9.0F, 12.0F},
        {big_icicle_ring, &big_icicle_puff, 12.0F, 19.0F, 10.0F, 16.0F},
        {landing_ring, &landing_puff, 21.0F, 30.0F, 17.0F, 20.0F},
    };
    NJS_POINT3 point = {10.0F, 20.0F, 0.0F};
    int i, k;

    for (i = 0; i < 3; i++) {
        begin();
        body->ang.y = 0x4000; /* x turns to -z */
        roll_all(0.0F);
        cases[i].ring(&point, body, 5.0F, 4, 2.0F);
        CHECK_INT(puff_count, 4);
        for (k = 0; k < 4; k++) {
            Float x = k == 0 ? 1.0F : k == 2 ? -1.0F : 0.0F;
            Float z = k == 1 ? 1.0F : k == 3 ? -1.0F : 0.0F;
            Float out = 2.0F * (k & 1 ? cases[i].odd : cases[i].even);

            CHECK_NEAR(puffs[k].pos.x, 1000.0F + (5.0F * x), 0.01F);
            CHECK_NEAR(puffs[k].pos.y, 20.0F, 0.01F);
            CHECK_NEAR(puffs[k].pos.z, -10.0F + (5.0F * z), 0.01F);
            CHECK_NEAR(puffs[k].speed.x, out * x, 0.02F);
            CHECK_NEAR(puffs[k].speed.y,
                       1.6F * (k & 1 ? cases[i].odd_up : cases[i].even_up),
                       1e-3F);
            CHECK_NEAR(puffs[k].speed.z, out * z, 0.02F);
            CHECK_PTR(ICICLE_PUFF(&puffs[k])->params, cases[i].params);
            CHECK_NEAR(puffs[k].color.a, 0.7F, 1e-5F);
        }
    }
}

static struct particle *make_puff(void)
{
    NJS_VECTOR speed = {10.0F, 1.0F, -20.0F};
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    begin_world();
    icicle_puff_create(&small_icicle_puff, &speed, &pos, -100.0F);
    return &puffs[0];
}

TEST(a_puff_starts_at_a_random_frame_and_turn)
{
    struct particle *puff = make_puff();

    CHECK_PTR(puff->step, icicle_puff_step);
    CHECK_FLOAT(puff->scale, small_icicle_puff.scale);
    CHECK_NEAR(puff->time, 2.0F, 1e-3F);
    CHECK_INT(puff->ang, 0x2000 - 2048);
    CHECK_FLOAT(ICICLE_PUFF(puff)->ground, -95.0F);
    CHECK_FLOAT(puff->color.r, small_icicle_puff.color.r);
    begin_world();
    no_puffs = TRUE;
    icicle_puff_create(&small_icicle_puff, &puff->speed, &puff->pos, 0.0F);
    CHECK_INT(puff_count, 0);
}

TEST(a_puff_slows_grows_and_ends_with_its_frames)
{
    struct dust_params *params = &small_icicle_puff;
    struct particle *puff = make_puff();
    Float keep = 1.0F - params->drag;

    icicle_puff_step(puff, &pool);
    CHECK_INT(puff->frame, 2);
    CHECK_NEAR(puff->speed.x, 10.0F * keep, 1e-4F);
    CHECK_NEAR(puff->speed.y, (1.0F + params->lift) * keep, 1e-4F);
    CHECK_NEAR(puff->speed.z, -20.0F * keep, 1e-4F);
    CHECK_NEAR(puff->pos.x, 1.0F + (10.0F * keep), 1e-4F);
    CHECK_NEAR(puff->pos.y, 2.0F + puff->speed.y, 1e-4F);
    CHECK_NEAR(puff->pos.z, 3.0F - (20.0F * keep), 1e-4F);
    CHECK_NEAR(puff->scale, params->scale + params->growth, 1e-5F);
    CHECK_NEAR(puff->time, 2.0F + (params->rate * (1.0F - (0.125F * 0.6F))),
               1e-4F);
    CHECK_INT(puff->ang, 0x2000 - 2048 - 80);
    puff->ang = 101;
    puff->time = 4.0F;
    puff->pos.y = -200.0F; /* below its ground, falling */
    puff->speed.y = -5.0F;
    icicle_puff_step(puff, &pool);
    CHECK_INT(puff->ang, 181);
    CHECK_NEAR(puff->time, 4.0F + (5.0F * params->rate), 1e-4F);
    puff->time = 4.0F;
    puff->speed.y = 50.0F; /* below it, rising */
    icicle_puff_step(puff, &pool);
    CHECK_NEAR(puff->time, 4.0F + (params->rate * 0.85F), 1e-4F);
    CHECK_INT(puffs_killed, 0);
    puff->time = 16.0F;
    icicle_puff_step(puff, &pool);
    CHECK_INT(puffs_killed, 1);
    CHECK_INT(puff->frame, 15);
}

TEST(only_a_puff_brighter_than_the_game_makes_would_fade)
{
    struct particle *puff = make_puff();

    /* a defect of the game's: the alpha is read as a byte, though the game
     * keeps it from 0 to 1 */
    puff->time = 20.0F;
    puff->color.a = 100.0F;
    icicle_puff_step(puff, &pool);
    CHECK_INT(puffs_killed, 0);
    CHECK_FLOAT(puff->color.a, 80.0F);
    puff->color.a = 32.5F;
    icicle_puff_step(puff, &pool);
    CHECK_INT(puffs_killed, 1);
}

/* ---- the lids
 * ----------------------------------------------------------------------- */

static NJS_MODEL lid_model, broken_model, piece_models[17];
static NJS_OBJECT pieces[17];

static void begin_lid_new(void (*kind)(struct task *task))
{
    NJS_OBJECT *const broken[] = {&futa_l_broken_object, &futa_m_broken_object,
                                  &futa_m2_broken_object};
    int i;

    begin_new(kind);
    memset(&lid_model, 0, sizeof lid_model);
    lid_model.r = 20.0F;
    broken_model.r = 10.0F;
    futa_l_object.model = futa_m_object.model = &lid_model;
    for (i = 0; i < 17; i++) {
        memset(&pieces[i], 0, sizeof pieces[i]);
        pieces[i].model = &piece_models[i];
        piece_models[i].center.x = 2.0F * i;
        pieces[i].pos[1] = 1.0F;
        pieces[i].sibling = i < 16 ? &pieces[i + 1] : NULL;
    }
    for (i = 0; i < 3; i++) {
        broken[i]->model = &broken_model;
        broken[i]->child = &pieces[0];
    }
    memset(&boss_motion, 0, sizeof boss_motion);
    player_motion[0] = &boss_motion; /* player 0's, here */
    hero.pos.x = 1000.0F;
}

static void begin_lid(void (*kind)(struct task *task))
{
    begin_lid_new(kind);
    placed->step(placed);
    fight_log[0] = 0;
    CHECK_PTR(placed->step, futa_run);
}

TEST(each_lid_has_its_models_and_pieces)
{
    static const struct {
        void (*step)(struct task *task);
        NJS_OBJECT *whole, *broken;
        int count;
    } cases[] = {
        {futa_m_step, &futa_m_object, &futa_m_broken_object, 13},
        {futa_m2_step, &futa_m_object, &futa_m2_broken_object, 13},
        {futa_l_step, &futa_l_object, &futa_l_broken_object, 17},
    };
    int i;

    for (i = 0; i < 3; i++) {
        begin_lid(cases[i].step);
        CHECK_PTR(FUTA(body)->futa->whole, cases[i].whole);
        CHECK_PTR(FUTA(body)->futa->broken, cases[i].broken);
        CHECK_INT(FUTA(body)->futa->count, cases[i].count);
        CHECK_PTR(FUTA(body)->futa->pieces, NULL);
        CHECK_NEAR(body->collision->shapes[0].radius, 12.0F, 1e-4F);
        CHECK_PTR(world_object.model, &lid_model);
        CHECK(!(body->flags & WORLD_TESTED));
    }
}

TEST(its_reach_sizes_it_for_the_world)
{
    static const struct {
        Float radius, center;
        Sint32 size;
    } cases[] = {{14.0F, 0.0F, WORLD_SMALL},  {11.0F, 3.0F, WORLD_SMALL},
                 {14.1F, 0.0F, WORLD_MEDIUM}, {80.0F, 4.0F, WORLD_MEDIUM},
                 {80.0F, 4.1F, WORLD_LARGE},  {184.0F, 0.0F, WORLD_LARGE},
                 {184.1F, 0.0F, WORLD_HUGE}};
    int i;

    for (i = 0; i < 7; i++) {
        begin_lid_new(futa_l_step);
        lid_model.r = cases[i].radius;
        lid_model.center.z = -cases[i].center;
        placed->step(placed);
        CHECK_INT(world_flags,
                  cases[i].size | WORLD_MOVES | WORLD_GRIP_LEAST | WORLD_SOLID);
    }
}

TEST(the_world_tests_a_lid_by_a_player_near_its_center)
{
    begin_lid(futa_m_step);
    lid_model.center.x = 5.0F;
    body->pos.x = 100.0F;
    body->pos.y = 8.0F;
    body->ang.y = 0x4000;
    near_player = TRUE;
    step();
    CHECK(body->flags & WORLD_TESTED);
    CHECK_NEAR(range_at.x, 100.0F, 1e-3F);
    CHECK_NEAR(range_at.y, 8.0F, 1e-3F);
    CHECK_NEAR(range_at.z, -5.0F, 1e-3F);
    CHECK_FLOAT(range, 36.0F);
    CHECK_FLOAT(world_object.pos[0], 100.0F);
    CHECK_INT(world_object.ang[1], 0x4000);
    near_player = FALSE;
    step();
    CHECK(!(body->flags & WORLD_TESTED));
    near_player = TRUE;
    step();
    futa_world_move(placed, NULL);
    CHECK(!(body->flags & WORLD_TESTED));
    CHECK_PTR(world_object.model, NULL);
}

TEST(a_large_carried_thing_strikes_it_moving)
{
    static struct task thing;
    static struct task_work thing_body;
    static struct task_motion thing_motion;
    static struct collision_work thing_collision = {.owner = &thing};
    int k;

    /* k: 0 strikes, then one thing amiss at a time */
    for (k = 0; k < 7; k++) {
        begin_lid(futa_m_step);
        thing.work = &thing_body;
        thing.motion = k == 4 ? NULL : &thing_motion;
        thing_body.id = k == 3 ? CARRY_KIND_LARGE + 1 : CARRY_KIND_LARGE;
        memset(&thing_motion.speed, 0, sizeof thing_motion.speed);
        thing_motion.speed.z = k == 5 ? 0.1F : 0.11F;
        body->collision->hit = &thing_collision;
        body->collision->hit_shape = k == 1 ? 0 : 1;
        body->collision->flags = k == 2 ? 0 : COLLISION_HIT;
        editing = k == 6;
        CHECK_INT(futa_struck(placed), k == 0);
    }
}

TEST(big_strikes_it_falling_from_above_or_rising_from_below)
{
    static const struct {
        Float x, y, speed;
        Bool strikes;
    } cases[] = {
        {0.0F, 2.0F, -1.6F, TRUE},   {0.0F, 2.0F, -1.5F, FALSE},
        {0.0F, 2.0F, 1.6F, FALSE},   {0.0F, -2.9F, -1.6F, TRUE},
        {0.0F, -3.0F, 1.6F, TRUE},   {0.0F, -3.0F, 1.5F, FALSE},
        {0.0F, -3.0F, -1.6F, FALSE}, {12.0F, 2.0F, -1.6F, TRUE},
        {12.1F, 2.0F, -1.6F, FALSE}, {0.0F, 8.0F, -1.6F, TRUE},
        {0.0F, 8.1F, -1.6F, FALSE},  {0.0F, -8.1F, 1.6F, FALSE},
    };
    int i;

    for (i = 0; i < 12; i++) {
        begin_lid(futa_m_step);
        character = CHARACTER_BIG;
        hero.pos.x = cases[i].x;
        hero.pos.y = cases[i].y;
        boss_motion.speed.y = cases[i].speed;
        CHECK_INT(futa_struck(placed), cases[i].strikes);
        character = CHARACTER_SONIC;
        CHECK_INT(futa_struck(placed), 0);
    }
}

static void strike(void)
{
    character = CHARACTER_BIG;
    hero.pos.x = hero.pos.y = 0.0F;
    boss_motion.speed.y = -2.0F;
    hit_known = TRUE;
    hit_normal.x = -1.0F;
    hit_normal.y = 0.0F;
    hit_normal.z = 0.5F;
    step();
}

TEST(a_strike_breaks_it_into_pieces_flung_from_the_blow)
{
    struct futa_piece *piece;
    Float length = sqrtf((5.0F * 5.0F) + 0.25F);

    begin_lid(futa_l_step);
    hit_known = FALSE;
    character = CHARACTER_BIG;
    hero.pos.x = hero.pos.y = 0.0F;
    boss_motion.speed.y = -2.0F;
    step(); /* no normal, no break */
    CHECK_INT(body->mode, FUTA_WHOLE);
    strike();
    CHECK_INT(body->mode, FUTA_BREAKING);
    CHECK_LOG("sound e0;");
    CHECK_INT(splashes, 17 + 1);
    piece = &FUTA(body)->futa->pieces[2];
    /* its center 4 out, 5 from the blow's, by a tenth of that of 10 */
    CHECK_NEAR(piece->speed.x, 5.0F * (length / 10.0F) * 0.1F, 1e-4F);
    CHECK_NEAR(piece->speed.y, 0.3F * 1.9F, 1e-4F);
    CHECK_NEAR(piece->speed.z, -0.5F * (length / 10.0F) * 0.1F, 1e-4F);
    CHECK_INT(piece->spin.x, 0);
    CHECK_FLOAT(piece->pos.x, 0.0F);
    CHECK_NEAR(splash_at[2].x, 4.0F, 1e-3F);
    CHECK_NEAR(splash_at[2].y, 1.0F, 1e-3F);
    CHECK_NEAR(splash_speed[2].x, 5.0F * (length / 10.0F) * 0.1F, 1e-3F);
    CHECK_NEAR(splash_speed[2].y, 0.1F, 1e-4F);
    CHECK_NEAR(splash_speed[17].y, 0.07F, 1e-4F);
    /* its shape goes off a step later */
    CHECK(!(body->collision->shapes[0].flags & SHAPE_OFF));
    CHECK_PTR(world_object.model, &broken_model);
    boss_motion.speed.y = 0.0F;
    step();
    CHECK(body->collision->shapes[0].flags & SHAPE_OFF);
    CHECK_INT(splashes, 18);
}

TEST(a_lid_with_fewer_children_breaks_into_those)
{
    begin_lid(futa_m_step);
    pieces[3].sibling = NULL;
    strike();
    CHECK_INT(splashes, 4 + 1);
}

TEST(pieces_spread_as_they_sink_and_slow)
{
    static const struct {
        Float y, share;
    } cases[] = {{1.0F, 0.0F},
                 {0.0F, 0.0F},
                 {-10.0F, 0.5F},
                 {-20.0F, 1.0F},
                 {-50.0F, 1.0F}};
    int i;

    begin_lid(futa_m_step);
    strike();
    boss_motion.speed.y = 0.0F;
    for (i = 0; i < 5; i++) {
        struct futa_piece *piece = &FUTA(body)->futa->pieces[12];

        memset(piece, 0, sizeof *piece);
        piece->pos.y = cases[i].y;
        piece->speed.x = 1.0F;
        piece->speed.y = 0.5F;
        piece->speed.z = -2.0F;
        piece->spin.x = 1000;
        piece->spin.y = -1000;
        piece->spin.z = 0x1000a; /* its low half counts */
        step();
        CHECK_NEAR(piece->pos.x, cases[i].share, 1e-4F);
        CHECK_NEAR(piece->pos.y, cases[i].y + 0.5F, 1e-4F);
        CHECK_NEAR(piece->pos.z, -2.0F * cases[i].share, 1e-4F);
        CHECK_NEAR(piece->speed.x, 0.91F, 1e-4F);
        CHECK_NEAR(piece->speed.y, 0.42F * 0.91F, 1e-4F);
        CHECK_NEAR(piece->speed.z, -1.82F, 1e-4F);
        CHECK_INT(piece->ang.x, 1000);
        CHECK_INT(piece->ang.y, -1000);
        CHECK_NEAR((Float)piece->spin.x, 910.0F, 1.0F);
        CHECK_NEAR((Float)piece->spin.y, -910.0F, 1.0F);
        CHECK_INT(piece->spin.z, 9);
    }
}

TEST(once_every_piece_has_fallen_they_are_freed)
{
    int i, steps;

    begin_lid(futa_m_step);
    strike();
    boss_motion.speed.y = 0.0F;
    for (steps = 0; body->mode == FUTA_BREAKING; steps++) {
        CHECK(steps < 1000);
        CHECK_INT(freed, 0);
        if (steps == 0) {
            CHECK_INT(draws, 1); /* whole, before the blow */
        }
        step();
        CHECK_INT(draws, 1 + 13);
        CHECK_PTR(drawn_model[0], &broken_model);
        CHECK_PTR(drawn_model[13], &piece_models[12]);
    }
    CHECK_INT(freed, 1);
    CHECK_PTR(FUTA(body)->futa->pieces, NULL);
    for (i = 0; i < 3; i++) {
        step();
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn_model[0], &broken_model);
    }
    CHECK_INT(body->mode, FUTA_BROKEN);
    placed->destructor(placed);
    CHECK_INT(freed, 2);
    CHECK_LOG("sound e0;out;");
    CHECK_INT(objects_out, 0);
}

TEST(a_lid_out_of_view_or_left_behind_does_not_draw)
{
    begin_lid(futa_m_step);
    step();
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn_model[0], &lid_model);
    in_view = FALSE;
    step();
    CHECK_INT(draws, 0);
    in_view = TRUE;
    frame_step = 1;
    step();
    CHECK_INT(draws, 0);
    frame_step = 0;
    leaves = TRUE;
    registered = 0;
    step();
    CHECK_INT(draws, 0);
    CHECK_INT(registered, 0);
    placed->draw(placed);
    CHECK_INT(draws, 0);
    begin_lid_new(futa_m_step);
    leaves = TRUE;
    placed->step(placed);
    CHECK_PTR(placed->step, futa_m_step);
}

TEST(a_lid_the_set_editor_holds_stays_out_of_the_world)
{
    begin_lid_new(futa_l_step);
    editing = TRUE;
    placed->step(placed);
    CHECK_PTR(body->collision, NULL);
    CHECK_LOG("");
    step();
    CHECK_INT(draws, 1);
    CHECK_INT(registered, 0);
    placed->destructor(placed);
    CHECK_LOG("");
    CHECK_INT(freed, 1);
}
