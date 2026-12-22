/* src/object/helpers.c: the routines the objects share */
#include <stdlib.h>

/* rand gives what the test sets */
static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#define rand test_rand
#include "object/helpers.c"
#undef rand

#include "fakes/xmtrx.h"

static NJS_MATRIX stack[8];
static NJS_POINT3 at[8]; /* where each draw put 0, 0, 0 */
static NJS_POINT3 tip[8]; /* and 1, 1, 1 */
static const void *what[8];
static int draws;
static NJS_TEXLIST texlist;
static NJS_TEXLIST *texlist_set;
static Float drawn_frame;

static void draw_at(const void *object)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 one = {1.0F, 1.0F, 1.0F};

    CHECK(draws < 8);
    njCalcPoint(NULL, &zero, &at[draws]);
    njCalcPoint(NULL, &one, &tip[draws]);
    what[draws++] = object;
}

void draw_tree(NJS_OBJECT *object)
{
    draw_at(object);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    draw_at(action);
    drawn_frame = frame;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    draw_at(object);
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist_set = list;
    return 1;
}

static void setup(void)
{
    draws = 0;
    frame_step = 1;
    njInitMatrix(stack, 8, 0);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

TEST(vectors)
{
    NJS_VECTOR a = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR b = {10.0F, -20.0F, 5.0F};
    NJS_VECTOR out;
    Angle from[3] = {1, 2, 3}, to[3];

    vector_add(&a, &b, &out);
    check_point(&out, 11.0F, -18.0F, 8.0F);
    vector_sub(&a.x, &b.x, &out.x);
    check_point(&out, -9.0F, 22.0F, -2.0F);
    vector_between(&a, &b, &out);
    check_point(&out, 9.0F, -22.0F, 2.0F);
    vector_copy(&a.x, &out.x);
    check_point(&out, 1.0F, 2.0F, 3.0F);
    vector_clear(&out.x);
    check_point(&out, 0.0F, 0.0F, 0.0F);
    vector_cross(&a, &b, &out);
    check_point(&out, 70.0F, 25.0F, -40.0F);
    CHECK_FLOAT(vector_dot(&a, &b), -15.0F);
    CHECK_NEAR(vector_length(&a), 3.7417F, 0.001F);
    CHECK_FLOAT(vector_distance2(&a, &b), 81.0F + 484.0F + 4.0F);
    angles_copy(from, to);
    CHECK_INT(to[0], 1);
    CHECK_INT(to[1], 2);
    CHECK_INT(to[2], 3);
}

TEST(normalize_and_cosine)
{
    NJS_VECTOR a = {0.0F, 0.0F, 5.0F};
    NJS_VECTOR b = {3.0F, 0.0F, 3.0F};

    CHECK_NEAR(vector_cos(&a, &b), 0.7071F, 0.001F);
    check_point(&a, 0.0F, 0.0F, 1.0F);
    check_point(&b, 0.7071F, 0.0F, 0.7071F);
    a.x = 0.0F;
    a.y = -4.0F;
    a.z = 3.0F;
    CHECK_NEAR(vector_normalize(&a), 5.0F, 0.001F);
    check_point(&a, 0.0F, -0.8F, 0.6F);
    a.x = a.z = 0.0F;
    a.y = -0.0000001F;
    CHECK_NEAR(vector_normalize(&a), 0.0F, 0.00001F);
    check_point(&a, 0.0F, 1.0F, 0.0F);
}

/* aim's angles turn its axis onto the vector */
TEST(aims_turn_their_axis_onto_the_vector)
{
    static NJS_VECTOR ways[] = {
        {1.0F, 2.0F, 2.0F},   {-2.0F, 1.0F, 2.0F}, {2.0F, -2.0F, -1.0F},
        {-1.0F, -2.0F, 2.0F}, {3.0F, 0.0F, 0.0F},  {0.0F, 0.0F, -3.0F},
        {0.0F, 3.0F, 0.0F},
    };
    int i;

    for (i = 0; i < 7; i++) {
        NJS_VECTOR *way = &ways[i];
        NJS_MATRIX matrix;
        NJS_VECTOR out;
        NJS_VECTOR x = {3.0F, 0.0F, 0.0F};
        NJS_VECTOR y = {0.0F, 3.0F, 0.0F};
        NJS_VECTOR z = {0.0F, 0.0F, 3.0F};
        Angle first, second;

        vector_aim_z(way, &first, &second);
        njUnitMatrix(&matrix);
        njRotateX(&matrix, first);
        njRotateY(&matrix, second);
        njCalcVector(&matrix, &z, &out);
        check_point(&out, way->x, way->y, way->z);
        vector_aim_y(way, &first, &second);
        njUnitMatrix(&matrix);
        njRotateZ(&matrix, second);
        njRotateX(&matrix, first);
        njCalcVector(&matrix, &y, &out);
        check_point(&out, way->x, way->y, way->z);
        vector_aim_x(way, &first, &second);
        njUnitMatrix(&matrix);
        njRotateY(&matrix, first);
        njRotateZ(&matrix, second);
        njCalcVector(&matrix, &x, &out);
        check_point(&out, way->x, way->y, way->z);
    }
}

TEST(reflect)
{
    NJS_VECTOR way = {3.0F, -4.0F, 0.0F};
    NJS_VECTOR up = {0.0F, 1.0F, 0.0F};
    NJS_VECTOR slope = {0.6F, 0.0F, 0.8F};
    NJS_VECTOR out;

    CHECK_NEAR(vector_reflect(&way, &up, &out), 0.8F, 0.001F);
    check_point(&out, 3.0F, 4.0F, 0.0F);
    CHECK_NEAR(vector_reflect(&way, &slope, &out), 0.36F, 0.001F);
    check_point(&out, 0.84F, -4.0F, -2.88F);
}

static struct task task;
static struct task_work work;
static int leaves;

static void draw(struct task *drawn)
{
    CHECK_PTR(drawn, &task);
    draw_at(drawn);
}

Bool placement_try_leave(struct task *left)
{
    CHECK_PTR(left, &task);
    CHECK_INT(draws, 1); /* after the draw */
    leaves++;
    return TRUE;
}

static void setup_task(void)
{
    setup();
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.draw = draw;
}

TEST(steps_that_draw)
{
    setup_task();
    object_step_draw(&task);
    CHECK_INT(draws, 1);
    CHECK_INT(leaves, 0);
    draws = 0;
    object_step_draw_range(&task);
    CHECK_INT(draws, 1);
    CHECK_INT(leaves, 1);
}

TEST(object_draws)
{
    static NJS_OBJECT object;
    static NJS_MOTION motion;
    static NJS_ACTION action = {&object, &motion};
    NJS_MATRIX matrix;
    NJS_POINT3 one = {1.0F, 1.0F, 1.0F};
    NJS_POINT3 want;

    setup_task();
    work.pos.x = 10.0F;
    work.pos.y = 20.0F;
    work.pos.z = 30.0F;
    work.ang.x = 0x1100;
    work.ang.y = 0x2300;
    work.ang.z = 0x0700;
    work.scl.x = 2.0F;
    work.scl.y = 3.0F;
    work.scl.z = 4.0F;
    MODEL(&work)->object = &object;
    MODEL(&work)->texlist = &texlist;
    njUnitMatrix(&matrix);
    njTranslate(&matrix, 10.0F, 20.0F, 30.0F);
    njRotateZ(&matrix, 0x0700);
    njRotateX(&matrix, 0x1100);
    njRotateY(&matrix, 0x2300);
    njCalcPoint(&matrix, &one, &want);
    object_draw_model(&task);
    CHECK_PTR(texlist_set, &texlist);
    CHECK_PTR(what[0], &object);
    check_point(&tip[0], want.x, want.y, want.z);
    CHECK_INT(_stack_size_, 1);
    texlist_set = NULL;
    memset(&work.vars, 0, sizeof work.vars);
    ACTION(&work)->action = &action;
    ACTION(&work)->texlist = &texlist;
    motion.nbFrame = 3;
    object_draw_action(&task);
    CHECK_PTR(texlist_set, &texlist);
    check_point(&tip[1], want.x, want.y, want.z);
    CHECK_FLOAT(drawn_frame, 1.0F);
    object_draw_action(&task);
    CHECK_FLOAT(drawn_frame, 2.0F);
    object_draw_action(&task);
    CHECK_FLOAT(drawn_frame, 0.0F);
    CHECK_FLOAT(ACTION(&work)->frame, 0.0F);
    CHECK_INT(_stack_size_, 1);
    memset(&work.vars, 0, sizeof work.vars);
    MODEL(&work)->object = &object;
    MODEL(&work)->texlist = &texlist;
    texlist_set = NULL;
    njScale(&matrix, 2.0F, 3.0F, 4.0F);
    njCalcPoint(&matrix, &one, &want);
    object_draw_model_scaled(&task);
    CHECK_PTR(texlist_set, &texlist);
    check_point(&tip[4], want.x, want.y, want.z);
    CHECK_INT(_stack_size_, 1);
}

TEST(debug_draws)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    NJS_VECTOR way = {0.0F, 0.0F, 5.0F};

    setup();
    arrow_draw(&pos, &way);
    check_point(&at[0], 10.0F, 20.0F, 30.0F);
    check_point(&tip[0], 11.0F, 21.0F, 35.0F);
    CHECK_PTR(what[0], &arrow_z);
    way.x = 3.0F;
    way.y = 4.0F;
    way.z = 0.0F;
    arrow_draw_y(&pos, &way);
    CHECK_PTR(what[1], &arrow_y);
    /* 0, 5, 0 lands on 3, 4, 0, and 1, 0, 0 on 0.8, -0.6, 0 */
    check_point(&tip[1], 10.0F + 3.8F, 20.0F + 3.4F, 31.0F);
    marker_draw(&pos, 5.0F);
    CHECK_PTR(what[2], &marker_object);
    check_point(&tip[2], 10.5F, 20.5F, 30.5F);
    CHECK_INT(_stack_size_, 1);
    frame_step = 0;
    arrow_draw(&pos, &way);
    arrow_draw_y(&pos, &way);
    marker_draw(&pos, 5.0F);
    CHECK_INT(draws, 3);
}

/* ways that turn an arrow about x */
TEST(arrows_turned_up)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    NJS_VECTOR way = {0.0F, 3.0F, 4.0F};

    setup();
    arrow_draw(&pos, &way);
    check_point(&tip[0], 11.0F, 20.0F + 0.8F + 3.0F, 30.0F - 0.6F + 4.0F);
    way.y = 4.0F;
    way.z = 3.0F;
    arrow_draw_y(&pos, &way);
    check_point(&tip[1], 11.0F, 20.0F + 4.0F - 0.6F, 30.0F + 3.0F + 0.8F);
}

TEST(a_touch_reports_on_the_second_call)
{
    static struct collision_work own, other;
    static struct collision_shape shapes[2];
    static struct task owner;
    static struct task_work owner_work;
    struct touch touch;

    setup_task();
    work.collision = &own;
    own.hit = &other;
    own.hit_shape = 1;
    other.shapes = shapes;
    other.owner = &owner;
    owner.work = &owner_work;
    PLAYER_VARS(&owner_work)->character = 5;
    shapes[1].center.x = 1.0F;
    shapes[1].center.y = 2.0F;
    shapes[1].center.z = 3.0F;
    CHECK_INT(object_touch_moved(&work, &touch), 0); /* not hurt */
    work.flags = COLLISION_DAMAGED;
    work.tick = TICK_NO_WORLD;
    CHECK_INT(object_touch_moved(&work, &touch), 0);
    CHECK_INT(work.tick, TICK_TOUCHED | TICK_NO_WORLD);
    shapes[1].center.x = 5.0F;
    shapes[1].center.y = 4.0F;
    shapes[1].center.z = 2.0F;
    CHECK_INT(object_touch_moved(&work, &touch), 1 << 5);
    check_point(&touch.moved, 4.0F, 2.0F, -1.0F);
    CHECK_PTR(touch.by.owner, &owner);
    /* the call after a report drops the touch */
    CHECK_INT(object_touch_moved(&work, &touch), 0);
    CHECK_INT(work.tick, TICK_NO_WORLD);
    /* another shape, or none, drops it too */
    object_touch_moved(&work, &touch);
    own.hit_shape = 0;
    CHECK_INT(object_touch_moved(&work, &touch), 0);
    CHECK_INT(work.tick, TICK_NO_WORLD);
    object_touch_moved(&work, &touch);
    work.flags = 0;
    CHECK_INT(object_touch_moved(&work, &touch), 0);
    CHECK_INT(work.tick, TICK_NO_WORLD);
}

TEST(a_pick_goes_by_the_weights)
{
    static Float table[] = {0.25F, 7.0F, 0.5F, 8.0F, 0.0F};
    static const Float picks[][2] = {
        {0.0F, 7.0F},  {0.24F, 7.0F}, {0.26F, 8.0F},
        {0.74F, 8.0F}, {0.76F, 0.0F},
    };
    Float nothing = 0.0F;
    int i;

    for (i = 0; i < 5; i++) {
        next_random = (int)(picks[i][0] / RAND_SCALE);
        CHECK_INT(item_pick(table), (int)picks[i][1]);
    }
    next_random = 0;
    CHECK_INT(item_pick(&nothing), 0);
    next_random = (int)(0.25F / RAND_SCALE); /* a pick of the weight itself */
    CHECK_INT(item_pick(table), 8);
}

static int scattered, boxed;
static Float left_y;

void ring_scatter(Float x, Float y, Float z, int count)
{
    CHECK_FLOAT(x, 1.0F);
    CHECK_FLOAT(z, 3.0F);
    left_y = y;
    scattered = count;
}

void item_box_create(NJS_POINT3 *pos, enum item_kind kind)
{
    left_y = pos->y;
    boxed = kind;
}

TEST(drops)
{
    static const int kinds[][3] = {
        {DROP_RING, 1, -1},
        {DROP_5_RINGS, 5, -1},
        {DROP_10_RINGS, 10, -1},
        {DROP_RANDOM_RINGS, 0, ITEM_RANDOMRING},
        {DROP_1UP, 0, ITEM_1UP},
        {0, 0, -1},
        {5, 0, -1},
        {7, 0, -1},
    };
    int i;

    setup_task();
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    for (i = 0; i < 8; i++) {
        scattered = 0;
        boxed = -1;
        left_y = 0.0F;
        CHECK_INT(item_drop(&work, kinds[i][0]), TRUE);
        CHECK_INT(scattered, kinds[i][1]);
        CHECK_INT(boxed, kinds[i][2]);
        CHECK_FLOAT(left_y, i < 5 ? 2.0F : 0.0F);
    }
}

TEST(a_polygon_holds_what_lies_inside)
{
    static NJS_POINT3 square[4] = {{0.0F, 0.0F, 0.0F},
                                   {4.0F, 0.0F, 0.0F},
                                   {4.0F, 4.0F, 0.0F},
                                   {0.0F, 4.0F, 0.0F}};
    NJS_VECTOR toward = {0.0F, 0.0F, 1.0F};
    NJS_VECTOR away = {0.0F, 0.0F, -1.0F};
    static const Float points[][3] = {
        {2.0F, 2.0F, 1.0F}, {0.1F, 3.9F, 1.0F},  {-0.1F, 2.0F, 0.0F},
        {4.1F, 2.0F, 0.0F}, {2.0F, -0.1F, 0.0F}, {2.0F, 4.1F, 0.0F},
        {0.0F, 2.0F, 0.0F}, {0.0F, 0.0F, 0.0F},
    };
    int i;

    for (i = 0; i < 8; i++) {
        NJS_POINT3 point = {points[i][0], points[i][1], 0.0F};

        CHECK_INT(polygon_contains(&point, square, &toward, 4),
                  (int)points[i][2]);
        CHECK_INT(polygon_contains(&point, square, &away, 4), FALSE);
    }
}

TEST(a_polygon_facing_x)
{
    NJS_POINT3 square[4] = {{5.0F, 0.0F, 0.0F},
                            {5.0F, 4.0F, 0.0F},
                            {5.0F, 4.0F, 4.0F},
                            {5.0F, 0.0F, 4.0F}};
    NJS_VECTOR toward = {1.0F, 0.0F, 0.0F};
    NJS_POINT3 point = {5.0F, 2.0F, 2.0F};

    CHECK_INT(polygon_contains(&point, square, &toward, 4), TRUE);
    point.z = 4.5F;
    CHECK_INT(polygon_contains(&point, square, &toward, 4), FALSE);
}

/* each turn must come to more than a millionth */
TEST(a_polygon_with_the_least_turns)
{
    NJS_POINT3 corners[4] = {{1.0F, 0.0F, 0.0F},
                             {0.0F, 1.0F, 0.0F},
                             {-1.0F, 0.0F, 0.0F},
                             {0.0F, -1.0F, 0.0F}};
    NJS_VECTOR toward = {0.0F, 0.0F, 0.000001F};
    NJS_POINT3 point = {0.0F, 0.0F, 0.0F};

    CHECK_INT(polygon_contains(&point, corners, &toward, 4), FALSE);
    toward.z = 0.0000011F;
    CHECK_INT(polygon_contains(&point, corners, &toward, 4), TRUE);
}

TEST(a_polygon_of_seven)
{
    NJS_POINT3 corners[7];
    NJS_VECTOR toward = {0.0F, 0.0F, 1.0F};
    NJS_POINT3 point = {0.0F, 0.0F, 0.0F};
    int i;

    for (i = 0; i < 7; i++) {
        corners[i].x = 10.0F * njCos(i * 0x10000 / 7);
        corners[i].y = 10.0F * njSin(i * 0x10000 / 7);
        corners[i].z = 0.0F;
    }
    CHECK_INT(polygon_contains(&point, corners, &toward, 7), TRUE);
    point.x = 9.9F;
    CHECK_INT(polygon_contains(&point, corners, &toward, 7), TRUE);
    point.y = 1.0F;
    CHECK_INT(polygon_contains(&point, corners, &toward, 7), FALSE);
}

TEST(words)
{
    Sint32 from[3] = {1, 2, 3}, to[3] = {9, 9, 9};

    words_copy(from, to, 0);
    CHECK_INT(to[0], 9);
    words_copy(from, to, 2);
    CHECK_INT(to[0], 1);
    CHECK_INT(to[1], 2);
    CHECK_INT(to[2], 9);
}

static struct task_work *near_work;
static Float near_range;
static int is_near;

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &work.pos);
    near_range = radius;
    return is_near;
}

static NJS_OBJECT pool_object;
static Bool pool_empty;
static int added;

NJS_OBJECT *world_object_alloc(void)
{
    memset(&pool_object, 0xff, sizeof pool_object);
    return pool_empty ? NULL : &pool_object;
}

void world_add(Sint32 flags, struct task *from, NJS_OBJECT *object)
{
    CHECK_INT(flags, 0);
    CHECK_PTR(from, &task);
    CHECK_PTR(object, &pool_object);
    added++;
}

static void check_posed(Float x, Angle first)
{
    CHECK_FLOAT(pool_object.pos[0], x);
    CHECK_FLOAT(pool_object.pos[1], x + 1.0F);
    CHECK_FLOAT(pool_object.pos[2], x + 2.0F);
    CHECK_INT(pool_object.ang[0], first);
    CHECK_INT(pool_object.ang[1], first + 1);
    CHECK_INT(pool_object.ang[2], first + 2);
}

static void pose(Float x, Angle first)
{
    work.pos.x = x;
    work.pos.y = x + 1.0F;
    work.pos.z = x + 2.0F;
    work.ang.x = first;
    work.ang.y = first + 1;
    work.ang.z = first + 2;
}

TEST(a_world_model_follows_its_task)
{
    static NJS_MODEL model;

    setup_task();
    model.r = 5.0F;
    pose(1.0F, 100);
    CHECK_PTR(object_add_world_model(&task, &model), &pool_object);
    CHECK_INT(added, 1);
    CHECK_INT(pool_object.evalflags, NJD_EVAL_BREAK);
    CHECK_FLOAT(pool_object.scl[0], 1.0F);
    CHECK_FLOAT(pool_object.scl[1], 1.0F);
    CHECK_FLOAT(pool_object.scl[2], 1.0F);
    CHECK_PTR(pool_object.model, &model);
    CHECK_PTR(pool_object.child, NULL);
    CHECK_PTR(pool_object.sibling, NULL);
    check_posed(1.0F, 100);
    pose(20.0F, 200);
    object_world_follow(&work, &pool_object); /* no player near */
    CHECK_FLOAT(near_range, 25.0F);
    CHECK_INT(work.flags, 0);
    check_posed(1.0F, 100);
    is_near = TRUE;
    object_world_test(&work, &pool_object);
    CHECK_INT(work.flags, WORLD_TESTED);
    check_posed(1.0F, 100);
    work.flags = 0;
    object_world_follow(&work, &pool_object);
    CHECK_INT(work.flags, WORLD_TESTED);
    check_posed(20.0F, 200);
    is_near = FALSE;
    work.flags |= 1;
    object_world_follow(&work, &pool_object);
    CHECK_INT(work.flags, 1 & ~WORLD_TESTED);
    work.flags = WORLD_TESTED | 1;
    object_world_test(&work, &pool_object);
    CHECK_INT(work.flags, 1 & ~WORLD_TESTED);
}

TEST(an_empty_world_pool_marks_the_task)
{
    setup_task();
    pool_empty = TRUE;
    is_near = TRUE;
    CHECK_PTR(object_add_world_model(&task, NULL), NULL);
    CHECK_INT(work.tick, TICK_NO_WORLD);
    CHECK_INT(added, 0);
    object_world_follow(&work, NULL); /* neither reads the object */
    object_world_test(&work, NULL);
    CHECK_INT(work.flags, 0);
}

TEST(a_world_object_is_tested_near_a_player)
{
    static NJS_MODEL model;
    static NJS_OBJECT object;

    setup_task();
    model.r = 5.0F;
    object.model = &model;
    is_near = 1;
    object_world_test(&work, &object);
    CHECK_FLOAT(near_range, 5.0F + WORLD_REACH);
    CHECK(work.flags & WORLD_TESTED);
    is_near = 0;
}

TEST(shapes_on_and_off)
{
    static struct collision_work collision;
    static struct collision_shape shapes[3];

    setup_task();
    work.collision = &collision;
    collision.shapes = shapes;
    collision.count = 2;
    shapes[0].flags = 1;
    collision_shapes_off(&work);
    CHECK_INT(shapes[0].flags, SHAPE_OFF | 1);
    CHECK_INT(shapes[1].flags, SHAPE_OFF);
    CHECK_INT(shapes[2].flags, 0);
    shapes[2].flags = SHAPE_OFF;
    collision_shapes_on(&work);
    CHECK_INT(shapes[0].flags, 1);
    CHECK_INT(shapes[1].flags, 0);
    CHECK_INT(shapes[2].flags, SHAPE_OFF);
    collision.count = 0;
    collision_shapes_off(&work);
    CHECK_INT(shapes[0].flags, 1);
}

TEST(an_action_wraps_at_both_ends)
{
    NJS_MOTION motion = {0};
    NJS_ACTION action = {NULL, &motion};
    Float frame = 8.0F;

    motion.nbFrame = 10;
    action_advance(&action, &frame, 1.5F);
    CHECK_FLOAT(frame, 9.5F);
    action_advance(&action, &frame, 0.5F);
    CHECK_FLOAT(frame, 0.0F);
    action_advance(&action, &frame, 0.0F);
    CHECK_FLOAT(frame, 0.0F);
    action_advance(&action, &frame, -0.5F);
    CHECK_FLOAT(frame, 9.5F);
    action_advance(&action, &frame, 1.0F);
    CHECK_FLOAT(frame, 0.5F);
}

static struct task players[2];
static struct task_work player_works[2];
static struct collision_work player_collisions[2];
static struct collision_shape player_shapes[2];
static Bool player_missing[2];

struct task *player_get_task(Uint8 player)
{
    return player_missing[player] ? NULL : &players[player];
}

TEST(which_players_are_near)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    int i;

    for (i = 0; i < 2; i++) {
        players[i].work = &player_works[i];
        player_works[i].collision = &player_collisions[i];
        player_collisions[i].shapes = &player_shapes[i];
    }
    player_shapes[0].center.x = 4.0F; /* 3, 4, 0 off */
    player_shapes[0].center.y = 6.0F;
    player_shapes[0].center.z = 3.0F;
    player_shapes[1].center.x = 1.0F;
    player_shapes[1].center.y = 2.0F;
    player_shapes[1].center.z = 9.0F;
    CHECK_INT(players_near(&pos, 25.0F), 0);
    CHECK_INT(players_near(&pos, 25.1F), 1);
    CHECK_INT(players_near(&pos, 36.1F), 3);
    player_missing[0] = TRUE;
    CHECK_INT(players_near(&pos, 36.1F), 2);
    player_missing[1] = TRUE;
    CHECK_INT(players_near(&pos, 1e9F), 0);
}

TEST(a_jump_lands_where_it_aims)
{
    static const Float targets[][3] = {{30.0F, 5.0F, 40.0F},
                                       {-30.0F, -5.0F, 7.0F},
                                       {0.0F, 9.0F, 0.0F},
                                       {-8.0F, 0.0F, -40.0F}};
    int i, step;

    for (i = 0; i < 4; i++) {
        struct jump jump = {0};
        Float time = 0.0F;

        jump.pos.x = 1.0F;
        jump.pos.y = 2.0F;
        jump.pos.z = 3.0F;
        jump.target.x = targets[i][0];
        jump.target.y = targets[i][1];
        jump.target.z = targets[i][2];
        jump.gravity = 0.5F;
        jump.steps = 20;
        jump_aim(&jump);
        CHECK_NEAR(jump.speed.x * 20.0F, targets[i][0] - 1.0F, 0.1F);
        CHECK_NEAR(jump.speed.z * 20.0F, targets[i][2] - 3.0F, 0.1F);
        /* the height, under the pull, after the whole time */
        time = 20.0F;
        CHECK_NEAR((jump.speed.y * time) - (0.25F * time * time),
                   targets[i][1] - 2.0F, 0.1F);
        for (step = 0; step < 20; step++) {
            CHECK_INT(jump_landed(&jump), JUMP_FLYING);
        }
        jump.pos.x = targets[i][0] + 1.2F;
        jump.pos.y = targets[i][1] - 1.2F;
        jump.pos.z = targets[i][2];
        CHECK_INT(jump_landed(&jump), JUMP_ON_TARGET);
        jump.pos.z = targets[i][2] - 1.2F;
        CHECK_INT(jump_landed(&jump), JUMP_OFF_TARGET);
        CHECK_INT(jump.steps, -2);
    }
}

TEST(a_jump_lands_nearer_than_its_range)
{
    struct jump jump = {0};

    jump.target.x = LANDED_RANGE;
    CHECK_INT(jump_landed(&jump), JUMP_OFF_TARGET);
    jump.target.x = LANDED_RANGE * 0.999F;
    CHECK_INT(jump_landed(&jump), JUMP_ON_TARGET);
}

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

TEST(stages_before_the_bosses)
{
    int stage;

    for (stage = 0; stage < 45; stage++) {
        stage_act = (Uint16)((stage << 8) | 2);
        CHECK_INT(stage_before_bosses(), stage < STAGE_CHAOS0);
    }
}

static struct player record;
static Bool has_history;

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(player, 1);
    CHECK_INT(steps, 12);
    if (has_history) {
        pos->x = 10.0F;
        pos->y = 20.0F;
        pos->z = 30.0F;
        ang->x = 0;
        ang->y = 0x1234;
        ang->z = 0x4000;
    }
    return has_history;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 1);
    return &record;
}

/* calls the port's helper makes, on the host as matrix calls */
TEST(a_players_middle_stands_up_its_own_y)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    struct angles ang;

    setup();
    CHECK_INT(player_get_middle(1, 12, &pos, &ang), FALSE);
    check_point(&pos, 0.0F, 0.0F, 0.0F);
    has_history = TRUE;
    record.consts.height = 8.0F;
    CHECK_INT(player_get_middle(1, 12, &pos, &ang), TRUE);
    check_point(&pos, 6.0F, 20.0F, 30.0F); /* rolled over onto its side */
}

/* the point of the plane nearest, for a unit normal */
Float njDistanceP2PL(NJS_POINT3 *point, NJS_PLANE *plane, NJS_POINT3 *near)
{
    Float along = ((point->x - plane->px) * plane->vx) +
                  ((point->y - plane->py) * plane->vy) +
                  ((point->z - plane->pz) * plane->vz);

    near->x = point->x - (along * plane->vx);
    near->y = point->y - (along * plane->vy);
    near->z = point->z - (along * plane->vz);
    return along;
}

static int reflections;

void njMirror(NJS_MATRIX *matrix, NJS_PLANE *plane)
{
    CHECK_PTR(matrix, NULL);
    njTranslate(NULL, 0.0F, 0.0F, plane->pz * 2.0F);
    njScale(NULL, 1.0F, 1.0F, -1.0F);
    reflections++;
}

/* a floor of two quads facing z, in strip order */
static NJS_POINT3 mirror_points[6] = {{0.0F, 0.0F, 0.0F}, {4.0F, 0.0F, 0.0F},
                                      {0.0F, 4.0F, 0.0F}, {4.0F, 4.0F, 0.0F},
                                      {8.0F, 0.0F, 0.0F}, {8.0F, 4.0F, 0.0F}};
static NJS_VECTOR mirror_normals[2] = {{0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F}};
static Sint16 mirror_meshes[8] = {0, 1, 2, 3, 1, 4, 3, 5};
static NJS_MESHSET mirror_meshset;
static NJS_MODEL mirror_model;

static void setup_mirror(void)
{
    setup_task();
    mirror_meshset.type_matId = NJD_MESHSET_4 | 1;
    mirror_meshset.nbMesh = 2;
    mirror_meshset.meshes = mirror_meshes;
    mirror_meshset.normals = mirror_normals;
    mirror_model.points = mirror_points;
    mirror_model.meshsets = &mirror_meshset;
    mirror_clear();
    memset(&mirrors, 0, sizeof mirrors);
}

TEST(a_mirror_takes_its_quads_posed)
{
    setup_mirror();
    work.pos.x = 100.0F;
    work.ang.z = 0x4000; /* x to y, and y to -x */
    CHECK_INT(mirror_add(&work, &mirror_model), TRUE);
    CHECK_INT(mirror_count(), 1);
    CHECK_INT(mirrors.mirrors[0].count, 2);
    check_point(&mirrors.mirrors[0].quads[0].normal, 0.0F, 0.0F, 1.0F);
    check_point(&mirrors.mirrors[0].quads[0].corners[1], 100.0F, 4.0F, 0.0F);
    check_point(&mirrors.mirrors[0].quads[0].corners[2], 96.0F, 4.0F, 0.0F);
    check_point(&mirrors.mirrors[0].quads[0].corners[3], 96.0F, 0.0F, 0.0F);
    check_point(&mirrors.mirrors[0].quads[1].corners[2], 96.0F, 8.0F, 0.0F);
    CHECK_INT(_stack_size_, 1);
    work.ang.z = 0;
    CHECK_INT(mirror_add(&work, &mirror_model), TRUE);
    check_point(&mirrors.mirrors[1].quads[0].corners[1], 104.0F, 0.0F, 0.0F);
    mirror_clear();
    CHECK_INT(mirror_count(), 0);
}

TEST(a_mirror_that_fails_still_takes_a_slot)
{
    int i;

    setup_mirror();
    mirror_meshset.type_matId = NJD_MESHSET_3;
    CHECK_INT(mirror_add(&work, &mirror_model), FALSE);
    CHECK_INT(mirror_count(), 1);
    mirror_meshset.type_matId = NJD_MESHSET_4;
    for (i = 1; i < MIRRORS; i++) {
        CHECK_INT(mirror_add(&work, &mirror_model), TRUE);
    }
    CHECK_INT(mirror_add(&work, &mirror_model), FALSE);
    CHECK_INT(mirror_count(), MIRRORS + 1);
}

TEST(a_task_before_a_mirror_draws_again)
{
    setup_mirror();
    mirror_draw(&task, draw); /* with no mirrors */
    mirror_add(&work, &mirror_model);
    work.pos.x = 6.0F; /* over the second quad */
    work.pos.y = 1.0F;
    work.pos.z = 3.0F;
    mirror_draw(&task, draw);
    CHECK_INT(reflections, 1);
    CHECK_INT(draws, 3); /* a marker, the task and a marker */
    CHECK_PTR(what[0], &marker_object);
    check_point(&at[0], 6.0F, 1.0F, 0.0F);
    check_point(&tip[0], 6.05F, 1.05F, 0.05F);
    CHECK_PTR(what[1], &task);
    check_point(&at[2], 6.0F, 1.0F, -3.0F);
    CHECK_INT(_stack_size_, 1);
    work.pos.z = -3.0F; /* behind it */
    mirror_draw(&task, draw);
    work.pos.z = 3.0F;
    work.pos.y = 5.0F; /* past its edge */
    mirror_draw(&task, draw);
    CHECK_INT(reflections, 1);
}

/* the task's reflections in a mirror that stood at x, y, 0 */
static int reflected(Float x, Float y, Angle ang_x, Angle ang_y, Float at_x,
                     Float at_y, Float at_z)
{
    setup_mirror();
    work.pos.x = x;
    work.pos.y = y;
    work.ang.x = ang_x;
    work.ang.y = ang_y;
    CHECK_INT(mirror_add(&work, &mirror_model), TRUE);
    work.pos.x = at_x;
    work.pos.y = at_y;
    work.pos.z = at_z;
    reflections = 0;
    mirror_draw(&task, draw);
    return reflections;
}

TEST(a_mirror_faces_any_way)
{
    CHECK_INT(reflected(0.0F, 0.0F, 0, 0, 1.0F, 1.0F, 3.0F), 1);
    CHECK_INT(reflected(0.0F, 0.0F, 0, 0, 1.0F, 1.0F, 0.0F), 0); /* on it */
    /* facing x, then y */
    CHECK_INT(reflected(100.0F, 0.0F, 0, 0x4000, 103.0F, 1.0F, -2.0F), 1);
    CHECK_INT(reflected(100.0F, 0.0F, 0, 0x4000, 97.0F, 1.0F, -2.0F), 0);
    CHECK_INT(reflected(0.0F, 100.0F, -0x4000, 0, 1.0F, 103.0F, -1.0F), 1);
    CHECK_INT(reflected(0.0F, 100.0F, -0x4000, 0, 1.0F, 97.0F, -1.0F), 0);
}

/* what an earlier stage's mirrors left past the counts is not read */
TEST(only_the_mirrors_and_quads_counted_reflect)
{
    setup_mirror();
    mirror_add(&work, &mirror_model);
    mirror_add(&work, &mirror_model);
    work.pos.x = 6.0F;
    work.pos.y = 1.0F;
    work.pos.z = 3.0F;
    reflections = 0;
    mirror_draw(&task, draw);
    CHECK_INT(reflections, 2);
    draws = 0;
    mirrors.count = 1;
    mirror_draw(&task, draw);
    CHECK_INT(reflections, 3);
    mirrors.mirrors[0].count = 1; /* it is over the second */
    mirror_draw(&task, draw);
    CHECK_INT(reflections, 3);
}
