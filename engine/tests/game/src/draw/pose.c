/* src/draw/pose.c: a model tree at one frame of a motion */
#include "check.h"

#include "draw/pose.c"

#include "fakes/xmtrx.h"

#define NODES 140
#define FRAMES 10

static NJS_OBJECT nodes[NODES];
static NJS_MATRIX stack[NODES + 16];
static NJS_MDATA2 data2[NODES];
static NJS_MDATA3 data3[NODES];
static NJS_MOTION motion;
static NJS_ACTION action = {&nodes[0], &motion};
static NJS_POINT3 lines[NODES];
static int line_count;

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

/* where the axes' matrix puts its origin */
void njDrawLine3D(NJS_POINT3COL *points, Int count, Uint32 attributes)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(points, axes);
    CHECK_INT(count, 3);
    CHECK_INT(attributes, NJD_DRAW_NORMAL);
    CHECK(line_count < NODES);
    njCalcPoint(NULL, &zero, &lines[line_count++]);
}

static void setup(void)
{
    int i;

    memset(nodes, 0, sizeof nodes);
    memset(data2, 0, sizeof data2);
    memset(data3, 0, sizeof data3);
    for (i = 0; i < NODES; i++) {
        nodes[i].scl[0] = nodes[i].scl[1] = nodes[i].scl[2] = 1.0F;
    }
    motion.mdata = data2;
    motion.nbFrame = FRAMES;
    motion.type = NJD_MTYPE_POS_0 | NJD_MTYPE_ANG_1;
    motion.inp_fn = 2;
    line_count = 0;
    njInitMatrix(stack, NODES + 16, 0);
}

static void scaled(void)
{
    motion.mdata = data3;
    motion.type |= NJD_MTYPE_SCL_2;
    motion.inp_fn = 3;
}

/* where a posed node's matrix puts x, y, z */
static void check_posed(Uint32 node, Float x, Float y, Float z, Float px,
                        Float py, Float pz)
{
    NJS_MATRIX matrix;
    NJS_POINT3 point = {x, y, z};

    CHECK_INT(pose_get_matrix(node, &matrix), TRUE);
    njCalcPoint(&matrix, &point, &point);
    CHECK_NEAR(point.x, px, 0.01F);
    CHECK_NEAR(point.y, py, 0.01F);
    CHECK_NEAR(point.z, pz, 0.01F);
}

TEST(positions_run_between_keys_and_round_the_end)
{
    static NJS_MKEY_F keys[3] = {{0, {0.0F, 0.0F, 0.0F}},
                                 {4, {8.0F, -4.0F, 40.0F}},
                                 {9, {18.0F, 6.0F, 0.0F}}};
    static const Float at[][4] = {
        {0.0F, 0.0F, 0.0F, 0.0F},   {1.0F, 2.0F, -1.0F, 10.0F},
        {3.5F, 7.0F, -3.5F, 35.0F}, {4.0F, 8.0F, -4.0F, 40.0F},
        {6.5F, 13.0F, 1.0F, 20.0F}, {9.0F, 18.0F, 6.0F, 0.0F},
        {9.5F, 9.0F, 3.0F, 0.0F}, /* back to the first over one frame */
    };
    int i, factors;

    for (factors = 2; factors <= 3; factors++) {
        setup();
        data2[0].p[0] = data3[0].p[0] = keys;
        data2[0].nb[0] = data2[0].nb[1] = 3;
        data3[0].nb[0] = data3[0].nb[1] = 3;
        if (factors == 3) {
            scaled();
        }
        for (i = 0; i < 7; i++) {
            CHECK_INT(pose_action(NULL, &action, at[i][0], 0, NULL), TRUE);
            check_posed(0, 0.0F, 0.0F, 0.0F, at[i][1], at[i][2], at[i][3]);
        }
    }
}

TEST(angles_turn_the_short_way)
{
    static NJS_MKEY_A keys[3] = {
        {0, {0, 0, 0xf000}}, {8, {0, 0, 0x1000}}, {FRAMES - 1, {0, 0, 0x1000}}};
    int factors;

    for (factors = 2; factors <= 3; factors++) {
        setup();
        data2[0].p[1] = data3[0].p[1] = keys;
        data2[0].nb[1] = data3[0].nb[1] = 3;
        if (factors == 3) {
            scaled();
        }
        pose_action(NULL, &action, 4.0F, 0, NULL);
        check_posed(0, 1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F);
        pose_action(NULL, &action, 8.0F, 0, NULL);
        check_posed(0, 1.0F, 0.0F, 0.0F, 0.9239F, 0.3827F, 0.0F);
    }
}

TEST(each_axis_of_an_angle_and_a_scale)
{
    static NJS_MKEY_A turn_x[2] = {{0, {0, 0, 0}}, {9, {0x4000, 0, 0}}};
    static NJS_MKEY_A turn_y[2] = {{0, {0, 0, 0}}, {9, {0, 0x4000, 0}}};
    static NJS_MKEY_F grow[3] = {{0, {1.0F, 1.0F, 1.0F}},
                                 {2, {3.0F, 5.0F, 7.0F}},
                                 {9, {2.0F, 2.0F, 2.0F}}};

    setup();
    data2[0].p[1] = turn_x;
    data2[0].nb[1] = 2;
    pose_action(NULL, &action, 9.0F, 0, NULL);
    check_posed(0, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 1.0F);
    data2[0].p[1] = turn_y;
    pose_action(NULL, &action, 9.0F, 0, NULL);
    check_posed(0, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F);
    scaled();
    data3[0].p[2] = grow;
    data3[0].nb[2] = 3;
    pose_action(NULL, &action, 1.0F, 0, NULL);
    check_posed(0, 1.0F, 1.0F, 1.0F, 2.0F, 3.0F, 4.0F);
}

/* every axis its own, between two keys and on the node, against the same
 * turn made by hand */
TEST(every_axis_turns_by_its_own_angle)
{
    static NJS_MKEY_A keys[2] = {{0, {0x1000, 0x2000, 0x3000}},
                                 {9, {0x1900, 0x0e00, 0x5d00}}};
    int factors, keyed;

    for (factors = 2; factors <= 3; factors++) {
        for (keyed = 0; keyed < 2; keyed++) {
            NJS_MATRIX matrix;
            NJS_POINT3 want = {1.0F, 2.0F, 3.0F};

            setup();
            if (factors == 3) {
                scaled();
            }
            nodes[0].ang[0] = 0x1300;
            nodes[0].ang[1] = 0x1a00;
            nodes[0].ang[2] = 0x3f00;
            if (keyed) {
                data2[0].p[1] = data3[0].p[1] = keys;
                data2[0].nb[1] = data3[0].nb[1] = 2;
            }
            pose_action(NULL, &action, 3.0F, 0, NULL);
            njUnitMatrix(&matrix);
            njRotateXYZ(&matrix, 0x1300, 0x1a00, 0x3f00);
            njCalcPoint(&matrix, &want, &want);
            check_posed(0, 1.0F, 2.0F, 3.0F, want.x, want.y, want.z);
        }
    }
}

TEST(a_factor_without_keys_takes_the_nodes_own)
{
    int factors;

    for (factors = 2; factors <= 3; factors++) {
        setup();
        if (factors == 3) {
            scaled();
        }
        nodes[0].pos[0] = 5.0F;
        nodes[0].ang[2] = 0x4000;
        nodes[0].scl[0] = 2.0F;
        pose_action(NULL, &action, 0.0F, 0, NULL);
        check_posed(0, 1.0F, 0.0F, 0.0F, 5.0F, 2.0F, 0.0F);
        nodes[0].evalflags = NJD_EVAL_UNIT_ANG;
        pose_action(NULL, &action, 0.0F, 0, NULL);
        check_posed(0, 1.0F, 0.0F, 0.0F, 7.0F, 0.0F, 0.0F);
        nodes[0].evalflags = NJD_EVAL_UNIT_SCL;
        pose_action(NULL, &action, 0.0F, 0, NULL);
        check_posed(0, 1.0F, 0.0F, 0.0F, 5.0F, 1.0F, 0.0F);
        /* two factors place the node whatever its flag says */
        nodes[0].evalflags = NJD_EVAL_UNIT_POS;
        pose_action(NULL, &action, 0.0F, 0, NULL);
        check_posed(0, 0.0F, 0.0F, 0.0F, factors == 2 ? 5.0F : 0.0F, 0.0F,
                    0.0F);
    }
}

/* 0 holds 1 and 3, 1 holds 2 */
static void make_tree(void)
{
    nodes[0].child = &nodes[1];
    nodes[1].child = &nodes[2];
    nodes[1].sibling = &nodes[3];
    nodes[0].pos[0] = 1.0F;
    nodes[1].pos[0] = 10.0F;
    nodes[2].pos[0] = 100.0F;
    nodes[3].pos[0] = 1000.0F;
}

TEST(the_walk_goes_children_first)
{
    int factors;

    for (factors = 2; factors <= 3; factors++) {
        static NJS_MKEY_F still[1] = {{FRAMES - 1, {0.0F, 7.0F, 0.0F}}};

        setup();
        make_tree();
        /* the fourth node's data is its own */
        data2[3].p[0] = data3[3].p[0] = still;
        if (factors == 3) {
            scaled();
        }
        pose_action(NULL, &action, (Float)(FRAMES - 1), 3, NULL);
        CHECK_INT(pose_get_count(), 4);
        check_posed(0, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F);
        check_posed(1, 0.0F, 0.0F, 0.0F, 11.0F, 0.0F, 0.0F);
        check_posed(2, 0.0F, 0.0F, 0.0F, 111.0F, 0.0F, 0.0F);
        check_posed(3, 0.0F, 0.0F, 0.0F, 1.0F, 7.0F, 0.0F);
    }
}

TEST(the_walk_stops_past_the_node_asked_for)
{
    NJS_MATRIX out, base;
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    setup();
    make_tree();
    njUnitMatrix(&base);
    njTranslate(&base, 0.0F, 0.0F, 50.0F);
    CHECK_INT(pose_action(&base, &action, 0.0F, 1, &out), TRUE);
    CHECK_INT(pose_get_count(), 2);
    njCalcPoint(&out, &zero, &zero);
    CHECK_NEAR(zero.x, 11.0F, 0.01F);
    CHECK_NEAR(zero.z, 50.0F, 0.01F);
    CHECK_INT(pose_get_matrix(1, &out), TRUE);
    CHECK_INT(pose_get_matrix(2, &out), FALSE);
    /* and the stack is back where it was */
    zero.x = zero.y = zero.z = 0.0F;
    njCalcPoint(NULL, &zero, &zero);
    CHECK_FLOAT(zero.z, 0.0F);
}

TEST(a_pose_keeps_128_nodes)
{
    int i;

    setup();
    for (i = 1; i < NODES - 1; i++) {
        nodes[i].sibling = &nodes[i + 1];
    }
    nodes[0].child = &nodes[1];
    pose_action(NULL, &action, 0.0F, NODES, NULL);
    CHECK_INT(pose_get_count(), POSE_NODES);
}

static struct task_work work;
static struct player player;
static struct collision_work collision;
static struct collision_shape shape;
static struct player_action actions[2];

static void setup_player(void)
{
    setup();
    make_tree();
    memset(&work, 0, sizeof work);
    memset(&player, 0, sizeof player);
    collision.shapes = &shape;
    work.collision = &collision;
    shape.center.x = 0.0F;
    shape.center.y = 20.0F;
    shape.center.z = 0.0F;
    work.ang.y = NJM_DEG_ANG(180); /* the way the model faces */
    player.anim.action = 1;
    actions[1].action = &action;
}

TEST(a_players_axes_draw_at_each_node)
{
    setup_player();
    pose_draw_player(&work, &player, actions);
    CHECK_INT(line_count, 4);
    CHECK_NEAR(lines[0].x, 1.0F, 0.01F);
    CHECK_NEAR(lines[0].y, 20.0F, 0.01F);
    CHECK_NEAR(lines[2].x, 111.0F, 0.01F);
    CHECK_NEAR(lines[3].x, 1001.0F, 0.01F);
    line_count = 0;
    work.ang.y = 0;
    pose_draw_player(&work, &player, actions);
    CHECK_NEAR(lines[2].x, -111.0F, 0.01F);
    line_count = 0;
    work.ang.y = NJM_DEG_ANG(180);
    work.ang.z = 0x4000;
    pose_draw_player(&work, &player, actions);
    CHECK_NEAR(lines[2].y, 131.0F, 0.01F);
}

TEST(a_player_turns_all_three_ways)
{
    NJS_MATRIX matrix;
    NJS_POINT3 want = {1.0F, 0.0F, 0.0F};
    int one;

    for (one = 0; one < 2; one++) {
        setup_player();
        work.ang.x = 0x1300;
        work.ang.y = 0x2a00;
        work.ang.z = 0x0700;
        njUnitMatrix(&matrix);
        njTranslate(&matrix, 0.0F, 20.0F, 0.0F);
        njRotateZ(&matrix, 0x0700);
        njRotateX(&matrix, 0x1300);
        njRotateY(&matrix, NJM_DEG_ANG(180) - 0x2a00);
        want.x = 1.0F;
        want.y = want.z = 0.0F;
        njCalcPoint(&matrix, &want, &want);
        njPushMatrix(NULL);
        njPushMatrix(NULL);
        if (one) {
            pose_draw_player_node(&work, &player, actions, 0);
        } else {
            pose_draw_player(&work, &player, actions);
        }
        CHECK_NEAR(lines[0].x, want.x, 0.01F);
        CHECK_NEAR(lines[0].y, want.y, 0.01F);
        CHECK_NEAR(lines[0].z, want.z, 0.01F);
        CHECK_INT(_stack_size_, 3);
    }
}

TEST(a_players_axes_draw_at_one_node)
{
    setup_player();
    CHECK_INT(pose_draw_player_node(&work, &player, actions, 2), TRUE);
    CHECK_INT(line_count, 1);
    CHECK_NEAR(lines[0].x, 111.0F, 0.01F);
    CHECK_NEAR(lines[0].y, 20.0F, 0.01F);
    CHECK_INT(pose_get_count(), 3);
    work.ang.x = 0x4000;
    shape.center.y = 0.0F;
    nodes[0].pos[0] = 0.0F;
    nodes[0].pos[1] = 1.0F;
    pose_draw_player_node(&work, &player, actions, 0);
    CHECK_NEAR(lines[1].y, 0.0F, 0.01F);
    CHECK_NEAR(lines[1].z, 1.0F, 0.01F);
}
