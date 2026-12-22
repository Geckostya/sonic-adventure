/* src/object/bridge.c: a rope bridge of six planks, 100 long */
#include <stdlib.h>

/* rand gives what the test sets */
static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#define rand test_rand
#include "object/bridge.c"
#undef rand

#include "fakes/xmtrx.h"

#define PLANKS 6
#define DRAWS 64

static struct task task;
static struct task_work work, player;
static struct task_force force;
static NJS_MODEL model, post, rope, plank;
static NJS_POINT3 points[PLANKS * 4];
static struct bridge_params params;
static struct bridge_parts parts;
static NJS_TEXLIST texlist;
static NJS_OBJECT world_object;
static NJS_MATRIX stack[8];
static struct drawn {
    const NJS_MODEL *model;
    NJS_POINT3 at;
    NJS_VECTOR x, y, z; /* where its axes point */
} drawn[DRAWS];
static int draws, blocks, added, removed, freed, leaves, kills;
static int is_near;
static Float near_range;
static NJS_TEXLIST *texlist_set;

void draw_model(NJS_MODEL *of)
{
    struct drawn *draw = &drawn[draws++];
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};
    NJS_VECTOR y = {0.0F, 1.0F, 0.0F};
    NJS_VECTOR z = {0.0F, 0.0F, 1.0F};

    CHECK(draws <= DRAWS);
    draw->model = of;
    njCalcPoint(NULL, &zero, &draw->at);
    njCalcVector(NULL, &x, &draw->x);
    njCalcVector(NULL, &y, &draw->y);
    njCalcVector(NULL, &z, &draw->z);
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist_set = list;
    return 1;
}

void *heap_alloc(int size)
{
    void *block = malloc((size_t)size);

    memset(block, 0xff, (size_t)size);
    blocks++;
    return block;
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_object, 0xff, sizeof world_object);
    return &world_object;
}

void world_add(Sint32 flags, struct task *owner, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_LARGE | WORLD_TURNED | WORLD_MOVES);
    CHECK_PTR(owner, &task);
    CHECK_PTR(object, &world_object);
    added++;
}

void world_remove(struct task *owner, NJS_OBJECT *object)
{
    CHECK_PTR(owner, &task);
    CHECK_PTR(object, &world_object);
    removed++;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_object);
    freed++;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &work.pos);
    near_range = radius;
    return is_near;
}

Bool placement_try_leave_by(struct task *left, Float range)
{
    CHECK_PTR(left, &task);
    CHECK_FLOAT(range, 4000000.0F);
    leaves++;
    return FALSE;
}

void task_kill(struct task *dead)
{
    kills++;
}

Float njFraction(Float n)
{
    return n - floorf(n);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.02F);
    CHECK_NEAR(point->y, y, 0.02F);
    CHECK_NEAR(point->z, z, 0.02F);
}

/* planks at 0, 20 to 100 along x and at y 50, with feet 10 to each side.
 * the first and last pairs' corners run the other way round */
static void setup(void)
{
    int i, j;

    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    memset(&player, 0, sizeof player);
    memset(&force, 0xff, sizeof force);
    memset(&parts, 0, sizeof parts);
    task.work = &work;
    task.force = &force;
    player_work[0] = &player;
    for (i = 0; i < PLANKS; i++) {
        for (j = 0; j < 4; j++) {
            points[(i * 4) + j].x = (Float)i * 20.0F;
            points[(i * 4) + j].y = 50.0F;
            points[(i * 4) + j].z = 0.0F;
        }
    }
    for (j = 0; j < 4; j++) {
        parts.first[0][j] = (Sint16)(3 - j);
        parts.first[1][j] = (Sint16)(7 - j);
        parts.middle[j] = (Sint16)j;
        parts.last[0][j] = (Sint16)(19 - j);
        parts.last[1][j] = (Sint16)(23 - j);
    }
    model.points = points;
    model.nbPoint = PLANKS * 4;
    model.r = 60.0F;
    parts.box[0].min = 0.0F;
    parts.box[0].max = 100.0F;
    parts.box[1].min = 40.0F;
    parts.box[1].max = 60.0F;
    parts.box[2].min = -10.0F;
    parts.box[2].max = 10.0F;
    parts.length = 100.0F;
    parts.scale = 2.0F;
    parts.texlist = &texlist;
    parts.model = &model;
    parts.post = &post;
    parts.rope = &rope;
    parts.plank = &plank;
    params.width = 10.0F;
    parts.params = &params;
    BRIDGE_VARS(&work)->parts = &parts;
    work.pos.x = 1000.0F;
    work.ang.x = 3;
    work.ang.y = 0x4000; /* along -z */
    work.ang.z = 5;
    draws = blocks = added = removed = freed = leaves = kills = 0;
    is_near = 0;
    edit_mode = 0;
    next_random = 0;
    njInitMatrix(stack, 8, 0);
}

static struct bridge_plank *setup_bridge(void)
{
    setup();
    bridge_init(&task);
    return BRIDGE_VARS(&work)->planks;
}

TEST(a_bridges_start)
{
    struct bridge_plank *planks = setup_bridge();
    int i, j;

    CHECK_INT(BRIDGE_PLANK_COUNT(&work), PLANKS);
    CHECK_INT(added, 1);
    CHECK_INT(blocks, 3);
    CHECK_INT(work.ang.z, 0);
    CHECK_FLOAT(force.speed.x, 0.0F);
    CHECK_FLOAT(force.speed.y, 0.0F);
    CHECK_FLOAT(force.speed.z, 0.0F);
    CHECK_INT(force.turn.x, 0);
    CHECK_INT(force.turn.y, 0);
    CHECK_INT(force.turn.z, 0);
    CHECK_FLOAT(world_object.pos[0], 1000.0F);
    CHECK_FLOAT(world_object.pos[1], 0.0F);
    CHECK_FLOAT(world_object.pos[2], 0.0F);
    CHECK_INT(world_object.ang[0], 0);
    CHECK_INT(world_object.ang[1], 0x4000);
    CHECK_INT(world_object.ang[2], 0);
    for (i = 0; i < 3; i++) {
        CHECK_FLOAT(world_object.scl[i], 1.0F);
    }
    CHECK(world_object.model != &model);
    CHECK(world_object.model->points != points);
    CHECK_MEM(world_object.model->points, points, sizeof points);
    CHECK_FLOAT(world_object.model->r, 60.0F);
    for (i = 0; i < PLANKS; i++) {
        /* the middle planks are 2 and 3 */
        Bool turned = i < 2 || i > 3;

        for (j = 0; j < 4; j++) {
            CHECK_INT(planks[i].corner[j], (i * 4) + (turned ? 3 - j : j));
        }
        CHECK_INT(planks[i].fixed, i == 0 || i == PLANKS - 1);
        CHECK_FLOAT(planks[i].height, 50.0F);
        CHECK_FLOAT(planks[i].speed, 0.0F);
        CHECK_FLOAT(planks[i].force, 0.0F);
        CHECK_FLOAT(planks[i].torque, 0.0F);
        CHECK_FLOAT(planks[i].tilt, 0.0F);
        CHECK_FLOAT(planks[i].spin, 0.0F);
    }
    /* the posts shorten toward the middle, by the sine of 36 and 72 */
    CHECK_NEAR(planks[0].post, 33.0F, 0.01F);
    CHECK_NEAR(planks[1].post, 33.0F - (24.0F * 0.58779F), 0.01F);
    CHECK_NEAR(planks[2].post, 33.0F - (24.0F * 0.95106F), 0.01F);
    CHECK_NEAR(planks[3].post, 33.0F - (24.0F * 0.95106F), 0.01F);
    CHECK_NEAR(planks[5].post, 33.0F, 0.01F);
    CHECK_PTR(parts.params, &params);
    task.destructor(&task);
    CHECK_INT(blocks, 0);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    CHECK_PTR(BRIDGE_VARS(&work)->object, NULL);
    CHECK_PTR(BRIDGE_VARS(&work)->planks, NULL);
    task.destructor(&task);
    CHECK_INT(freed, 1);
}

TEST(a_bridge_with_no_params_takes_the_defaults)
{
    setup();
    parts.params = NULL;
    bridge_init(&task);
    CHECK_PTR(parts.params, &bridge_default_params);
    CHECK_FLOAT(parts.params->width, 17.5F);
}

/* one step from planks of any height, tilt and speed, against the sum of
 * the pulls on each */
TEST(planks_pull_their_neighbors)
{
    static const Float heights[PLANKS] = {50.0F, 49.9F,  50.1F,
                                          50.0F, 49.95F, 50.0F};
    static const Float tilts[PLANKS] = {0.0F, 1.0F, 3.0F, -2.0F, 0.5F, 0.0F};
    struct bridge_plank *planks = setup_bridge();
    int i;

    for (i = 0; i < PLANKS; i++) {
        planks[i].height = heights[i];
        planks[i].tilt = tilts[i];
        planks[i].speed = 0.5F;
        planks[i].spin = 2.0F;
        planks[i].force = 0.25F;
        planks[i].torque = -0.5F;
    }
    bridge_swing(&work);
    for (i = 0; i < PLANKS; i++) {
        double pull, turn, speed, spin;

        CHECK_FLOAT(planks[i].force, 0.0F);
        CHECK_FLOAT(planks[i].torque, 0.0F);
        if (i == 0 || i == PLANKS - 1) {
            CHECK_FLOAT(planks[i].height, 50.0F);
            CHECK_FLOAT(planks[i].tilt, 0.0F);
            CHECK_FLOAT(planks[i].speed, 0.5F);
            continue;
        }
        pull =
            0.25 - 0.6 +
            ((heights[i - 1] - heights[i]) * (i == 1 ? 32.0 : 16.0)) +
            ((heights[i + 1] - heights[i]) * (i == PLANKS - 2 ? 32.0 : 16.0));
        turn = -0.5 + ((tilts[i - 1] + tilts[i + 1] - (2.0 * tilts[i])) * 11.5);
        speed = 0.5 + (pull / 22.5) - (0.5 * 0.04);
        spin = 2.0 + (turn * 0.04) - (2.0 * 0.0065);
        CHECK_NEAR(planks[i].speed, speed, 0.0001F);
        CHECK_NEAR(planks[i].height, heights[i] + speed, 0.0001F);
        CHECK_NEAR(planks[i].spin, spin, 0.0001F);
        CHECK_NEAR(planks[i].tilt, tilts[i] + spin, 0.0001F);
    }
}

TEST(a_plank_falls_no_faster_than_its_limit)
{
    struct bridge_plank *planks = setup_bridge();

    planks[2].force = -100.0F;
    planks[3].force = 100.0F;
    bridge_swing(&work);
    CHECK_FLOAT(planks[2].speed, -1.3F);
    CHECK_FLOAT(planks[2].height, 48.7F);
    CHECK(planks[3].speed > 4.0F); /* up it has none */
}

TEST(a_bridge_comes_to_rest_sagging_evenly)
{
    struct bridge_plank *planks = setup_bridge();
    int i;

    for (i = 0; i < 2000; i++) {
        bridge_swing(&work);
    }
    CHECK_NEAR(planks[1].speed, 0.0F, 0.0001F);
    CHECK_NEAR(planks[1].height, planks[4].height, 0.001F);
    CHECK_NEAR(planks[2].height, planks[3].height, 0.001F);
    CHECK(planks[1].height < 50.0F);
    CHECK(planks[2].height < planks[1].height);
    CHECK_FLOAT(planks[2].tilt, 0.0F);
}

/* where the player stands: along the bridge, which lies along -z */
static void stand(Float along, Float height, Float across)
{
    player.pos.x = work.pos.x + across;
    player.pos.y = work.pos.y + height;
    player.pos.z = work.pos.z - along;
    player.flags = PLAYER_ON_LAND;
}

TEST(the_player_weighs_on_the_planks_round_it)
{
    struct bridge_plank *planks = setup_bridge();

    stand(45.0F, 50.0F, 5.0F); /* a quarter of the way from 2 to 3 */
    bridge_weigh_player(&work);
    CHECK_NEAR(work.scl.x, 45.0F, 0.01F);
    CHECK_NEAR(work.scl.z, 5.0F, 0.01F);
    CHECK_NEAR(planks[2].force, 0.75F * -20.4F, 0.02F);
    CHECK_NEAR(planks[3].force, 0.25F * -20.4F, 0.02F);
    CHECK_FLOAT(planks[1].force, 0.0F);
    CHECK_FLOAT(planks[4].force, 0.0F);
    /* the side it stands on goes down */
    CHECK_NEAR(planks[2].torque, 0.75F * 20.4F * 0.3F, 0.02F);
    CHECK_NEAR(planks[3].torque, 0.25F * 20.4F * 0.3F, 0.02F);
    bridge_weigh(&work, 100.0F, 0.0F); /* at the last plank: nothing */
    CHECK_FLOAT(planks[5].force, 0.0F);
    bridge_weigh(&work, 99.0F, 0.0F);
    CHECK(planks[5].force < -19.0F);
}

TEST(the_steps_on_the_bridge_count_to_eleven)
{
    int i;

    setup_bridge();
    for (i = 1; i <= 11; i++) {
        stand(45.0F, 50.0F, 5.0F);
        bridge_weigh_player(&work);
        CHECK_INT(work.tick, i);
    }
    bridge_weigh_player(&work);
    CHECK_INT(work.tick, 0);
    bridge_weigh_player(&work);
    CHECK_INT(work.tick, 1);
    player.flags = 0;
    bridge_weigh_player(&work);
    CHECK_INT(work.tick, 0);
}

TEST(off_the_bridges_box_nothing_weighs)
{
    static const Float places[][4] = {
        {1.0F, 50.0F, 0.0F, 1.0F},    {99.0F, 50.0F, 0.0F, 1.0F},
        {50.0F, 41.0F, 0.0F, 1.0F},   {50.0F, 59.0F, 0.0F, 1.0F},
        {50.0F, 50.0F, -9.0F, 1.0F},  {50.0F, 50.0F, 9.0F, 1.0F},
        {-1.0F, 50.0F, 0.0F, 0.0F},   {101.0F, 50.0F, 0.0F, 0.0F},
        {50.0F, 39.0F, 0.0F, 0.0F},   {50.0F, 61.0F, 0.0F, 0.0F},
        {50.0F, 50.0F, -11.0F, 0.0F}, {50.0F, 50.0F, 11.0F, 0.0F},
        {50.0F, 40.0F, 0.0F, 0.0F},   {50.0F, 60.0F, 0.0F, 0.0F},
    };
    int i;

    setup_bridge();
    for (i = 0; i < 14; i++) {
        stand(places[i][0], places[i][1], places[i][2]);
        work.tick = 5;
        bridge_weigh_player(&work);
        CHECK_INT(work.tick, places[i][3] != 0.0F ? 6 : 0);
    }
}

/* its edges are outside the box */
TEST(on_the_bridge_is_inside_its_box)
{
    static const NJS_VECTOR edges[6] = {
        {0.0F, 50.0F, 0.0F},  {100.0F, 50.0F, 0.0F},  {50.0F, 40.0F, 0.0F},
        {50.0F, 60.0F, 0.0F}, {50.0F, 50.0F, -10.0F}, {50.0F, 50.0F, 10.0F}};
    NJS_VECTOR at = {50.0F, 50.0F, 0.0F};
    int i;

    setup_bridge();
    player.flags = PLAYER_ON_LAND;
    CHECK_INT(bridge_player_on(&work, &at), 1);
    for (i = 0; i < 6; i++) {
        at = edges[i];
        CHECK_INT(bridge_player_on(&work, &at), 0);
    }
}

TEST(the_players_place_is_from_the_bridges)
{
    NJS_VECTOR at;

    setup_bridge();
    work.pos.y = 300.0F;
    work.pos.z = -70.0F;
    stand(45.0F, 50.0F, 5.0F);
    bridge_player_pos(&work, &at);
    CHECK_NEAR(at.x, 45.0F, 0.01F);
    CHECK_NEAR(at.y, 50.0F, 0.01F);
    CHECK_NEAR(at.z, 5.0F, 0.01F);
}

TEST(the_models_points_follow_the_planks)
{
    struct bridge_plank *planks = setup_bridge();
    NJS_POINT3 *moved = world_object.model->points;

    planks[2].height = 40.0F;
    planks[2].tilt = 30.0F;
    planks[2].post = 7.0F;
    planks[5].height = 60.0F;
    bridge_move_points(&work);
    check_point(&moved[8 + CORNER_FOOT_PLUS_Z], 40.0F, 35.0F, 8.66F);
    check_point(&moved[8 + CORNER_FOOT_MINUS_Z], 40.0F, 45.0F, -8.66F);
    check_point(&moved[8 + CORNER_TOP_PLUS_Z], 40.0F, 42.0F, 8.66F);
    check_point(&moved[8 + CORNER_TOP_MINUS_Z], 40.0F, 52.0F, -8.66F);
    check_point(&moved[planks[5].corner[CORNER_FOOT_PLUS_Z]], 100.0F, 60.0F,
                10.0F);
    check_point(&moved[planks[5].corner[CORNER_TOP_MINUS_Z]], 100.0F, 93.0F,
                -10.0F);
    CHECK_FLOAT(points[9].y, 50.0F); /* the stage's own stays */
}

/* the draws of a bridge with its points moved: with or without planks */
static void check_draws(Bool whole)
{
    struct bridge_plank *planks = BRIDGE_VARS(&work)->planks;
    int i, n = 0;

    CHECK_INT(draws, ((PLANKS - 2) * (whole ? 3 : 2)) + ((PLANKS - 1) * 2));
    CHECK_PTR(texlist_set, &texlist);
    CHECK_INT(_stack_size_, 1);
    for (i = 1; i < PLANKS - 1; i++) {
        Float tilt = planks[i].tilt * 3.14159265F / 180.0F;
        Float across = 10.0F * cosf(tilt), down = 10.0F * sinf(tilt);

        if (whole) {
            CHECK_PTR(drawn[n].model, &plank);
            check_point(&drawn[n].at, 1000.0F, planks[i].height - 1.5F,
                        -20.0F * i);
            check_point(&drawn[n].x, 0.0F, 0.0F, -2.0F);
            check_point(&drawn[n].y, 2.0F * sinf(tilt), 2.0F * cosf(tilt),
                        0.0F);
            check_point(&drawn[n].z, 2.0F * cosf(tilt), -2.0F * sinf(tilt),
                        0.0F);
            n++;
        }
        CHECK_PTR(drawn[n].model, &post);
        check_point(&drawn[n].at, 1000.0F + across, planks[i].height - down,
                    -20.0F * i);
        check_point(&drawn[n].y, 0.0F, planks[i].post, 0.0F);
        check_point(&drawn[n].z, -1.0F, 0.0F, 0.0F);
        n++;
        CHECK_PTR(drawn[n].model, &post);
        check_point(&drawn[n].at, 1000.0F - across, planks[i].height + down,
                    -20.0F * i);
        check_point(&drawn[n].y, 0.0F, planks[i].post, 0.0F);
        n++;
    }
    for (i = 0; i < PLANKS - 1; i++) {
        int side;

        for (side = 0; side < 2; side++, n++) {
            int corner = side ? CORNER_TOP_MINUS_Z : CORNER_TOP_PLUS_Z;
            NJS_POINT3 *moved = world_object.model->points;
            NJS_POINT3 *from = &moved[planks[i].corner[corner]];
            NJS_POINT3 *to = &moved[planks[i + 1].corner[corner]];
            Float dx = to->x - from->x, dy = to->y - from->y;
            Float dz = to->z - from->z;
            /* as long as the way between them, z and all, but turned only
             * about z */
            Float length = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            Float flat = sqrtf((dx * dx) + (dy * dy));

            CHECK_PTR(drawn[n].model, &rope);
            check_point(&drawn[n].at, 1000.0F + from->z, from->y, -from->x);
            check_point(&drawn[n].x, 0.0F, length * dy / flat,
                        -length * dx / flat);
        }
    }
}

static void setup_swung(void)
{
    struct bridge_plank *planks = setup_bridge();
    int i;

    for (i = 1; i < PLANKS - 1; i++) {
        planks[i].height = 50.0F - (Float)(i * 3);
        planks[i].tilt = (Float)(i * 7);
    }
    bridge_move_points(&work);
}

TEST(a_whole_bridge_draws)
{
    setup_swung();
    task.draw(&task);
    check_draws(TRUE);
}

TEST(a_broken_bridge_draws)
{
    setup_swung();
#ifdef SA_US
    bridge_draw_broken_task(&task);
#else
    bridge_draw_broken(&work);
#endif
    check_draws(FALSE);
}

/* each step draws, swings and moves the bridge, and tells the world of a
 * player near it */
TEST(the_steps)
{
    static const Float reach[3] = {860.0F, 140.0F, 860.0F};
    int i;

    for (i = 0; i < 3; i++) {
        void (*step)(struct task *task);
        struct bridge_plank *planks = setup_bridge();

        step = i == 0 ? task.step
                      : (i == 1 ? bridge_step_whole : bridge_step_broken);
        work.flags = 0x10;
        is_near = 1;
        stand(45.0F, 50.0F, 5.0F);
        step(&task);
        CHECK_INT(draws, i == 2 ? 18 : 22);
        CHECK_FLOAT(near_range, reach[i]);
        CHECK_INT(work.flags, WORLD_TESTED | 0x10);
        CHECK_INT(leaves, 1);
        CHECK_INT(work.tick, 1);
        CHECK(planks[2].height < 49.5F);
        CHECK(planks[2].tilt > 0.0F);
        CHECK_NEAR(world_object.model->points[8 + CORNER_FOOT_PLUS_Z].z, 10.0F,
                   0.01F);
        is_near = 0;
        step(&task);
        CHECK_INT(work.flags, 0x10);
    }
}

TEST(the_set_editor_draws_the_model_alone)
{
    setup_bridge();
    edit_mode = 1;
    task.step(&task);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].model, &model);
    check_point(&drawn[0].at, 1000.0F, 0.0F, 0.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.0F);
    CHECK_INT(leaves, 0);
    CHECK_INT(_stack_size_, 1);
}

#define CHILDREN 100

static struct task children[CHILDREN];
static struct task_work child_works[CHILDREN];
static struct plank_motion child_motions[CHILDREN];
static int made;
static Bool no_task;
static int dusts;
static NJS_POINT3 dust_at;
static NJS_VECTOR dust_speed;
static Float dust_size;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK | TASK_MOTION);
    CHECK_INT(level, 5);
    CHECK_PTR(step, bridge_plank_step);
    if (no_task) {
        return NULL;
    }
    CHECK(made < CHILDREN);
    children[made].work = &child_works[made];
    children[made].motion = (struct task_motion *)&child_motions[made];
    children[made].step = step;
    return &children[made++];
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float size)
{
    dust_at = *pos;
    dust_speed = *speed;
    dust_size = size;
    dusts++;
}

TEST(a_collapse_drops_the_planks)
{
    struct bridge_plank *planks = setup_bridge();

    planks[2].height = 45.0F;
    planks[2].tilt = 90.0F;
    next_random = (int)(0.5F / RAND_SCALE);
    bridge_collapse(&work);
    CHECK_INT(made, PLANKS - 2);
    CHECK_INT(_stack_size_, 1);
    check_point(&child_works[0].pos, 1000.0F, 48.5F, -20.0F);
    check_point(&child_works[1].pos, 1000.0F, 43.5F, -40.0F);
    CHECK_NEAR((Float)child_works[1].ang.x, 16384.0F, 1.0F);
    CHECK_INT(child_works[1].ang.y, 0x4000);
    CHECK_FLOAT(child_works[1].scl.x, 2.0F);
    CHECK_PTR(PLANK_VARS(&child_works[1])->model, &plank);
    CHECK_PTR(PLANK_VARS(&child_works[1])->texlist, &texlist);
    /* 39 squared over 40, and 2 */
    CHECK_INT(child_works[0].tick, 40);
    CHECK_INT(child_works[1].tick, 38);
    /* each speed and spin at the middle of its range */
    CHECK_NEAR(child_motions[0].speed.x, -4.5F, 0.001F);
    CHECK_NEAR(child_motions[0].speed.y, -0.5F, 0.001F);
    CHECK_NEAR(child_motions[0].speed.z, -1.25F, 0.001F);
    CHECK_INT(child_motions[0].spin_x, 0);
    CHECK_INT(child_motions[0].spin_y, 0);
    CHECK_INT(dusts, 2); /* at 1 and 3 */
    check_point(&dust_at, 980.0F, 53.5F, -60.0F);
    check_point(&dust_speed, -2.0F, 0.0F, -0.5F);
    CHECK_FLOAT(dust_size, 4.5F);
    next_random = 0;
    made = 0;
    bridge_collapse(&work);
    CHECK_NEAR(child_motions[0].speed.x, -3.8F, 0.001F);
    CHECK_NEAR(child_motions[0].speed.y, -1.5F, 0.001F);
    CHECK_NEAR(child_motions[0].speed.z, -1.0F, 0.001F);
    CHECK_NEAR((Float)child_motions[0].spin_x, -1365.0F, 1.0F);
    CHECK_NEAR((Float)child_motions[0].spin_y, -455.0F, 1.0F);
#ifdef SA_US
    CHECK_PTR(children[0].draw, bridge_plank_draw);
#endif
    no_task = TRUE;
    dusts = 0;
    bridge_collapse(&work);
    CHECK_INT(dusts, 2);
}

/* the planks round the fortieth fall first */
TEST(a_long_bridge_collapses_from_its_middle)
{
    static NJS_POINT3 row[90 * 4];
    int i;

    setup();
    model.points = row;
    model.nbPoint = 90 * 4;
    bridge_init(&task);
    bridge_collapse(&work);
    CHECK_INT(made, 88);
    for (i = 1; i <= 88; i++) {
        int away = i > 40 ? i - 40 : 40 - i;

        CHECK_INT(child_works[i - 1].tick, 2 + ((away * away) / 40));
    }
}

TEST(a_plank_waits_then_falls)
{
    int i;

    setup_bridge();
    bridge_collapse(&work);
    dusts = draws = 0;
    child_works[0].tick = 2;
    child_works[0].ang.x = 0x4000;
    child_motions[0].speed.y = 1.0F;
    for (i = 0; i < 3; i++) {
        CHECK_INT(dusts, 0);
        children[0].step(&children[0]);
    }
    CHECK_INT(dusts, 1);
    check_point(&dust_at, 980.0F, 53.5F, -20.0F);
    check_point(&dust_speed, -2.0F, 0.0F, -0.5F);
    CHECK_FLOAT(dust_size, 5.0F);
    check_point(&child_works[0].pos, 1000.0F, 48.5F, -20.0F);
    CHECK_INT(draws, 3);
    CHECK_PTR(texlist_set, &texlist);
    CHECK_PTR(drawn[0].model, &plank);
    check_point(&drawn[0].at, 1000.0F, 48.5F, -20.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -2.0F);
    check_point(&drawn[0].y, 2.0F, 0.0F, 0.0F);
    check_point(&drawn[0].z, 0.0F, -2.0F, 0.0F);
    CHECK_INT(_stack_size_, 1);
    children[0].step(&children[0]);
    check_point(&child_works[0].pos, 996.2F, 49.4F, -21.0F);
    CHECK_INT(child_works[0].ang.x, 0x4000 + child_motions[0].spin_x);
    CHECK_INT(child_works[0].ang.y, 0x4000 + child_motions[0].spin_y);
    for (i = 1; i < 91; i++) {
        draws = 0;
        children[0].step(&children[0]);
    }
    CHECK_INT(kills, 0);
    children[0].step(&children[0]);
    CHECK_INT(kills, 1);
}
