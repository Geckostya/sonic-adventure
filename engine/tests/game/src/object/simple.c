/* src/object/simple.c: the modules' simple objects */
#include "check.h"

#include "object/simple.c"

#include "fakes/xmtrx.h"

static NJS_MATRIX stack[8];
static struct task task;
static struct task_work work;
static NJS_MODEL model;
static NJS_OBJECT object, lent;
static NJS_TEXLIST texlist;
static struct task *given_task;
static NJS_OBJECT *given_object;
static Sint32 given_flags;
static Bool pool_empty;
static int removed, freed, draws, stage_sets;
static NJS_TEXLIST *texlist_set;
static NJS_POINT3 drawn_at;
static NJS_VECTOR drawn_x, drawn_y, drawn_z;

NJS_OBJECT *world_object_alloc(void)
{
    return pool_empty ? NULL : &lent;
}

void world_add(Sint32 flags, struct task *owner, NJS_OBJECT *added)
{
    given_flags = flags;
    given_task = owner;
    given_object = added;
}

void world_remove(struct task *owner, NJS_OBJECT *gone)
{
    given_task = owner;
    given_object = gone;
    CHECK_INT(freed, removed); /* out of the world before the pool */
    removed++;
}

void world_object_free(NJS_OBJECT *gone)
{
    CHECK_PTR(gone, given_object);
    freed++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist_set = list;
    return 1;
}

Bool texture_set_stage(void)
{
    stage_sets++;
    return TRUE;
}

void draw_tree(NJS_OBJECT *tree)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};
    NJS_VECTOR y = {0.0F, 1.0F, 0.0F};
    NJS_VECTOR z = {0.0F, 0.0F, 1.0F};

    CHECK_PTR(tree, &object);
    draws++;
    njCalcPoint(NULL, &zero, &drawn_at);
    njCalcVector(NULL, &x, &drawn_x);
    njCalcVector(NULL, &y, &drawn_y);
    njCalcVector(NULL, &z, &drawn_z);
}

static void setup(void)
{
    memset(&work, 0, sizeof work);
    memset(&object, 0, sizeof object);
    memset(&lent, 0xff, sizeof lent);
    object.model = &model;
    task.work = &work;
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    removed = freed = draws = stage_sets = 0;
    pool_empty = FALSE;
    texlist_set = NULL;
    njInitMatrix(stack, 8, 0);
}

static void check_vector(const NJS_VECTOR *vector, Float x, Float y, Float z)
{
    CHECK_NEAR(vector->x, x, 0.001F);
    CHECK_NEAR(vector->y, y, 0.001F);
    CHECK_NEAR(vector->z, z, 0.001F);
}

/* a quarter turn about each axis tells the orders apart */
TEST(a_tree_turns_about_z_x_then_y)
{
    int i;

    for (i = 0; i < 2; i++) {
        Float scale = i == 0 ? 1.0F : 2.0F;

        setup();
        work.ang.x = work.ang.y = work.ang.z = 0x4000;
        if (i == 0) {
            object_draw_tree(&object, &work, &texlist);
        } else {
            object_draw_tree_scaled(&object, &work, scale, &texlist);
        }
        CHECK_INT(draws, 1);
        CHECK_INT(_stack_size_, 1);
        CHECK_PTR(texlist_set, &texlist);
        CHECK_INT(stage_sets, 0);
        check_vector(&drawn_at, 1.0F, 2.0F, 3.0F);
        /* x goes to -z about y, then to y about x, then to -x about z */
        check_vector(&drawn_x, -scale, 0.0F, 0.0F);
        /* y stays, goes to z, and stays */
        check_vector(&drawn_y, 0.0F, 0.0F, scale);
        /* z goes to x, stays, and goes to y */
        check_vector(&drawn_z, 0.0F, scale, 0.0F);
    }
}

TEST(a_tree_turns_about_z_y_then_x)
{
    setup();
    work.ang.x = work.ang.y = work.ang.z = 0x4000;
    object_draw_tree_zyx(&object, &work, 3.0F, &texlist);
    CHECK_INT(_stack_size_, 1);
    CHECK_PTR(texlist_set, &texlist);
    check_vector(&drawn_at, 1.0F, 2.0F, 3.0F);
    check_vector(&drawn_x, 0.0F, 0.0F, -3.0F);
    check_vector(&drawn_y, 0.0F, 3.0F, 0.0F);
    check_vector(&drawn_z, 3.0F, 0.0F, 0.0F);
}

TEST(a_tree_with_no_texlist_takes_the_stages)
{
    setup();
    object_draw_tree(&object, &work, NULL);
    object_draw_tree_scaled(&object, &work, 1.0F, NULL);
    object_draw_tree_zyx(&object, &work, 1.0F, NULL);
    CHECK_INT(stage_sets, 3);
    CHECK_PTR(texlist_set, NULL);
    check_vector(&drawn_x, 1.0F, 0.0F, 0.0F);
}

static const struct collision_shape shapes[1];

void collision_init(struct task *owner, const struct collision_shape *given,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(owner, &task);
    CHECK_PTR(given, shapes);
    CHECK_INT(kind, 200);
    CHECK_INT(unused, -3);
    CHECK_INT(count, 7);
    draws++;
}

TEST(a_collision_record_from_a_list)
{
    static const struct collision_list list = {shapes, 7, 40.0F};
    static const struct collision_kind kind = {200, -3};

    setup();
    object_collision_init(&task, &list, &kind);
    CHECK_INT(draws, 1);
}

TEST(a_world_copy)
{
    static NJS_OBJECT child, sibling;

    setup();
    object.evalflags = 0xffffffff;
    object.child = &child;
    object.sibling = &sibling;
    object.scl[0] = 9.0F;
    CHECK_PTR(object_world_copy(&object), &lent);
    CHECK_INT(lent.evalflags, 0xfffffffc);
    CHECK_PTR(lent.model, &model);
    CHECK_PTR(lent.child, &child);
    CHECK_PTR(lent.sibling, &sibling);
    CHECK_FLOAT(lent.scl[0], 1.0F);
    CHECK_FLOAT(lent.scl[1], 1.0F);
    CHECK_FLOAT(lent.scl[2], 1.0F);
    pool_empty = TRUE;
    CHECK_PTR(object_world_copy(&object), NULL);
}

TEST(a_world_object_is_placed)
{
    setup();
    work.ang.x = 4;
    work.ang.y = 5;
    work.ang.z = 6;
    object_world_place(&lent, &work, 2.5F);
    CHECK_FLOAT(lent.pos[0], 1.0F);
    CHECK_FLOAT(lent.pos[1], 2.0F);
    CHECK_FLOAT(lent.pos[2], 3.0F);
    CHECK_INT(lent.ang[0], 4);
    CHECK_INT(lent.ang[1], 5);
    CHECK_INT(lent.ang[2], 6);
    CHECK_FLOAT(lent.scl[0], 2.5F);
    CHECK_FLOAT(lent.scl[1], 2.5F);
    CHECK_FLOAT(lent.scl[2], 2.5F);
}

TEST(a_force_is_cleared)
{
    struct task_motion motion;

    memset(&motion, 0xff, sizeof motion);
    object_force_clear(&motion);
    check_vector(&motion.speed, 0.0F, 0.0F, 0.0F);
    check_vector(&motion.accel, 0.0F, 0.0F, 0.0F);
}

TEST(a_world_objects_size_goes_by_its_radius)
{
    static const struct {
        Float radius;
        Float scale;
        Sint32 size;
    } sizes[] = {{0.0F, 1.0F, WORLD_SMALL},    {30.0F, 1.0F, WORLD_SMALL},
                 {15.0F, 2.0F, WORLD_SMALL},   {30.5F, 1.0F, WORLD_MEDIUM},
                 {100.0F, 1.0F, WORLD_MEDIUM}, {100.5F, 1.0F, WORLD_LARGE},
                 {200.0F, 1.0F, WORLD_LARGE},  {50.0F, 4.0F, WORLD_LARGE},
                 {200.5F, 1.0F, WORLD_HUGE},   {400.0F, 0.25F, WORLD_MEDIUM}};
    int i;

    setup();
    for (i = 0; i < (int)(sizeof sizes / sizeof sizes[0]); i++) {
        model.r = sizes[i].radius;
        object_world_add_sized(&task, &object, WORLD_MOVES, sizes[i].scale);
        CHECK_INT(given_flags, WORLD_MOVES | WORLD_SOLID | sizes[i].size);
        CHECK_PTR(given_task, &task);
        CHECK_PTR(given_object, &object);
    }
}

TEST(a_world_object_is_freed_once_there_is_one)
{
    setup();
    object_world_free(&task, NULL);
    CHECK_INT(removed, 0);
    object_world_free(&task, &object);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    CHECK_PTR(given_task, &task);
}

static int in_range;

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &work.pos);
    CHECK_FLOAT(radius, 12.0F);
    return in_range;
}

TEST(a_player_near_has_the_world_tested)
{
    setup();
    work.flags = 0x10;
    in_range = 2; /* player 1's number and one */
    CHECK_INT(object_world_test_radius(&work, 12.0F), TRUE);
    CHECK_INT(work.flags, 0x10 | WORLD_TESTED);
    in_range = 0;
    CHECK_INT(object_world_test_radius(&work, 12.0F), FALSE);
    CHECK_INT(work.flags, 0x10);
}

/* the ground at 10 */
static Float asked_y;

Float ground_below(Float x, Float y, Float z, struct angles *ang)
{
    asked_y = y;
    return 10.0F;
}

static NJS_POINT3 thing;
static NJS_VECTOR speed;
static NJS_VECTOR bounce = {0.5F, 0.25F, 0.75F};

#define FALL 0.027222218F

/* a step of a thing whose foot is 1 below its pos */
static Bool step(Float y, Float vx, Float vy, Float vz)
{
    thing.x = 100.0F;
    thing.y = y;
    thing.z = 200.0F;
    speed.x = vx;
    speed.y = vy;
    speed.z = vz;
    return object_bounce(&thing, &speed, &bounce, 1.0F);
}

TEST(a_thing_in_the_air_falls)
{
    CHECK_INT(step(20.0F, 1.0F, 0.5F, -2.0F), TRUE);
    CHECK_FLOAT(asked_y, 23.0F);
    CHECK_FLOAT(speed.y, 0.5F - FALL);
    CHECK_FLOAT(thing.y, 20.5F - FALL);
    CHECK_FLOAT(thing.x, 101.0F);
    CHECK_FLOAT(thing.z, 198.0F);
    CHECK_FLOAT(speed.x, 1.0F);
    CHECK_FLOAT(speed.z, -2.0F);
}

/* half the step is above the ground, and half after the bounce */
TEST(a_landing_bounces)
{
    CHECK_INT(step(12.0F, 4.0F, -2.0F + FALL, -8.0F), TRUE);
    CHECK_NEAR(speed.y, 0.5F, 0.0001F);
    CHECK_NEAR(thing.y, 11.25F, 0.0001F);
    CHECK_FLOAT(speed.x, 2.0F);
    CHECK_FLOAT(speed.z, -6.0F);
    CHECK_NEAR(thing.x, 103.0F, 0.0001F); /* 2 at 4, and 1 at 2 */
    CHECK_NEAR(thing.z, 193.0F, 0.0001F);
    /* a quarter before and three after */
    CHECK_INT(step(11.5F, 4.0F, -2.0F + FALL, -8.0F), TRUE);
    CHECK_NEAR(thing.y, 11.375F, 0.0001F);
    CHECK_NEAR(thing.x, 102.5F, 0.0001F);
    CHECK_NEAR(thing.z, 193.5F, 0.0001F);
}

TEST(a_thing_dropped_straight_stays_over_its_place)
{
    CHECK_INT(step(12.0F, 0.01F, -2.0F + FALL, 0.02F), TRUE);
    CHECK_FLOAT(thing.x, 100.0F);
    CHECK_FLOAT(thing.z, 200.0F);
    CHECK_FLOAT(speed.x, 0.0F);
    CHECK_FLOAT(speed.z, 0.0F);
    CHECK_NEAR(speed.y, 0.5F, 0.0001F);
}

/* each way across alone is enough to move it */
TEST(a_thing_that_moves_across_a_little)
{
    step(20.0F, 0.03F, 0.0F, 0.0F);
    CHECK_FLOAT(thing.x, 100.03F);
    step(20.0F, 0.0F, 0.0F, -0.03F);
    CHECK_FLOAT(thing.z, 199.97F);
    step(20.0F, 0.02F, 0.0F, 0.02F); /* the two together */
    CHECK_FLOAT(thing.x, 100.02F);
}

TEST(a_slow_thing_on_the_ground_rests)
{
    CHECK_INT(step(11.02F, 0.0F, 0.02F, 0.0F), FALSE);
    CHECK_FLOAT(thing.y, 11.0F);
    CHECK_FLOAT(speed.y, 0.0F);
    CHECK_INT(step(11.02F, 0.0F, -0.02F, 0.0F), FALSE);
    CHECK_INT(step(5.0F, 0.0F, 0.0F, 0.0F), FALSE); /* from under it too */
    CHECK_FLOAT(thing.y, 11.0F);
    /* one that slides rests its height alone, all its step on the ground */
    CHECK_INT(step(11.0F, 4.0F, 0.0F, 8.0F), TRUE);
    CHECK_FLOAT(thing.y, 11.0F);
    CHECK_FLOAT(thing.x, 102.0F);
    CHECK_FLOAT(thing.z, 206.0F);
    CHECK_FLOAT(speed.x, 2.0F);
    CHECK_FLOAT(speed.z, 6.0F);
    /* a little higher it still falls, and a little faster it bounces */
    CHECK_INT(step(11.05F, 0.0F, 0.0F, 0.0F), TRUE);
    CHECK_FLOAT(speed.y, -FALL);
    CHECK_INT(step(11.0F, 0.0F, -0.1F, 0.0F), TRUE);
    CHECK_FLOAT(speed.y, (0.1F + FALL) * 0.25F);
}

/* at rest's limits it counts as resting, across, up and by its height */
TEST(just_at_rest)
{
    CHECK_INT(step(11.0F, FALL, 0.0F, 0.0F), FALSE);
    CHECK_FLOAT(thing.x, 100.0F);
    CHECK_INT(step(11.0F, 0.0F, FALL, 0.0F), FALSE);
    /* over a foot 10 above it, so that the ground is at 0 */
    thing.y = FALL;
    speed.x = speed.y = speed.z = 0.0F;
    CHECK_INT(object_bounce(&thing, &speed, &bounce, -10.0F), FALSE);
    CHECK_FLOAT(thing.y, 0.0F);
    /* slowed to just the limit under the ground, all its step is after */
    CHECK_INT(step(10.0F, 4.0F, 2.0F * FALL, 0.0F), TRUE);
    CHECK_FLOAT(thing.x, 102.0F);
    /* a fall to just the ground bounces */
    CHECK_INT(step(12.0F, 0.0F, -1.0F + FALL, 0.0F), TRUE);
    CHECK_FLOAT(thing.y, 11.0F);
    CHECK_FLOAT(speed.y, 0.25F);
}

/* a thing under the ground whose fall takes its speed to rest: the whole
 * step counts as after */
TEST(a_thing_slowed_to_rest_under_the_ground)
{
    CHECK_INT(step(10.0F, 4.0F, 0.04F, 0.0F), TRUE);
    CHECK_FLOAT(thing.x, 102.0F);
    CHECK_FLOAT(speed.x, 2.0F);
    CHECK_NEAR(thing.y, 11.0F + ((1.0F - 0.04F + FALL) * 0.25F), 0.0001F);
    CHECK_NEAR(speed.y, -(0.04F - FALL) * 0.25F, 0.0001F);
}

TEST(a_dropped_thing_comes_to_rest)
{
    int i;

    step(20.0F, 1.0F, 0.0F, 1.0F);
    for (i = 0; i < 2000 && object_bounce(&thing, &speed, &bounce, 1.0F); i++) {
        CHECK(thing.y >= 11.0F);
    }
    CHECK(i < 1000);
    CHECK_FLOAT(thing.y, 11.0F);
    CHECK_FLOAT(speed.x, 0.0F);
}

TEST(the_points_of_a_meshset)
{
    /* the second strip's head has its other winding's sign bit */
    static Sint16 strips[] = {
        3, 100, 101, 102, (Sint16)0x8004, 7, 7, 7, 7, 5, 1, 1, 1, 1, 1};
    NJS_MESHSET meshset = {0};

    meshset.meshes = strips;
    CHECK_INT(meshset_count_points(&meshset), 0);
    meshset.nbMesh = 1;
    CHECK_INT(meshset_count_points(&meshset), 3);
    meshset.nbMesh = 3;
    CHECK_INT(meshset_count_points(&meshset), 12);
}
