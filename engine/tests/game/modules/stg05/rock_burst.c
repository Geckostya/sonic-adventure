/* modules/stg05/rock_burst.c: Red Mountain's two rocks that burst under
 * player 0, their pieces, fragments and dust, and the fling */
#include "check.h"

#include <ninja.h>

#include "stg05/rock_burst.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define PIECES_1 3
#define PUFFS 32
#define ROCK CHILD(0)

static NJS_MATRIX stack[16];
static NJS_OBJECT lent_objects[8];
static NJS_OBJECT rock_1_pieces[PIECES_1];
static NJS_MODEL piece_models[8];
static struct task_work hero, camera;
static struct player hero_state;
static struct particle_pool pool;
static struct particle puffs[PUFFS];
static int puff_count, puffs_killed;
static Bool no_puffs, viewed, stood;
static struct task *stood_on;
static int added, removed, lent, freed, bombs, blasts, trails, models;
static struct dust_params last_trail;
static NJS_MODEL *last_model;
static NJS_POINT3 model_at, model_side;
static int materials, flings, placements_killed;
static NJS_VECTOR flung;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task;

    CHECK_INT(flags, TASK_MOTION | TASK_WORK | TASK_FORCE);
    task = task_create(flags, 1, step);
    if (task) {
        task->parent = parent;
    }
    return task;
}

void task_step_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task &&
            children[i].task.step != task_destroy) {
            STEP_CHILD(i);
        }
    }
}

static struct task *orphaned;

void task_destroy_children(struct task *task)
{
    orphaned = task;
}

struct player *player_get(Uint8 number)
{
    CHECK_INT(number, 0);
    return &hero_state;
}

Bool player_stands_on(Uint8 player, struct task *task)
{
    CHECK_INT(player, 0);
    return stood && task == stood_on;
}

void player_fling(Uint8 player, Float speed, NJS_VECTOR *line)
{
    CHECK_INT(player, 0);
    CHECK_NEAR((line->x * line->x) + (line->y * line->y) + (line->z * line->z),
               1.0F, 1e-3F);
    flung.x = line->x * speed;
    flung.y = line->y * speed;
    flung.z = line->z * speed;
    flings++;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    placements_killed++;
}

NJS_OBJECT *world_object_alloc(void)
{
    CHECK(lent < 8);
    memset(&lent_objects[lent], 0x55, sizeof lent_objects[0]);
    return &lent_objects[lent++];
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK(object >= lent_objects && object < lent_objects + 8);
    freed++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_MEDIUM | WORLD_SOLID);
    CHECK(task != NULL);
    CHECK_PTR(object, &lent_objects[lent - 1]);
    added++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK(task != NULL);
    CHECK(object >= lent_objects && object < lent_objects + 8);
    removed++;
}

struct particle *particle_alloc(struct particle_pool *from,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    struct particle *puff = &puffs[puff_count % PUFFS];

    CHECK_PTR(from, &pool);
    if (no_puffs) {
        return NULL;
    }
    memset(puff, 0x55, sizeof *puff);
    puff->step = step;
    puff_count++;
    return puff;
}

void particle_kill(struct particle *particle)
{
    CHECK_PTR(particle, &puffs[0]);
    puffs_killed++;
}

void dust_create_from(struct dust_params *params)
{
    last_trail = *params;
    trails++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK(pos != NULL);
    CHECK_FLOAT(scale, 2.0F);
    bombs++;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, SE_ROCK_BLAST);
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    CHECK_FLOAT(x, -573.0F);
    CHECK_FLOAT(y, 1134.0F);
    CHECK_FLOAT(z, 0.0F);
    blasts++;
    return 0;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK_FLOAT(radius, 40.0F);
    return viewed;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

/* red goes from 1 to 0 about each piece */
void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    Float wanted = (materials++ & 1) ? 0.0F : 1.0F;

    CHECK_FLOAT(alpha, 1.0F);
    CHECK_FLOAT(red, wanted);
    CHECK_FLOAT(green, wanted);
    CHECK_FLOAT(blue, wanted);
}

void draw_model(NJS_MODEL *model)
{
    last_model = model;
    model_at = placed(0.0F, 0.0F, 0.0F);
    model_side = placed(1.0F, 0.0F, 0.0F);
    models++;
}

static void reset(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&camera, 0, sizeof camera);
    memset(&hero_state, 0, sizeof hero_state);
    memset(piece_models, 0, sizeof piece_models);
    memset(rock_1_pieces, 0, sizeof rock_1_pieces);
    player_work[0] = &hero;
    camera_work = &camera;
    hero.pos.x = -573.0F;
    hero.pos.y = 1134.0F;
    hero_state.consts.gravity = 0.08F;
    hero_state.consts.fall_limit = 3.0F;
    rock_burst_dust_pool.pool = &pool;
    puff_count = puffs_killed = 0;
    no_puffs = viewed = stood = FALSE;
    stood_on = NULL;
    added = removed = lent = freed = bombs = blasts = trails = models = 0;
    materials = flings = placements_killed = 0;
    orphaned = NULL;
}

/* rock which of the two, after its first step */
static void begin(int which)
{
    int i;
    Float *pos;

    reset();
    for (i = 0; i < 8; i++) {
        pos = (Float *)rock_burst_0_pieces[i]->pos;
        pos[0] = 100.0F * (Float)i;
        pos[1] = 20.0F;
        pos[2] = 30.0F;
        rock_burst_0_pieces[i]->model = &piece_models[i];
        piece_models[i].center.x = 1.0F;
        piece_models[i].center.y = 2.0F;
        piece_models[i].center.z = 3.0F;
        piece_models[i].r = 15.0F;
    }
    for (i = 0; i < PIECES_1; i++) {
        rock_1_pieces[i].model = &piece_models[i];
        rock_1_pieces[i].sibling =
            i + 1 < PIECES_1 ? &rock_1_pieces[i + 1] : NULL;
    }
    rock_burst_1_object.child = rock_1_pieces;
    rock_burst_create();
    CHECK_INT(made, 2);
    if (which) {
        children[0] = children[1];
        children[0].task.work = &children[0].body.work;
    }
    memset(&children[1], 0, sizeof children[1]);
    made = 1;
    STEP_CHILD(0);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* player 0 stands on the first piece until the rock bursts */
static int stand(void)
{
    int count = 0;

    stood = TRUE;
    stood_on = &children[1].task;
    while (!(ROCK->flags & ROCK_BURST)) {
        STEP_CHILD(0);
        CHECK(++count < 100);
    }
    return count;
}

/* ---- the rocks ----------------------------------------------------------- */

TEST(a_rock_sets_up_its_pieces)
{
    int which, i;

    for (which = 0; which < 2; which++) {
        begin(which);
        CHECK_INT(ROCK->mode, ROCK_HOLD);
        CHECK_FLOAT(ROCK->pos.x, -573.0F);
        CHECK_FLOAT(ROCK->pos.y, 1134.0F);
        CHECK_FLOAT(ROCK->pos.z, 0.0F);
        CHECK_INT(made, 1 + (which ? PIECES_1 : 8));
        CHECK_INT(added, made - 1); /* they've stepped already */
        for (i = 1; i < made; i++) {
            CHECK_PTR(PIECE(CHILD(i))->from, which
                                                 ? &rock_1_pieces[i - 1]
                                                 : rock_burst_0_pieces[i - 1]);
            CHECK_INT(CHILD(i)->ang.y, which ? 0x8000 : 0);
        }
        children[0].task.destructor(&children[0].task);
        CHECK_PTR(orphaned, &children[0].task);
    }
}

TEST(a_rock_sets_up_without_room_for_pieces)
{
    int which;

    for (which = 0; which < 2; which++) {
        reset();
        rock_burst_1_object.child = rock_1_pieces;
        rock_burst_create();
        no_tasks = TRUE;
        STEP_CHILD(which);
        CHECK_INT(CHILD(which)->mode, ROCK_HOLD);
        CHECK_INT(made, 2);
    }
}

TEST(a_rock_bursts_after_player_0_stands_for_20_steps)
{
    int which;

    for (which = 0; which < 2; which++) {
        begin(which);
        CHECK_INT(stand(), 22);
        CHECK_INT(blasts, 1);
        CHECK_INT(bombs, which ? 5 : 4);
        CHECK_INT(made, 1 + (which ? PIECES_1 + 80 : 8 + 64));
        CHECK_INT(ROCK->mode, ROCK_FLING);
        CHECK_INT(CHILD(1)->mode, PIECE_FLY);
        CHECK_INT(flings, 0);
        run(1);
        CHECK_INT(flings, 1);
        CHECK_INT(ROCK->mode, ROCK_DONE);
        CHECK(TASK_TIMER(CHILD(1)) == 1);
        run(1);
        CHECK(children[0].task.step == task_destroy_children);
        CHECK(TASK_TIMER(CHILD(1)) == 1);
    }
}

TEST(stepping_off_starts_the_count_again)
{
    int which;

    for (which = 0; which < 2; which++) {
        begin(which);
        stood_on = &children[1].task;
        stood = TRUE;
        run(20);
        stood = FALSE;
        run(2);
        CHECK_INT(TASK_TIMER(ROCK), 0);
        CHECK_INT(blasts, 0);
        CHECK_INT(stand(), 22);
    }
}

TEST(a_rock_waits_for_player_0_within_1000)
{
    int which;

    for (which = 0; which < 2; which++) {
        begin(which);
        viewed = TRUE;
        hero.pos.x -= 1001.0F;
        run(2);
        CHECK_INT(models, 0);
        CHECK_INT(puff_count, 0);
        hero.pos.x += 2.0F;
        run(2);
        CHECK_INT(models, 2 * (made - 1));
        /* spots that start at 0, and rock 0's at 15 */
        CHECK_INT(puff_count, which ? 1 : 2);
    }
}

TEST(ex_rock_kills_itself)
{
    reset();
    task_create(TASK_WORK, 3, ex_rock_step);
    STEP_CHILD(0);
    CHECK_INT(placements_killed, 1);
}

/* ---- the pieces ---------------------------------------------------------- */

TEST(a_piece_stands_solid_where_its_model_does)
{
    const NJS_OBJECT *world = &lent_objects[2];

    begin(0);
    CHECK_PTR(PIECE(CHILD(3))->world, world);
    CHECK_PTR(world->model, &piece_models[2]);
    CHECK_INT(world->evalflags, NJD_EVAL_BREAK);
    CHECK_FLOAT(world->pos[0], 200.0F);
    CHECK_FLOAT(world->pos[1], 20.0F);
    CHECK_FLOAT(world->pos[2], 30.0F);
    CHECK_FLOAT(world->scl[0], 1.0F);
    CHECK_FLOAT(world->scl[2], 1.0F);
    CHECK_INT(world->ang[1], 0);
    CHECK_PTR(world->child, NULL);
    CHECK_PTR(world->sibling, NULL);
    CHECK_AT(CHILD(3)->pos, 200.0F, 20.0F, 30.0F);
    CHECK_AT(PIECE_MOTION(&children[3].task)->center, 201.0F, 22.0F, 33.0F);
    children[3].task.destructor(&children[3].task);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
}

TEST(a_piece_is_tested_while_player_0_is_near_it)
{
    begin(0);
    ROCK->pos = CHILD(3)->pos; /* so that the rock steps them */
    hero.pos.x = 201.0F;
    hero.pos.y = 22.0F;
    hero.pos.z = 33.0F + 24.9F;
    run(1);
    CHECK(CHILD(3)->flags & WORLD_TESTED);
    CHECK(!(CHILD(2)->flags & WORLD_TESTED));
    hero.pos.z = 33.0F + 25.1F;
    run(1);
    CHECK(!(CHILD(3)->flags & WORLD_TESTED));
}

TEST(a_piece_flies_off_along_its_turn)
{
    int which;

    for (which = 0; which < 2; which++) {
        Float way = which ? -1.0F : 1.0F;
        Float x;
        struct rock_burst_piece_motion *motion;

        begin(which);
        stand();
        motion = PIECE_MOTION(&children[1].task);
        x = CHILD(1)->pos.x;
        CHECK_NEAR(motion->speed.x, way * 4.25F, 1e-3F);
        CHECK_NEAR(motion->speed.y, 2.0F, 1e-3F);
        CHECK_NEAR(motion->speed.z, 0.0F, 1e-3F);
        CHECK_INT(removed, made - 1 - (which ? 80 : 64));
        CHECK_INT(freed, removed);
        CHECK_PTR(PIECE(CHILD(1))->world, NULL);
        STEP_CHILD(1);
        CHECK_NEAR(motion->speed.x, way * 3.995F, 1e-3F);
        CHECK_NEAR(motion->speed.y, 1.78F, 1e-3F);
        CHECK_NEAR(CHILD(1)->pos.x, x + (way * 3.995F), 1e-2F);
        children[1].task.destructor(&children[1].task);
        CHECK_INT(freed, removed);
    }
}

TEST(a_piece_flies_for_200_steps)
{
    int count;

    begin(0);
    stand();
    viewed = TRUE;
    for (count = 0; killed == 0; count++) {
        CHECK(count < 300);
        STEP_CHILD(1);
    }
    CHECK_INT(count, 201);
    CHECK_INT(models, 200);
}

TEST(a_piece_draws_its_model_in_white)
{
    begin(0);
    viewed = TRUE;
    STEP_CHILD(3);
    CHECK_INT(models, 1);
    CHECK_INT(materials, 2);
    CHECK_PTR(last_model, &piece_models[2]);
    CHECK_AT(model_at, 200.0F, 20.0F, 30.0F);
    CHECK_AT(model_side, 201.0F, 20.0F, 30.0F);
    CHILD(3)->ang.z = 0x4000;
    children[3].task.draw(&children[3].task);
    CHECK_AT(model_side, 200.0F, 21.0F, 30.0F);
}

/* ---- the fragments ------------------------------------------------------- */

TEST(a_spot_throws_sixteen_fragments_toward_the_camera)
{
    static struct rock_burst_spot spot = {{10.0F, 20.0F, 30.0F}, 0, 0};
    int i;

    reset();
    camera.pos.x = 10.0F;
    camera.pos.z = 500.0F;
    rock_burst_blast_spots(&spot, 1);
    CHECK_INT(made, 16);
    CHECK_INT(bombs, 1);
    for (i = 0; i < 16; i++) {
        CHECK_AT(CHILD(i)->pos, 10.0F, 20.0F, 30.0F);
        CHECK_NEAR(CHILD(i)->scl.x, 0.2F, 1e-5F);
        CHECK_NEAR(FRAGMENT_MOTION(&children[i].task)->speed.y, 2.8284F, 1e-3F);
        CHECK_INT(FRAGMENT_MOTION(&children[i].task)->spin.x, 0);
        CHECK_INT(FRAGMENT_MOTION(&children[i].task)->spin.z, 0);
    }
    CHECK_AT(FRAGMENT_MOTION(&children[0].task)->speed, -2.0F, 2.8284F, 2.0F);
    CHECK_AT(FRAGMENT_MOTION(&children[8].task)->speed, 0.0F, 2.8284F, 2.8284F);
    reset();
    no_tasks = TRUE;
    rock_burst_blast_spots(&spot, 1);
    CHECK_INT(made, 0);
}

TEST(a_fragments_throw_is_random)
{
    static struct rock_burst_spot spot = {{0.0F, 0.0F, 0.0F}, 0, 0};

    reset();
    camera.pos.z = 500.0F;
    roll_all(0.0F);
    rock_burst_blast_spots(&spot, 1);
    /* 2 fast, 22.5 degrees up, and 22.5 round from the middle */
    CHECK_AT(FRAGMENT_MOTION(&children[8].task)->speed, 0.70711F, 0.76537F,
             1.70711F);
    CHECK_NEAR(CHILD(8)->scl.x, 0.1F, 1e-5F);
    CHECK_INT(FRAGMENT_MOTION(&children[8].task)->spin.x, -0x800);
    CHECK_INT(FRAGMENT_MOTION(&children[8].task)->spin.z, -0x800);
}

/* one fragment at speed.y, 2 along x */
static struct rock_burst_fragment_motion *fragment(Float speed)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR way = {2.0F, 0.0F, 0.0F};

    reset();
    way.y = speed;
    rock_burst_fragment_create(&pos, &way, 0.5F);
    return FRAGMENT_MOTION(&children[0].task);
}

TEST(a_fragment_falls_slowing_for_61_steps)
{
    struct rock_burst_fragment_motion *motion = fragment(1.0F);
    int count;

    motion->spin.x = 100;
    motion->spin.z = -50;
    run(1);
    CHECK_INT(ROCK->mode, FRAGMENT_FALL);
    CHECK_NEAR(motion->speed.x, 1.94F, 1e-5F);
    CHECK_NEAR(motion->speed.y, 0.87F, 1e-5F);
    CHECK_AT(ROCK->pos, 2.94F, 2.87F, 3.0F);
    CHECK_INT(ROCK->ang.x, 100);
    CHECK_INT(ROCK->ang.z, -50);
    for (count = 1; killed == 0; count++) {
        CHECK(count < 100);
        run(1);
    }
    CHECK_INT(count, 62);
    CHECK_INT(ROCK->ang.x, 6100);
}

TEST(a_dropping_fragment_trails_dust)
{
    struct rock_burst_fragment_motion *motion = fragment(-1.0F);

    run(1);
    CHECK_INT(trails, 0); /* on a count of 0, or 16 */
    motion->speed.x = 4.0F;
    motion->speed.y = -2.0F;
    motion->speed.z = 6.0F;
    ROCK->pos.x = 9.0F;
    run(1);
    CHECK_INT(trails, 1);
    CHECK_FLOAT(last_trail.pos.x, 9.0F);
    CHECK_FLOAT(last_trail.speed.x, 2.0F);
    CHECK_FLOAT(last_trail.speed.y, -1.0F);
    CHECK_FLOAT(last_trail.speed.z, 3.0F);
    run(14);
    CHECK_INT(trails, 15);
    run(1);
    CHECK_INT(trails, 15);
    motion->speed.y = 5.0F;
    run(1);
    CHECK_INT(trails, 15);
}

TEST(a_fragment_draws_turned_and_scaled)
{
    fragment(0.0F);
    viewed = TRUE;
    ROCK->ang.z = 0x4000;
    rock_burst_fragment_draw(&children[0].task);
    CHECK_PTR(last_model, rubble_4_object.model);
    CHECK_AT(model_at, 1.0F, 2.0F, 3.0F);
    CHECK_AT(model_side, 1.0F, 2.5F, 3.0F);
    viewed = FALSE;
    rock_burst_fragment_draw(&children[0].task);
    CHECK_INT(models, 1);
}

/* ---- the dust ------------------------------------------------------------ */

TEST(a_spot_puffs_ten_times_in_102_steps)
{
    static struct rock_burst_spot spot = {{10.0F, 20.0F, 30.0F}, 70, 0};
    int i, first = 0;

    reset();
    rock_burst_reset_spots(&spot, 1);
    CHECK_INT(spot.timer, 70);
    for (i = 1; i <= 102; i++) {
        rock_burst_puff_spots(&spot, 1);
        if (puff_count && !first) {
            first = i;
        }
    }
    CHECK_INT(first, 34);
    CHECK_INT(puff_count, 10);
    CHECK_INT(spot.timer, 70);
    CHECK_AT(puffs[0].pos, 10.0F, 20.0F, 30.0F);
    CHECK_FLOAT(puffs[0].speed.x, 0.0F);
    CHECK_NEAR(puffs[0].speed.y, 2.55F, 1e-5F);
    CHECK_FLOAT(puffs[0].speed.z, 0.0F);
    CHECK_NEAR(puffs[0].scale, 0.315F, 1e-5F);
    CHECK_FLOAT(puffs[0].time, 0.0F);
    CHECK_NEAR(puffs[0].ang, 0x8000, 1.0F);
    CHECK_FLOAT(puffs[0].color.r, 1.0F);
    CHECK_FLOAT(puffs[0].color.g, 0.3F);
    no_puffs = TRUE;
    spot.timer = 1;
    rock_burst_puff_spots(&spot, 1);
    CHECK_INT(spot.timer, 2);
}

TEST(a_puff_whitens_grows_and_slows_for_16_steps)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {1.0F, 2.0F, 3.0F};
    int count;

    reset();
    rock_burst_dust_create(&pos, &speed, 1.0F);
    puffs[0].step(&puffs[0], &pool);
    CHECK_INT(puffs[0].frame, 0);
    CHECK_FLOAT(puffs[0].time, 0.5F);
    CHECK_NEAR(puffs[0].scale, 0.23F, 1e-5F);
    CHECK_NEAR(puffs[0].color.g, 0.37F, 1e-5F);
    CHECK_NEAR(puffs[0].color.b, 0.37F, 1e-5F);
    CHECK_FLOAT(puffs[0].color.r, 1.0F);
    CHECK_NEAR(puffs[0].speed.x, 0.94F, 1e-5F);
    CHECK_NEAR(puffs[0].speed.y, 1.905F, 1e-5F);
    CHECK_NEAR(puffs[0].speed.z, 2.82F, 1e-5F);
    CHECK_AT(puffs[0].pos, 1.94F, 3.905F, 5.82F);
    puffs[0].color.g = 1.0F;
    puffs[0].color.b = 0.5F;
    for (count = 1; puffs_killed == 0; count++) {
        CHECK(count < 100);
        puffs[0].step(&puffs[0], &pool);
    }
    CHECK_INT(count, 17);
    CHECK_INT(puffs[0].frame, 7);
    CHECK_FLOAT(puffs[0].color.g, 1.0F);
    CHECK_FLOAT(puffs[0].color.b, 0.5F);
}

/* ---- the fling ----------------------------------------------------------- */

TEST(a_fling_reaches_its_mark_under_gravity)
{
    int which;

    for (which = 0; which < 2; which++) {
        reset();
        hero.pos.x = 100.0F;
        hero.pos.y = 10.0F;
        hero.pos.z = 200.0F;
        /* 300 and 400 across, or 100 steps, and 50 up */
        if (which) {
            rock_burst_1_throw(400.0F, 60.0F, 600.0F);
        } else {
            rock_burst_0_throw(400.0F, 60.0F, 600.0F);
        }
        CHECK_NEAR(flung.x, 3.0F, 1e-3F);
        CHECK_NEAR(flung.z, 4.0F, 1e-3F);
        CHECK_NEAR(flung.y, 0.5F + 4.0F, 1e-3F);
    }
}

TEST(from_above_rock_0s_fling_allows_for_the_fall_limit)
{
    reset();
    hero.pos.x = 100.0F;
    hero.pos.y = 61.0F;
    hero.pos.z = 200.0F;
    rock_burst_0_throw(400.0F, 60.0F, 600.0F);
    CHECK_NEAR(flung.x, 3.0F, 1e-3F);
    CHECK_NEAR(flung.y, 8.0F - 1.5F, 1e-3F); /* 100 of gravity, less half it */
    rock_burst_0_throw(400.0F, -500.0F, 600.0F);
    CHECK_NEAR(flung.y, 6.5F, 1e-3F); /* the height is nothing */
    rock_burst_1_throw(400.0F, -39.0F, 600.0F);
    CHECK_NEAR(flung.y, 3.0F, 1e-3F);
}

TEST(each_rock_flings_toward_its_own_mark)
{
    begin(0);
    hero.pos.x = -931.0F + 300.0F;
    hero.pos.z = -933.0F + 400.0F;
    ROCK->mode = ROCK_FLING;
    run(1);
    CHECK_NEAR(flung.x, -3.0F, 1e-3F);
    CHECK_NEAR(flung.z, -4.0F, 1e-3F);
    begin(1);
    hero.pos.x = -800.0F - 300.0F;
    hero.pos.y = 1120.0F;
    hero.pos.z = -125.0F + 400.0F;
    ROCK->mode = ROCK_FLING;
    run(1);
    CHECK_NEAR(flung.x, 3.0F, 1e-3F);
    CHECK_NEAR(flung.y, 4.0F, 1e-3F);
    CHECK_NEAR(flung.z, -4.0F, 1e-3F);
}
