/* the surfaces around a point and the shadows below a task,
 * src/collision/ground.c: the floor below, the nearest floor, the nearest
 * land, the first floor, the six sides with and without water, each over
 * the world's listed objects with a task's reach, its force and the liquid
 * flags, and the shadows: their places, sizes and turns as the port hands
 * them on, the placed shadow's matrix, and the shadow record's update with
 * its splash and ripple. the polygon tests are faked: each object gives the
 * surfaces the test sets for it */
#include "check.h"

#include <math.h>
#include <string.h>

#include "collision/ground.c"

#include "../../fakes/xmtrx.h"

/* ---- the world -------------------------------------------------------------- */

#define OBJECTS 6

static NJS_OBJECT objects[OBJECTS];
static NJS_MODEL models[OBJECTS];

struct reply {
    Bool result;
    struct surface below;
    struct surface above;
    struct surface floor;
    struct surface sides[SIDES];
};

static struct reply replies[OBJECTS];
static int asks[OBJECTS];
static int model_asks[OBJECTS];
static Uint32 asked_flags[OBJECTS];
static NJS_POINT3 asked_pos;
static int listed;
static NJS_POINT3 near_pos;
static Float near_radius;
static int near_count;

void world_list_near(Float x, Float y, Float z, Float radius)
{
    near_pos.x = x;
    near_pos.y = y;
    near_pos.z = z;
    near_radius = radius;
    world_count = (Sint16)near_count;
}

static int index_of(NJS_OBJECT *object)
{
    int at = (int)(object - objects);

    CHECK(at >= 0 && at < OBJECTS);
    asks[at]++;
    return at;
}

Bool polygon_find_heights(struct height_query *query, NJS_OBJECT *object,
                          Uint32 flags)
{
    int at = index_of(object);

    asked_flags[at] = flags;
    asked_pos = query->pos;
    if (replies[at].result) {
        query->below = replies[at].below;
        query->above = replies[at].above;
    }
    return replies[at].result;
}

Bool polygon_find_model_heights(struct height_query *query, NJS_OBJECT *object)
{
    int at = (int)(object - objects);

    CHECK(at >= 0 && at < OBJECTS);
    model_asks[at]++;
    if (replies[at].result) {
        query->below = replies[at].below;
        query->above = replies[at].above;
    }
    return replies[at].result;
}

Bool polygon_find_floor(struct floor_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    int at = index_of(object);

    asked_flags[at] = flags;
    asked_pos = query->pos;
    if (replies[at].result) {
        query->floor = replies[at].floor;
    }
    return replies[at].result;
}

Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    int at = index_of(object);

    asked_flags[at] = flags;
    asked_pos = query->pos;
    memcpy(query->sides, replies[at].sides, sizeof query->sides);
    return replies[at].result;
}

/* object i in the world's list, with flags and an owner or none */
static void put(int i, Sint32 flags, struct task *owner)
{
    world_objects[i].flags = flags;
    world_objects[i].object = &objects[i];
    world_objects[i].owner = owner;
    objects[i].model = &models[i];
    objects[i].scl[0] = objects[i].scl[1] = objects[i].scl[2] = 1.0F;
    models[i].r = 10.0F;
    if (i + 1 > near_count) {
        near_count = i + 1;
    }
}

static struct surface surface(Float level, Angle ang_x, Angle ang_z)
{
    struct surface s;

    memset(&s, 0, sizeof s);
    s.found = TRUE;
    s.level = level;
    s.ang_x = ang_x;
    s.ang_z = ang_z;
    return s;
}

/* object i finds below at below and above at above */
static void heights(int i, Float below, Float above)
{
    replies[i].result = TRUE;
    replies[i].below = surface(below, (Angle)(i + 1), (Angle)(i + 11));
    replies[i].above = surface(above, (Angle)(i + 21), (Angle)(i + 31));
}

static void floor_at(int i, Float level)
{
    replies[i].result = TRUE;
    replies[i].floor = surface(level, (Angle)(i + 1), (Angle)(i + 11));
}

static struct task owners[2];
static struct task_force forces[2];

static struct task *moving(int i, Float speed)
{
    owners[i].force = &forces[i];
    forces[i].speed.y = speed;
    return &owners[i];
}

static struct angles slope;

static void setup(void)
{
    near_count = 0;
    slope.x = slope.y = slope.z = 0x7777;
}

/* ---- the floor below ---------------------------------------------------------- */

TEST(no_floor_below_is_far_and_flat)
{
    setup();
    CHECK_FLOAT(ground_below(1.0F, 2.0F, 3.0F, &slope), -GROUND_FAR);
    CHECK_FLOAT(near_pos.x, 1.0F);
    CHECK_FLOAT(near_pos.y, 2.0F);
    CHECK_FLOAT(near_pos.z, 3.0F);
    CHECK_FLOAT(near_radius, 10.0F);
    /* the repair: no floor gives a flat slope */
    CHECK_INT(slope.x, 0);
    CHECK_INT(slope.z, 0);
    CHECK_INT(slope.y, 0x7777);
}

TEST(the_floor_below_is_the_highest_at_or_under_the_point)
{
    setup();
    put(0, 0, NULL);
    put(1, 0x10, NULL);
    put(2, 0, NULL);
    put(3, 0, NULL);
    heights(0, 5.0F, 100.0F);
    heights(1, 20.0F, 100.0F);
    /* over the point: no floor */
    heights(2, 20.5F, 100.0F);
    /* found is TRUE alone */
    heights(3, 15.0F, 100.0F);
    replies[3].below.found = 2;
    CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), 20.0F);
    CHECK_INT(slope.x, 2);
    CHECK_INT(slope.z, 12);
    CHECK_INT(asked_flags[1], 0x10);
    CHECK_FLOAT(asked_pos.y, 20.0F);
}

TEST(a_tie_keeps_the_first)
{
    setup();
    put(0, 0, NULL);
    put(1, 0, NULL);
    heights(0, 5.0F, 100.0F);
    heights(1, 5.0F, 100.0F);
    CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), 5.0F);
    CHECK_INT(slope.x, 1);
}

TEST(below_skips_liquid_and_misses)
{
    static const Sint32 liquids[] = {WORLD_WATER, WORLD_THICK_LIQUID,
                                     WORLD_LIQUID};
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        asks[0] = 0;
        put(0, liquids[i], NULL);
        heights(0, 5.0F, 100.0F);
        CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), -GROUND_FAR);
        CHECK_INT(asks[0], 0);
    }
    setup();
    put(0, 0, NULL);
    heights(0, 5.0F, 100.0F);
    replies[0].result = FALSE;
    CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), -GROUND_FAR);
}

TEST(a_tasks_object_counts_within_its_reach_across_x_and_z)
{
    static const struct {
        Float x, z;
        Bool in;
    } at[] = {{30.0F, 0.0F, TRUE},  {30.1F, 0.0F, FALSE},
              {18.0F, 24.0F, TRUE}, {18.0F, 24.1F, FALSE},
              {0.0F, -30.0F, TRUE}};
    int i;

    for (i = 0; i < 5; i++) {
        setup();
        put(0, 0, &owners[0]);
        owners[0].force = NULL;
        /* scale 3 by radius 10 reaches 30; the y gap does not count */
        objects[0].scl[1] = 3.0F;
        objects[0].pos[0] = at[i].x;
        objects[0].pos[1] = 9999.0F;
        objects[0].pos[2] = at[i].z;
        heights(0, 5.0F, 100.0F);
        CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope),
                    at[i].in ? 5.0F : -GROUND_FAR);
    }
}

TEST(the_reach_takes_the_largest_scale)
{
    int axis;

    for (axis = 0; axis < 3; axis++) {
        setup();
        put(0, 0, &owners[0]);
        owners[0].force = NULL;
        objects[0].scl[0] = objects[0].scl[1] = objects[0].scl[2] = 0.5F;
        objects[0].scl[axis] = 2.0F;
        objects[0].pos[0] = 20.0F;
        heights(0, 5.0F, 100.0F);
        CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), 5.0F);
        objects[0].pos[0] = 20.5F;
        CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), -GROUND_FAR);
    }
}

TEST(a_moving_objects_floor_moves_by_its_speed)
{
    setup();
    put(0, 0, moving(0, 3.0F));
    put(1, 0, NULL);
    heights(0, 10.0F, 100.0F);
    heights(1, 12.0F, 100.0F);
    CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), 13.0F);
    CHECK_INT(slope.x, 1);
    /* moved over the point, it is no floor */
    forces[0].speed.y = 10.5F;
    CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), 12.0F);
    /* a task with no force stays put */
    owners[0].force = NULL;
    CHECK_FLOAT(ground_below(0.0F, 20.0F, 0.0F, &slope), 12.0F);
}

/* ---- the nearest floor --------------------------------------------------------- */

TEST(nearest_takes_the_floor_nearest_the_point_above_or_below)
{
    setup();
    put(0, 0, NULL);
    put(1, 0, NULL);
    put(2, 0, NULL);
    floor_at(0, 10.0F);
    floor_at(1, 23.0F);
    floor_at(2, 15.0F);
    CHECK_FLOAT(ground_nearest(0.0F, 20.0F, 0.0F, &slope), 23.0F);
    CHECK_INT(slope.x, 2);
    CHECK_INT(slope.z, 12);
    CHECK_FLOAT(near_radius, 5.0F);
    /* a tie keeps the first */
    floor_at(2, 17.0F);
    CHECK_FLOAT(ground_nearest(0.0F, 20.0F, 0.0F, &slope), 23.0F);
}

TEST(nearest_takes_liquid_and_a_moving_floor)
{
    setup();
    put(0, WORLD_WATER, NULL);
    put(1, 0, moving(1, 4.0F));
    floor_at(0, 0.0F);
    floor_at(1, 18.0F);
    /* the moving floor is nearer by its level, and its speed moves it */
    CHECK_FLOAT(ground_nearest(0.0F, 20.0F, 0.0F, &slope), 22.0F);
    CHECK_INT(slope.x, 2);
    owners[1].force = NULL;
    CHECK_FLOAT(ground_nearest(0.0F, 20.0F, 0.0F, &slope), 18.0F);
    replies[1].result = FALSE;
    CHECK_FLOAT(ground_nearest(0.0F, 20.0F, 0.0F, &slope), 0.0F);
    CHECK_INT(slope.x, 1);
}

TEST(nearest_takes_a_tasks_reach)
{
    setup();
    put(0, 0, &owners[0]);
    owners[0].force = NULL;
    floor_at(0, 18.0F);
    objects[0].pos[2] = 10.0F;
    objects[0].scl[2] = 1.5F;
    models[0].r = 6.0F;
    CHECK_FLOAT(ground_nearest(0.0F, 20.0F, 0.0F, &slope), -GROUND_FAR);
    CHECK_INT(slope.x, 0);
    models[0].r = 7.0F;
    CHECK_FLOAT(ground_nearest(0.0F, 20.0F, 0.0F, &slope), 18.0F);
}

TEST(nearest_with_none_is_far_and_flat)
{
    setup();
    CHECK_FLOAT(ground_nearest(0.0F, 20.0F, 0.0F, &slope), -GROUND_FAR);
    CHECK_INT(slope.x, 0);
    CHECK_INT(slope.z, 0);
    CHECK_FLOAT(ground_nearest_land(0.0F, 20.0F, 0.0F, &slope), -GROUND_FAR);
    CHECK_INT(slope.x, 0);
}

TEST(nearest_land_skips_tasks_and_liquid)
{
    setup();
    put(0, WORLD_WATER, NULL);
    put(1, 0, moving(1, 4.0F));
    put(2, 0, NULL);
    put(3, 0, NULL);
    floor_at(0, 20.0F);
    floor_at(1, 20.0F);
    floor_at(2, 30.0F);
    floor_at(3, 12.0F);
    CHECK_FLOAT(ground_nearest_land(0.0F, 20.0F, 0.0F, &slope), 12.0F);
    CHECK_INT(slope.x, 4);
    CHECK_INT(slope.z, 14);
    CHECK_INT(asks[0], 0);
    CHECK_INT(asks[1], 0);
    CHECK_FLOAT(near_radius, 5.0F);
    floor_at(3, 29.0F);
    CHECK_FLOAT(ground_nearest_land(0.0F, 20.0F, 0.0F, &slope), 29.0F);
    floor_at(3, 30.0F);
    CHECK_FLOAT(ground_nearest_land(0.0F, 20.0F, 0.0F, &slope), 30.0F);
    CHECK_INT(slope.x, 3);
}

/* ---- the first floor ------------------------------------------------------------ */

static struct task_work work;

TEST(the_first_floor_stops_at_the_first_object_found)
{
    Float level;

    setup();
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    put(0, 0, &owners[0]);
    put(1, 0, &owners[1]);
    replies[0].result = FALSE;
    floor_at(1, 50.0F);
    floor_at(2, 60.0F);
    put(2, 0, &owners[0]);
    level = ground_find_first_floor(&work, &slope);
    CHECK_INT(asks[2], 0);
    CHECK_INT(asks[1], 1);
    CHECK_FLOAT(near_radius, 20.0F);
    CHECK_FLOAT(near_pos.z, 3.0F);
    CHECK_FLOAT(asked_pos.x, 1.0F);
    /* @bug uninitialized: whether 3000 or the floor's level comes back
     * rests on a word nothing writes */
    CHECK(level == 3000.0F || level == 50.0F);
    CHECK_INT(slope.x, 2);
    CHECK_INT(slope.z, 12);
}

TEST(the_first_floor_with_none_found_is_4000)
{
    setup();
    put(0, 0, &owners[0]);
    replies[0].result = FALSE;
    CHECK_FLOAT(ground_find_first_floor(&work, &slope), 4000.0F);
}

TEST(the_first_floor_reach_tests_the_land_not_tasks)
{
    setup();
    work.pos.x = 0.0F;
    work.pos.z = 0.0F;
    put(0, 0, NULL);
    objects[0].pos[0] = 11.0F;
    floor_at(0, 50.0F);
    CHECK_FLOAT(ground_find_first_floor(&work, &slope), 4000.0F);
    CHECK_INT(asks[0], 0);
    /* the largest scale */
    objects[0].scl[2] = 1.1F;
    ground_find_first_floor(&work, &slope);
    CHECK_INT(asks[0], 1);
    objects[0].scl[2] = 1.0F;
    objects[0].scl[1] = 1.1F;
    ground_find_first_floor(&work, &slope);
    CHECK_INT(asks[0], 2);
    objects[0].scl[1] = 1.0F;
    objects[0].scl[0] = 1.1F;
    ground_find_first_floor(&work, &slope);
    CHECK_INT(asks[0], 3);
    objects[0].scl[0] = 1.0F;
    objects[0].pos[0] = 6.0F;
    objects[0].pos[2] = 8.0F;
    ground_find_first_floor(&work, &slope);
    CHECK_INT(asks[0], 4);
    objects[0].pos[2] = 8.1F;
    ground_find_first_floor(&work, &slope);
    CHECK_INT(asks[0], 4);
    /* a task's object far off is asked */
    world_objects[0].owner = &owners[0];
    ground_find_first_floor(&work, &slope);
    CHECK_INT(asks[0], 5);
}

/* ---- the sides ------------------------------------------------------------------- */

static struct sides_query sides;

static void side_at(int i, int side, Float level)
{
    replies[i].sides[side] = surface(level, (Angle)(i * 10 + side), 0);
}

static void at_point(Float x, Float y, Float z)
{
    memset(&sides, 0x5a, sizeof sides);
    sides.pos.x = x;
    sides.pos.y = y;
    sides.pos.z = z;
}

TEST(no_sides_are_far_and_unfound)
{
    int side;

    setup();
    at_point(1.0F, 2.0F, 3.0F);
    CHECK(!ground_find_sides(&sides));
    for (side = 0; side < SIDES; side++) {
        CHECK_INT(sides.sides[side].found, FALSE);
    }
    CHECK_FLOAT(sides.sides[SIDE_MINUS_X].level, -GROUND_FAR);
    CHECK_FLOAT(sides.sides[SIDE_PLUS_X].level, GROUND_FAR);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -GROUND_FAR);
    CHECK_FLOAT(sides.sides[SIDE_ABOVE].level, GROUND_FAR);
    CHECK_FLOAT(sides.sides[SIDE_MINUS_Z].level, -GROUND_FAR);
    CHECK_FLOAT(sides.sides[SIDE_PLUS_Z].level, GROUND_FAR);
    CHECK_FLOAT(near_radius, 1.0F);
    CHECK_FLOAT(near_pos.y, 2.0F);
    at_point(1.0F, 2.0F, 3.0F);
    CHECK(!ground_find_sides_water(&sides));
    for (side = 0; side < SIDES; side++) {
        CHECK_INT(sides.sides[side].found, FALSE);
    }
    CHECK_FLOAT(sides.sides[SIDE_PLUS_Z].level, GROUND_FAR);
    CHECK_FLOAT(sides.sides[SIDE_MINUS_Z].level, -GROUND_FAR);
}

TEST(each_side_takes_its_nearest)
{
    static const Float near[SIDES] = {-5.0F, 5.0F, -5.0F, 5.0F, -5.0F, 5.0F};
    static const Float far[SIDES] = {-9.0F, 9.0F, -9.0F, 9.0F, -9.0F, 9.0F};
    int order;

    for (order = 0; order < 2; order++) {
        int side;

        setup();
        memset(replies, 0, sizeof replies);
        put(0, 0, NULL);
        put(1, 0, NULL);
        replies[0].result = replies[1].result = TRUE;
        for (side = 0; side < SIDES; side++) {
            side_at(order, side, near[side]);
            side_at(1 - order, side, far[side]);
        }
        at_point(0.0F, 0.0F, 0.0F);
        CHECK(ground_find_sides(&sides));
        for (side = 0; side < SIDES; side++) {
            CHECK_INT(sides.sides[side].found, TRUE);
            CHECK_FLOAT(sides.sides[side].level, near[side]);
            CHECK_INT(sides.sides[side].ang_x, order * 10 + side);
        }
        at_point(0.0F, 0.0F, 0.0F);
        CHECK(!ground_find_sides_water(&sides));
        for (side = 0; side < SIDES; side++) {
            CHECK_FLOAT(sides.sides[side].level, near[side]);
            CHECK_INT(sides.sides[side].ang_x, order * 10 + side);
        }
    }
}

TEST(sides_measure_from_the_point)
{
    int side;

    setup();
    memset(replies, 0, sizeof replies);
    put(0, 0, NULL);
    put(1, 0, NULL);
    replies[0].result = replies[1].result = TRUE;
    /* about the point (100, 200, 300), 0's are 3 off and 1's 4 */
    side_at(0, SIDE_MINUS_X, 97.0F);
    side_at(1, SIDE_MINUS_X, 104.0F);
    side_at(0, SIDE_PLUS_X, 103.0F);
    side_at(1, SIDE_PLUS_X, 96.0F);
    side_at(0, SIDE_BELOW, 203.0F);
    side_at(1, SIDE_BELOW, 196.0F);
    side_at(0, SIDE_ABOVE, 197.0F);
    side_at(1, SIDE_ABOVE, 204.0F);
    side_at(0, SIDE_MINUS_Z, 303.0F);
    side_at(1, SIDE_MINUS_Z, 296.0F);
    side_at(0, SIDE_PLUS_Z, 297.0F);
    side_at(1, SIDE_PLUS_Z, 304.0F);
    at_point(100.0F, 200.0F, 300.0F);
    CHECK(ground_find_sides(&sides));
    for (side = 0; side < SIDES; side++) {
        CHECK_INT(sides.sides[side].ang_x, side);
    }
    CHECK_FLOAT(asked_pos.x, 100.0F);
    at_point(100.0F, 200.0F, 300.0F);
    ground_find_sides_water(&sides);
    for (side = 0; side < SIDES; side++) {
        CHECK_INT(sides.sides[side].ang_x, side);
    }
}

TEST(a_tie_on_a_side_keeps_the_first)
{
    int side;

    setup();
    memset(replies, 0, sizeof replies);
    put(0, 0, NULL);
    put(1, 0, NULL);
    replies[0].result = replies[1].result = TRUE;
    for (side = 0; side < SIDES; side++) {
        side_at(0, side, side & 1 ? 5.0F : -5.0F);
        side_at(1, side, side & 1 ? -5.0F : 5.0F);
    }
    at_point(0.0F, 0.0F, 0.0F);
    ground_find_sides(&sides);
    for (side = 0; side < SIDES; side++) {
        CHECK_INT(sides.sides[side].ang_x, side);
    }
    at_point(0.0F, 0.0F, 0.0F);
    ground_find_sides_water(&sides);
    for (side = 0; side < SIDES; side++) {
        CHECK_INT(sides.sides[side].ang_x, side);
    }
}

TEST(an_unfound_side_is_left)
{
    setup();
    memset(replies, 0, sizeof replies);
    put(0, 0, NULL);
    replies[0].result = TRUE;
    side_at(0, SIDE_BELOW, -1.0F);
    replies[0].sides[SIDE_BELOW].found = FALSE;
    at_point(0.0F, 0.0F, 0.0F);
    CHECK(ground_find_sides(&sides));
    CHECK_INT(sides.sides[SIDE_BELOW].found, FALSE);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -GROUND_FAR);
}

TEST(sides_skip_liquid_and_misses_but_water_takes_liquid)
{
    setup();
    memset(replies, 0, sizeof replies);
    put(0, WORLD_THICK_LIQUID, NULL);
    put(1, 0, NULL);
    replies[0].result = TRUE;
    side_at(0, SIDE_BELOW, -2.0F);
    side_at(1, SIDE_BELOW, -1.0F);
    at_point(0.0F, 0.0F, 0.0F);
    /* 1 misses: its sides are not taken */
    CHECK(!ground_find_sides(&sides));
    CHECK_INT(asks[0], 0);
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -GROUND_FAR);
    /* water finds the liquid's floor */
    at_point(0.0F, 0.0F, 0.0F);
    CHECK(ground_find_sides_water(&sides));
    CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -2.0F);
    CHECK_INT(asked_flags[0], WORLD_THICK_LIQUID);
}

TEST(water_is_found_only_while_the_floor_is_liquid)
{
    static const Sint32 liquids[] = {WORLD_WATER, WORLD_THICK_LIQUID};
    int i;

    for (i = 0; i < 2; i++) {
        setup();
        memset(replies, 0, sizeof replies);
        put(0, liquids[i], NULL);
        put(1, 0, NULL);
        replies[0].result = replies[1].result = TRUE;
        /* the liquid's side above is no water */
        side_at(0, SIDE_ABOVE, 2.0F);
        side_at(1, SIDE_BELOW, -1.0F);
        at_point(0.0F, 0.0F, 0.0F);
        CHECK(!ground_find_sides_water(&sides));
        CHECK_FLOAT(sides.sides[SIDE_ABOVE].level, 2.0F);
        /* the liquid's floor taken, though land nearer replaces it */
        side_at(0, SIDE_BELOW, -2.0F);
        at_point(0.0F, 0.0F, 0.0F);
        CHECK(ground_find_sides_water(&sides));
        CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -1.0F);
        /* nearer than the land's, it is not replaced */
        side_at(0, SIDE_BELOW, -0.5F);
        at_point(0.0F, 0.0F, 0.0F);
        CHECK(ground_find_sides_water(&sides));
        CHECK_FLOAT(sides.sides[SIDE_BELOW].level, -0.5F);
    }
}

TEST(sides_take_a_tasks_reach_in_three_axes)
{
    static const struct {
        Float x, y, z;
        Bool in;
    } at[] = {{0.0F, 10.0F, 0.0F, TRUE},  {0.0F, 10.1F, 0.0F, FALSE},
              {6.0F, 0.0F, 8.0F, TRUE},   {6.0F, 0.1F, 8.0F, FALSE},
              {-10.0F, 0.0F, 0.0F, TRUE}, {0.0F, 0.0F, -10.1F, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        setup();
        memset(replies, 0, sizeof replies);
        put(0, 0, &owners[0]);
        replies[0].result = TRUE;
        side_at(0, SIDE_BELOW, -1.0F);
        objects[0].pos[0] = at[i].x;
        objects[0].pos[1] = at[i].y;
        objects[0].pos[2] = at[i].z;
        at_point(0.0F, 0.0F, 0.0F);
        CHECK_INT(ground_find_sides(&sides), at[i].in);
        objects[0].pos[0] = at[i].x;
        world_objects[0].flags = WORLD_WATER;
        at_point(0.0F, 0.0F, 0.0F);
        CHECK_INT(ground_find_sides_water(&sides), at[i].in);
    }
}

TEST(the_sides_reach_takes_the_largest_scale)
{
    int axis;

    for (axis = 0; axis < 3; axis++) {
        setup();
        memset(replies, 0, sizeof replies);
        put(0, 0, &owners[0]);
        replies[0].result = TRUE;
        objects[0].scl[axis] = 2.0F;
        objects[0].pos[1] = 19.0F;
        at_point(0.0F, 0.0F, 0.0F);
        CHECK(ground_find_sides(&sides));
        at_point(0.0F, 0.0F, 0.0F);
        world_objects[0].flags = WORLD_WATER;
        side_at(0, SIDE_BELOW, -1.0F);
        CHECK(ground_find_sides_water(&sides));
        objects[0].pos[1] = 21.0F;
        world_objects[0].flags = 0;
        at_point(0.0F, 0.0F, 0.0F);
        CHECK(!ground_find_sides(&sides));
    }
}

/* ---- the shadows ---------------------------------------------------------------- */

static struct shadow_place placed;
static int placements;

void present_shadow(const struct shadow_place *place)
{
    placed = *place;
    placements++;
}

static Float shadow_size(Float scale, Float height)
{
    return scale / ((fabsf(height) * 0.03F) + 1.0F);
}

TEST(a_shadow_at_a_height)
{
    setup();
    work.pos.x = 1.0F;
    work.pos.y = 50.0F;
    work.pos.z = 3.0F;
    work.ang.x = 0x100;
    work.ang.y = 0x200;
    work.ang.z = 0x300;
    shadow_draw_at_height(&work, 20.0F);
    CHECK_INT(placements, 1);
    CHECK_FLOAT(placed.pos.x, 1.0F);
    CHECK_FLOAT(placed.pos.y, 20.0F + GIVEN_LIFT);
    CHECK_FLOAT(placed.pos.z, 3.0F);
    CHECK_INT(placed.ang_z, 0x300);
    CHECK_INT(placed.ang_x, 0x100);
    CHECK_INT(placed.ang_y, 0);
    CHECK_FLOAT(placed.scale, shadow_size(1.0F, 30.0F));
    CHECK_INT(placed.way, SHADOW_MODEL);
    /* below the height, the size shrinks the same */
    shadow_draw_at_height(&work, 80.0F);
    CHECK_FLOAT(placed.scale, shadow_size(1.0F, 30.0F));
    shadow_draw_at_height(&work, 50.0F);
    CHECK_FLOAT(placed.scale, 1.0F);
}

TEST(a_shadow_on_the_floor_below)
{
    Float floor;

    setup();
    put(0, 0, NULL);
    heights(0, 10.0F, 100.0F);
    replies[0].below.ang_x = 0x40;
    replies[0].below.ang_z = 0x50;
    work.pos.x = 1.0F;
    work.pos.y = 30.0F;
    work.pos.z = 3.0F;
    work.ang.y = 0x1234;
    floor = shadow_draw(&work, 2.0F);
    CHECK_FLOAT(floor, 10.0F);
    /* the floor is looked for from 4 over the task */
    CHECK_FLOAT(near_pos.y, 34.0F);
    CHECK_FLOAT(placed.pos.y, 10.0F + SHADOW_LIFT);
    CHECK_FLOAT(placed.pos.x, 1.0F);
    CHECK_FLOAT(placed.pos.z, 3.0F);
    CHECK_INT(placed.ang_z, 0x50);
    CHECK_INT(placed.ang_x, 0x40);
    CHECK_INT(placed.ang_y, -0x1234);
    CHECK_FLOAT(placed.scale, shadow_size(2.0F, 20.0F));
    CHECK_INT(placed.way, SHADOW_OBJECT);
    /* a floor up to 4 over the task counts */
    heights(0, 33.0F, 100.0F);
    CHECK_FLOAT(shadow_draw(&work, 2.0F), 33.0F);
    CHECK_FLOAT(placed.scale, shadow_size(2.0F, 3.0F));
}

TEST(a_shadow_at_a_place)
{
    struct angles ang = {0x11, 0x22, 0x33};
    NJS_POINT3 pos = {4.0F, 5.0F, 6.0F};

    setup();
    shadow_draw_at(&ang, &pos, 1.5F);
    CHECK_FLOAT(placed.pos.x, 4.0F);
    CHECK_FLOAT(placed.pos.y, 5.0F);
    CHECK_FLOAT(placed.pos.z, 6.0F);
    CHECK_INT(placed.ang_z, 0x33);
    CHECK_INT(placed.ang_x, 0x11);
    CHECK_INT(placed.ang_y, 0);
    CHECK_FLOAT(placed.scale, 1.5F);
    CHECK_INT(placed.way, SHADOW_TWICE);
}

TEST(a_shadow_on_a_slope)
{
    Float floor;

    setup();
    put(0, 0, NULL);
    heights(0, 10.0F, 100.0F);
    replies[0].below.ang_x = 0x40;
    replies[0].below.ang_z = 0x50;
    work.pos.y = 30.0F;
    work.ang.y = 0x1234;
    floor = shadow_draw_slope(&work, 3.0F, &slope);
    CHECK_FLOAT(floor, 10.0F);
    CHECK_FLOAT(near_pos.y, 30.0F);
    CHECK_INT(slope.x, 0x40);
    CHECK_INT(slope.z, 0x50);
    CHECK_INT(placed.ang_z, 0x50);
    CHECK_INT(placed.ang_x, 0x40);
    CHECK_INT(placed.ang_y, 0x1234);
    CHECK_FLOAT(placed.pos.y, 10.0F + SHADOW_LIFT);
    CHECK_FLOAT(placed.scale, shadow_size(3.0F, 20.0F));
    CHECK_INT(placed.way, SHADOW_OBJECT);
    /* a floor just over the task is none */
    heights(0, 30.5F, 100.0F);
    CHECK_FLOAT(shadow_draw_slope(&work, 3.0F, &slope), -GROUND_FAR);
}

/* ---- a placed shadow's draw -------------------------------------------------- */

static NJS_MATRIX room[4];
static NJS_MATRIX drawn_matrix;
static int model_draws;
static int object_draws;
static int regulars;

void njEasyDrawModel(NJS_MODEL *model)
{
    CHECK_PTR(model, shadow_object->model);
    memcpy(drawn_matrix, host_xmtrx, sizeof drawn_matrix);
    model_draws++;
}

void njEasyDrawObject(NJS_OBJECT *object)
{
    CHECK_PTR(object, shadow_object);
    memcpy(drawn_matrix, host_xmtrx, sizeof drawn_matrix);
    object_draws++;
}

Bool texture_set_regular(void)
{
    regulars++;
    return TRUE;
}

static void same_matrix(NJS_MATRIX *want)
{
    int k;

    for (k = 0; k < 16; k++) {
        CHECK(fabsf(drawn_matrix[k] - (*want)[k]) < 0.001F);
    }
}

TEST(a_placed_shadow_draws_in_its_way)
{
    static const enum shadow_way ways[] = {SHADOW_OBJECT, SHADOW_TWICE,
                                           SHADOW_MODEL};
    int i;

    for (i = 0; i < 3; i++) {
        struct shadow_place place = {{1.0F, 2.0F, 3.0F}, 0x300, 0x100,
                                     0x200, 2.0F, ways[i]};
        NJS_MATRIX want;

        njInitMatrix(room, 4, 0);
        model_draws = object_draws = regulars = 0;
        shadow_object->model = &models[0];
        shadow_draw_placed(&place);
        CHECK_INT(regulars, 1);
        CHECK_INT(model_draws, ways[i] == SHADOW_MODEL);
        CHECK_INT(object_draws, ways[i] != SHADOW_MODEL);
        CHECK_INT(_stack_size_, 1);
        njUnitMatrix(&want);
        njTranslate(&want, 1.0F, 2.0F, 3.0F);
        njRotateZ(&want, 0x300);
        njRotateX(&want, 0x100);
        njRotateY(&want, 0x200);
        if (ways[i] == SHADOW_TWICE) {
            njScale(&want, 2.0F, 2.0F, 2.0F);
        }
        njScale(&want, 2.0F, 2.0F, 1.6F);
        same_matrix(&want);
    }
}

TEST(a_placed_shadow_skips_turns_of_0)
{
    struct shadow_place place = {{0.0F, 0.0F, 0.0F}, 0, 0, 0, 1.0F,
                                 SHADOW_OBJECT};
    NJS_MATRIX want;

    njInitMatrix(room, 4, 0);
    shadow_draw_placed(&place);
    njUnitMatrix(&want);
    njScale(&want, 1.0F, 1.0F, SHADOW_LENGTH);
    same_matrix(&want);
}

/* ---- the shadow record ---------------------------------------------------------- */

static struct shadow record;
static int splashes;
static int ripples;
static Uint8 ripple_player;
static NJS_POINT3 ripple_pos;
static Angle ripple_ang[3];

void player_make_splash(struct task_work *w)
{
    CHECK_PTR(w, &work);
    splashes++;
}

void player_make_ripple(Uint8 player, NJS_POINT3 *pos, Angle *ang)
{
    ripples++;
    ripple_player = player;
    ripple_pos = *pos;
    memcpy(ripple_ang, ang, sizeof ripple_ang);
}

static void update(void)
{
    njInitMatrix(room, 4, 0);
    shadow_update(&work, &record);
}

static void shadow_setup(void)
{
    setup();
    memset(&record, 0, sizeof record);
    memset(replies, 0, sizeof replies);
    work.pos.x = 1.0F;
    work.pos.y = 30.0F;
    work.pos.z = 3.0F;
    work.ang.y = 0x1000;
    PLAYER_VARS(&work)->player = 3;
    record.scale = 2.0F;
}

TEST(an_update_finds_the_surfaces_above_and_below)
{
    shadow_setup();
    put(0, 0x100, NULL);
    put(1, 0x200, NULL);
    heights(0, 10.0F, 50.0F);
    heights(1, 20.0F, 60.0F);
    replies[1].below.ang_x = 0x44;
    replies[1].below.ang_z = 0x55;
    update();
    CHECK_FLOAT(near_radius, 200.0F);
    CHECK_FLOAT(near_pos.y, 30.0F);
    /* the query looks from 1 over the task */
    CHECK_FLOAT(asked_pos.y, 31.0F);
    CHECK_FLOAT(record.above, 50.0F);
    CHECK_INT(record.above_flags, 0x100);
    CHECK_FLOAT(record.below, 20.0F);
    CHECK_INT(record.below_flags, 0x200);
    CHECK_INT(record.ang_x, 0x44);
    CHECK_INT(record.ang_z, 0x55);
    CHECK_INT(splashes, 0);
    CHECK_INT(ripples, 0);
}

TEST(an_update_with_nothing_found)
{
    shadow_setup();
    record.ang_x = 9;
    record.above_flags = 0x10;
    record.below_flags = 0x20;
    update();
    CHECK_FLOAT(record.above, GROUND_FAR);
    CHECK_FLOAT(record.below, -GROUND_FAR);
    CHECK_INT(record.above_flags, 0);
    CHECK_INT(record.below_flags, 0);
    CHECK_INT(record.last_above_flags, 0x10);
    CHECK_INT(record.last_below_flags, 0x20);
    /* the slope stays from before */
    CHECK_INT(record.ang_x, 9);
    CHECK_INT(placements, 0);
}

TEST(an_update_takes_surfaces_by_the_query_point)
{
    shadow_setup();
    put(0, 0, NULL);
    /* under 31 and over it: a below at 31 counts, an above at 31 not */
    heights(0, 31.0F, 31.0F);
    update();
    CHECK_FLOAT(record.below, 31.0F);
    CHECK_FLOAT(record.above, GROUND_FAR);
    heights(0, 31.5F, 31.5F);
    update();
    CHECK_FLOAT(record.below, -GROUND_FAR);
    CHECK_FLOAT(record.above, 31.5F);
    /* found must be TRUE */
    heights(0, 10.0F, 50.0F);
    replies[0].below.found = 2;
    replies[0].above.found = FALSE;
    update();
    CHECK_FLOAT(record.below, -GROUND_FAR);
    CHECK_FLOAT(record.above, GROUND_FAR);
    replies[0].result = FALSE;
    update();
    CHECK_FLOAT(record.below, -GROUND_FAR);
}

TEST(an_update_keeps_the_nearest_of_ties_first)
{
    shadow_setup();
    put(0, 0x1, NULL);
    put(1, 0x2, NULL);
    heights(0, 10.0F, 50.0F);
    heights(1, 10.0F, 50.0F);
    update();
    CHECK_INT(record.above_flags, 0x1);
    CHECK_INT(record.below_flags, 0x1);
    CHECK_INT(record.ang_x, 1);
}

TEST(an_update_sees_liquid_above_through_its_model)
{
    shadow_setup();
    put(0, WORLD_WATER, NULL);
    heights(0, 10.0F, 40.0F);
    update();
    CHECK_INT(model_asks[0], 1);
    CHECK_FLOAT(record.above, 40.0F);
    CHECK_INT(record.above_flags, WORLD_WATER);
    /* the mesh test runs for liquid too, and its floor is taken */
    CHECK_INT(asks[0], 1);
    CHECK_FLOAT(record.below, 10.0F);
    CHECK_INT(record.below_flags, WORLD_WATER);
    /* the model's surface over the point alone counts */
    shadow_setup();
    put(0, WORLD_THICK_LIQUID, NULL);
    heights(0, 10.0F, 31.0F);
    replies[0].above.found = TRUE;
    update();
    CHECK_FLOAT(record.above, GROUND_FAR);
    shadow_setup();
    put(0, WORLD_WATER, NULL);
    heights(0, 10.0F, 40.0F);
    replies[0].above.found = 3;
    update();
    CHECK_FLOAT(record.above, GROUND_FAR);
}

TEST(an_update_takes_a_moving_tasks_surfaces_within_reach)
{
    shadow_setup();
    put(0, 0, moving(0, 5.0F));
    heights(0, 10.0F, 50.0F);
    objects[0].pos[0] = 1.0F + 30.0F;
    objects[0].pos[2] = 3.0F;
    objects[0].scl[0] = 3.0F;
    update();
    CHECK_FLOAT(record.below, 15.0F);
    CHECK_FLOAT(record.above, 55.0F);
    objects[0].pos[0] = 1.0F + 30.5F;
    update();
    CHECK_FLOAT(record.below, -GROUND_FAR);
    objects[0].scl[0] = 1.0F;
    objects[0].scl[2] = 3.1F;
    update();
    CHECK_FLOAT(record.below, 15.0F);
    objects[0].scl[2] = 1.0F;
    objects[0].scl[1] = 3.1F;
    update();
    CHECK_FLOAT(record.below, 15.0F);
    /* the speed moves it past the point */
    forces[0].speed.y = 21.5F;
    update();
    CHECK_FLOAT(record.below, -GROUND_FAR);
    owners[0].force = NULL;
    update();
    CHECK_FLOAT(record.below, 10.0F);
}

TEST(a_liquid_tasks_object_takes_no_reach)
{
    shadow_setup();
    put(0, WORLD_WATER, &owners[0]);
    owners[0].force = NULL;
    heights(0, 10.0F, 50.0F);
    objects[0].pos[0] = 5000.0F;
    update();
    CHECK_FLOAT(record.above, 50.0F);
    CHECK_FLOAT(record.below, 10.0F);
}

TEST(entering_liquid_splashes_once_and_ripples_while_in)
{
    shadow_setup();
    record.above_flags = WORLD_WATER;
    record.above = 44.0F;
    record.ang_x = 0x12;
    record.ang_z = 0x34;
    update();
    CHECK_INT(splashes, 1);
    CHECK_INT(ripples, 1);
    CHECK_INT(ripple_player, 3);
    CHECK_FLOAT(ripple_pos.x, 1.0F);
    CHECK_FLOAT(ripple_pos.y, 44.0F);
    CHECK_FLOAT(ripple_pos.z, 3.0F);
    CHECK_INT(ripple_ang[0], 0x12);
    CHECK_INT(ripple_ang[1], 0x1000);
    CHECK_INT(ripple_ang[2], 0x34);
    CHECK_INT(record.last_above_flags, WORLD_WATER);
    /* still in: ripples, no splash */
    record.above_flags = WORLD_THICK_LIQUID;
    update();
    CHECK_INT(splashes, 1);
    CHECK_INT(ripples, 2);
    /* out */
    update();
    CHECK_INT(ripples, 2);
}

TEST(the_record_draws_its_shadow_within_20000)
{
    shadow_setup();
    put(0, 0, NULL);
    heights(0, 10.0F, 50.0F);
    record.ang_x = 0;
    replies[0].below.ang_x = 0x40;
    replies[0].below.ang_z = 0x50;
#ifdef SA_US
    frame_step = 0;
    object_draws = regulars = 0;
    update();
    CHECK_INT(object_draws, 1);
    CHECK_INT(regulars, 1);
    CHECK_INT(_stack_size_, 1);
    {
        NJS_MATRIX want;
        Float scale = shadow_size(2.0F, 21.0F);

        njUnitMatrix(&want);
        njTranslate(&want, 1.0F, 10.0F + SHADOW_LIFT, 3.0F);
        njRotateZ(&want, 0x50);
        njRotateX(&want, 0x40);
        njRotateY(&want, -0x1000);
        njScale(&want, scale, scale, scale * SHADOW_LENGTH);
        same_matrix(&want);
    }
    /* not on a frame's later steps */
    frame_step = 1;
    update();
    CHECK_INT(object_draws, 1);
    frame_step = 0;
    /* none beyond 20000 below */
    heights(0, 30.0F - 20000.0F, 50.0F);
    update();
    CHECK_INT(object_draws, 1);
    heights(0, 30.0F - 19999.0F, 50.0F);
    update();
    CHECK_INT(object_draws, 2);
#else
    update();
    CHECK_INT(placements, 1);
    CHECK_FLOAT(placed.pos.x, 1.0F);
    CHECK_FLOAT(placed.pos.y, 10.0F + SHADOW_LIFT);
    CHECK_FLOAT(placed.pos.z, 3.0F);
    CHECK_INT(placed.ang_z, 0x50);
    CHECK_INT(placed.ang_x, 0x40);
    CHECK_INT(placed.ang_y, -0x1000);
    /* measured from the query's point, 1 over the task */
    CHECK_FLOAT(placed.scale, shadow_size(2.0F, 21.0F));
    CHECK_INT(placed.way, SHADOW_OBJECT);
    heights(0, 31.0F - 20000.0F, 50.0F);
    update();
    CHECK_INT(placements, 1);
    heights(0, 31.0F - 19999.0F, 50.0F);
    update();
    CHECK_INT(placements, 2);
#endif
}
