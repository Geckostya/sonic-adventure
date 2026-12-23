/* src/draw/action.c: a model tree drawn at a motion's frame, its points and
 * normals morphed by a shape motion's */
#include "check.h"

#include "draw/action.c"

#include "fakes/xmtrx.h"

static Float forced_length; /* what squared_length gives instead, unless 0 */

/* the console's FIPR */
static Float squared_length(Float x, Float y, Float z, Float fourth)
{
    if (forced_length != 0.0F) {
        return forced_length;
    }
    return (x * x) + (y * y) + (z * z) + (fourth * fourth);
}

#define NODES 4
#define FRAMES 10

static NJS_OBJECT nodes[NODES];
static NJS_MODEL models[NODES];
static NJS_POINT3 points[2], normals[2];
static NJS_MATRIX stack[16];
static union {
    NJS_MDATA1 one[NODES];
    NJS_MDATA2 two[NODES];
    NJS_MDATA3 three[NODES];
    NJS_MDATA4 four[NODES];
} data;
static union {
    NJS_MDATA1 one[NODES];
    NJS_MDATA2 two[NODES];
} shapes;
static NJS_MOTION motion, shape;
static NJS_ACTION action = {&nodes[0], &motion};
static int drawn[16], draws, buffers;
/* where each node drew 0, 0, 0 and 1, 2, 3, and its model as it drew */
static NJS_POINT3 origin[NODES], corner[NODES];
static NJS_POINT3 drawn_points[NODES][2], drawn_normals[NODES][2];
static int calls;

void njGetkmPointer(void)
{
    buffers++;
}

void njSetkmPointer(void)
{
    buffers--;
}

void draw_model_nested(NJS_MODEL *model)
{
    int node = (int)(model - models);
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 one = {1.0F, 2.0F, 3.0F};

    CHECK_INT(buffers, 1);
    CHECK(node >= 0 && node < NODES && draws < 16);
    drawn[draws++] = node;
    njCalcPoint(NULL, &zero, &origin[node]);
    njCalcPoint(NULL, &one, &corner[node]);
    memcpy(drawn_points[node], model->points, sizeof drawn_points[0]);
    memcpy(drawn_normals[node], model->normals, sizeof drawn_normals[0]);
}

static void called(NJS_OBJECT *object)
{
    calls++;
}

static void setup(int type, int factors)
{
    int i;

    memset(nodes, 0, sizeof nodes);
    memset(&data, 0, sizeof data);
    memset(&shapes, 0, sizeof shapes);
    for (i = 0; i < NODES; i++) {
        nodes[i].model = &models[i];
        nodes[i].scl[0] = nodes[i].scl[1] = nodes[i].scl[2] = 1.0F;
        models[i].points = points;
        models[i].normals = normals;
        models[i].nbPoint = 2;
    }
    motion.mdata = &data;
    motion.nbFrame = FRAMES;
    motion.type = (Uint16)type;
    motion.inp_fn = (Uint16)factors;
    shape.mdata = &shapes;
    shape.nbFrame = FRAMES;
    shape.type = 0;
    draws = calls = buffers = 0;
    _nj_motion_callback_ = NULL;
    njInitMatrix(stack, 16, 0);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

/* the first node's corner lies where njRotateXYZ or njRotateZXY puts it */
static void check_turned(int node, Bool zxy, Angle x, Angle y, Angle z)
{
    NJS_POINT3 one = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 at;

    njPushMatrix(NULL);
    njUnitMatrix(NULL);
    if (zxy) {
        njRotateZXY(NULL, x, y, z);
    } else {
        njRotateXYZ(NULL, x, y, z);
    }
    njCalcPoint(NULL, &one, &at);
    njPopMatrix(1);
    CHECK_NEAR(corner[node].x, at.x, 0.001F);
    CHECK_NEAR(corner[node].y, at.y, 0.001F);
    CHECK_NEAR(corner[node].z, at.z, 0.001F);
}

/* keys at 0, 4, 5 and 8 */
static NJS_MKEY_F moves[4] = {{0, {0.0F, 0.0F, 0.0F}},
                              {4, {8.0F, 4.0F, -4.0F}},
                              {5, {20.0F, 0.0F, 0.0F}},
                              {8, {2.0F, 30.0F, 3.0F}}};

TEST(a_position_runs_through_its_keys)
{
    static const Float at[][4] = {
        {0.0F, 0.0F, 0.0F, 0.0F},
        {1.0F, 2.0F, 1.0F, -1.0F},
        {3.5F, 7.0F, 3.5F, -3.5F},
        {4.0F, 8.0F, 4.0F, -4.0F},
        {4.5F, 14.0F, 2.0F, -2.0F},
        {5.0F, 20.0F, 0.0F, 0.0F},
        {6.5F, 11.0F, 15.0F, 1.5F},
        {8.0F, 2.0F, 30.0F, 3.0F},
        /* past the last key the weight is the frames past it, unspanned */
        {8.5F, 1.0F, 15.0F, 1.5F},
        {9.0F, 0.0F, 0.0F, 0.0F},
    };
    int i, factors;

    for (factors = 1; factors <= 4; factors++) {
        setup(NJD_MTYPE_POS_0, factors);
        switch (factors) {
        case 1:
            data.one[0].p[0] = moves;
            data.one[0].nb[0] = 4;
            break;
        case 2:
            data.two[0].p[0] = moves;
            data.two[0].nb[0] = 4;
            break;
        case 3:
            data.three[0].p[0] = moves;
            data.three[0].nb[0] = 4;
            break;
        case 4:
            data.four[0].p[0] = moves;
            data.four[0].nb[0] = 4;
            break;
        }
        for (i = 0; i < 10; i++) {
            draw_action(&action, at[i][0]);
            check_point(&origin[0], at[i][1], at[i][2], at[i][3]);
        }
    }
}

TEST(each_nodes_data_follows_the_last)
{
    int factors;

    for (factors = 1; factors <= 4; factors++) {
        setup(NJD_MTYPE_POS_0, factors);
        nodes[0].child = &nodes[1];
        nodes[1].sibling = &nodes[2];
        nodes[0].pos[0] = 100.0F;
        nodes[1].pos[0] = 10.0F;
        switch (factors) {
        case 1:
            data.one[2].p[0] = moves;
            data.one[2].nb[0] = 4;
            break;
        case 2:
            data.two[2].p[0] = moves;
            data.two[2].nb[0] = 4;
            break;
        case 3:
            data.three[2].p[0] = moves;
            data.three[2].nb[0] = 4;
            break;
        case 4:
            data.four[2].p[0] = moves;
            data.four[2].nb[0] = 4;
            break;
        }
        draw_motion(&nodes[0], &motion, 5.0F);
        CHECK_INT(draws, 3);
        CHECK_INT(drawn[1], 1);
        check_point(&origin[0], 100.0F, 0.0F, 0.0F);
        check_point(&origin[1], 110.0F, 0.0F, 0.0F);
        check_point(&origin[2], 120.0F, 0.0F, 0.0F);
        CHECK_INT(buffers, 0);
    }
}

TEST(factors_come_in_order_of_the_type)
{
    static NJS_MKEY_A turns[2] = {{0, {0, 0, 0}}, {8, {0, 0, 0x8000}}};
    static NJS_MKEY_F grows[2] = {{0, {1.0F, 1.0F, 1.0F}},
                                  {8, {3.0F, 5.0F, 9.0F}}};

    setup(NJD_MTYPE_POS_0 | NJD_MTYPE_ANG_1 | NJD_MTYPE_SCL_2, 3);
    data.three[0].p[0] = moves;
    data.three[0].nb[0] = 4;
    data.three[0].p[1] = turns;
    data.three[0].nb[1] = 2;
    data.three[0].p[2] = grows;
    data.three[0].nb[2] = 2;
    draw_action(&action, 4.0F);
    /* a quarter turn of 2, 6, 15 at 8, 4, -4 */
    check_point(&corner[0], 2.0F, 6.0F, 11.0F);
    /* with no angles in the type, the scales come second */
    setup(NJD_MTYPE_POS_0 | NJD_MTYPE_SCL_2, 2);
    nodes[0].ang[2] = 0x4000;
    data.two[0].p[1] = grows;
    data.two[0].nb[1] = 2;
    draw_action(&action, 4.0F);
    check_point(&corner[0], -6.0F, 2.0F, 15.0F);
    /* and one without keys takes the node's own */
    data.two[0].p[1] = NULL;
    nodes[0].scl[0] = 4.0F;
    draw_action(&action, 4.0F);
    check_point(&corner[0], -2.0F, 4.0F, 3.0F);
}

TEST(each_angle_blends)
{
    static NJS_MKEY_A turns[2] = {{2, {0x1000, 0x2000, 0x3000}},
                                  {6, {0x3000, 0x1000, 0x7000}}};
    static NJS_MKEY_F grows[2] = {{0, {1.0F, 1.0F, 1.0F}},
                                  {8, {3.0F, 3.0F, 3.0F}}};
    int zxy;

    for (zxy = 0; zxy < 2; zxy++) {
        setup(NJD_MTYPE_ANG_1, 1);
        nodes[0].evalflags = zxy ? NJD_EVAL_ZXY_ANG : 0;
        data.one[0].p[0] = turns;
        data.one[0].nb[0] = 2;
        draw_action(&action, 3.0F);
        check_turned(0, zxy, 0x1800, 0x1c00, 0x4000);
        /* one key alone stays */
        data.one[0].nb[0] = 1;
        draw_action(&action, 5.0F);
        check_turned(0, zxy, 0x1000, 0x2000, 0x3000);
        /* the scales come after the angles in either order */
        setup(NJD_MTYPE_ANG_1 | NJD_MTYPE_SCL_2, 2);
        nodes[0].evalflags = zxy ? NJD_EVAL_ZXY_ANG : 0;
        data.two[0].p[1] = grows;
        data.two[0].nb[1] = 2;
        draw_action(&action, 4.0F);
        check_point(&corner[0], 2.0F, 4.0F, 6.0F);
    }
}

TEST(a_position_with_one_key_stays)
{
    setup(NJD_MTYPE_POS_0, 1);
    data.one[0].p[0] = &moves[1];
    data.one[0].nb[0] = 1;
    draw_action(&action, 6.0F);
    check_point(&origin[0], 8.0F, 4.0F, -4.0F);
}

TEST(no_motion_reads_no_data)
{
    setup(0, 0);
    memset(&_nj_motion_data_info_, 0, sizeof _nj_motion_data_info_);
    nodes[0].pos[0] = 7.0F;
    draw_motion(&nodes[0], NULL, 3.0F);
    CHECK_INT(draws, 1);
    CHECK_PTR(_nj_motion_data_info_.mdata, NULL);
    check_point(&origin[0], 7.0F, 0.0F, 0.0F);
}

TEST(a_skipped_node_turns_in_its_own_order)
{
    int shaped, zxy;

    for (shaped = 0; shaped < 2; shaped++) {
        for (zxy = 0; zxy < 2; zxy++) {
            setup(NJD_MTYPE_POS_0, 1);
            nodes[0].evalflags = NJD_EVAL_SKIP | (zxy ? NJD_EVAL_ZXY_ANG : 0);
            nodes[0].ang[0] = 0x1000;
            nodes[0].ang[1] = 0x2000;
            nodes[0].ang[2] = 0x3000;
            if (shaped) {
                draw_shape_motion(&nodes[0], &motion, NULL, 5.0F);
            } else {
                draw_action(&action, 5.0F);
            }
            check_turned(0, zxy, 0x1000, 0x2000, 0x3000);
        }
    }
}

TEST(angles_blend_the_long_way)
{
    static NJS_MKEY_A turns[2] = {{0, {0, 0, 0xc000}}, {8, {0, 0, 0}}};

    setup(NJD_MTYPE_ANG_1, 1);
    data.one[0].p[0] = turns;
    data.one[0].nb[0] = 2;
    draw_action(&action, 4.0F); /* 0x6000, and not 0xe000 */
    check_point(&corner[0], -2.1213F, -0.7071F, 3.0F);
}

TEST(the_roots_flag_picks_every_nodes_order)
{
    static NJS_MKEY_A turns[1] = {{0, {0x4000, 0, 0x4000}}};
    NJS_POINT3 keyed[2], own[2];
    int zxy;

    for (zxy = 0; zxy < 2; zxy++) {
        setup(NJD_MTYPE_ANG_1, 1);
        nodes[0].child = &nodes[1];
        nodes[0].evalflags = zxy ? NJD_EVAL_ZXY_ANG : 0;
        data.one[1].p[0] = turns;
        data.one[1].nb[0] = 1;
        draw_action(&action, 0.0F);
        keyed[zxy] = corner[1];
        nodes[1].ang[0] = nodes[1].ang[2] = 0x4000;
        data.one[1].p[0] = NULL;
        draw_action(&action, 0.0F);
        own[zxy] = corner[1];
        check_point(&own[zxy], keyed[zxy].x, keyed[zxy].y, keyed[zxy].z);
        draw_motion(&nodes[0], NULL, 0.0F);
        check_point(&corner[1], keyed[zxy].x, keyed[zxy].y, keyed[zxy].z);
    }
    CHECK(fabsf(keyed[0].x - keyed[1].x) > 0.5F ||
          fabsf(keyed[0].y - keyed[1].y) > 0.5F ||
          fabsf(keyed[0].z - keyed[1].z) > 0.5F);
}

TEST(a_frame_past_the_end_draws_nothing)
{
    setup(NJD_MTYPE_POS_0, 1);
    draw_action(&action, (Float)FRAMES);
    draw_motion(&nodes[0], &motion, 99.0F);
    draw_shape_motion(&nodes[0], &motion, NULL, (Float)FRAMES);
    draw_shape_motion(&nodes[0], NULL, &shape, (Float)FRAMES);
    CHECK_INT(draws, 0);
    draw_action(&action, (Float)FRAMES - 0.5F);
    CHECK_INT(draws, 1);
}

TEST(flags_hide_and_skip)
{
    int shaped;

    for (shaped = 0; shaped < 2; shaped++) {
        setup(NJD_MTYPE_POS_0, 1);
        nodes[0].child = &nodes[1];
        nodes[0].evalflags = NJD_EVAL_HIDE;
        nodes[1].sibling = &nodes[2];
        nodes[1].model = NULL;
        /* a node skipped takes its own pose, and no record of the motion's */
        nodes[2].evalflags = NJD_EVAL_SKIP;
        nodes[2].pos[0] = 6.0F;
        nodes[2].ang[2] = 0x4000;
        nodes[2].scl[1] = 2.0F;
        nodes[2].sibling = &nodes[3];
        data.one[2].p[0] = moves;
        data.one[2].nb[0] = 4;
        _nj_motion_callback_ = called;
        if (shaped) {
            draw_shape_motion(&nodes[0], &motion, NULL, 5.0F);
        } else {
            draw_action(&action, 5.0F);
        }
        CHECK_INT(draws, 2);
        CHECK_INT(calls, 4);
        check_point(&corner[2], 2.0F, 1.0F, 3.0F);
        check_point(&origin[3], 20.0F, 0.0F, 0.0F);
        nodes[2].ang[0] = 0x4000;
        nodes[2].evalflags = NJD_EVAL_SKIP | NJD_EVAL_ZXY_ANG;
        if (shaped) {
            draw_shape_motion(&nodes[0], &motion, NULL, 5.0F);
        } else {
            draw_action(&action, 5.0F);
        }
        check_point(&corner[2], 2.0F, -3.0F, 1.0F); /* z before x */
    }
}

/* two shapes of two points each, 4 frames apart, and their keys */
static NJS_POINT3 bent[2][2] = {{{0.0F, 1.0F, 2.0F}, {4.0F, 4.0F, 4.0F}},
                                {{8.0F, 1.0F, 0.0F}, {0.0F, 4.0F, 8.0F}}};
static NJS_POINT3 facing[2][2] = {{{1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}},
                                  {{0.0F, 0.0F, 1.0F}, {0.0F, -1.0F, 0.0F}}};

static NJS_MKEY_P bends[2];
static NJS_MKEY_P faces[2];

static void setup_shape(int type)
{
    int i;

    static Float buffer[12]; /* two points and two normals */

    setup(0, 0);
    _nj_shape_buf_ = buffer;
    shape.type = (Uint16)type;
    for (i = 0; i < 2; i++) {
        bends[i].keyframe = faces[i].keyframe = i * 4;
        bends[i].key = bent[i];
        faces[i].key = facing[i];
    }
    points[0].x = 50.0F;
    normals[0].x = 60.0F;
}

TEST(a_shape_morphs_points)
{
    setup_shape(NJD_MTYPE_VERT_4);
    shapes.one[0].p[0] = bends;
    shapes.one[0].nb[0] = 2;
    draw_shape_motion(&nodes[0], NULL, &shape, 1.0F);
    check_point(&drawn_points[0][0], 2.0F, 1.0F, 1.5F);
    check_point(&drawn_points[0][1], 3.0F, 4.0F, 5.0F);
    check_point(&drawn_normals[0][0], 60.0F, 0.0F, 0.0F);
    CHECK_PTR(models[0].points, points); /* its own put back */
    draw_shape_motion(&nodes[0], NULL, &shape, 4.5F); /* toward the first */
    check_point(&drawn_points[0][0], 4.0F, 1.0F, 1.0F);
}

TEST(a_shape_finds_its_key_among_many)
{
    static NJS_POINT3 at[4][2];
    static NJS_MKEY_P keys[4];
    int i;

    setup_shape(NJD_MTYPE_VERT_4);
    for (i = 0; i < 4; i++) {
        at[i][0].x = (Float)(i * i);
        keys[i].keyframe = i * 2;
        keys[i].key = at[i];
    }
    shapes.one[0].p[0] = keys;
    shapes.one[0].nb[0] = 4;
    for (i = 0; i < 4; i++) {
        draw_shape_motion(&nodes[0], NULL, &shape, (Float)(i * 2));
        check_point(&drawn_points[0][0], (Float)(i * i), 0.0F, 0.0F);
    }
    draw_shape_motion(&nodes[0], NULL, &shape, 5.0F);
    check_point(&drawn_points[0][0], 6.5F, 0.0F, 0.0F);
    /* one key alone stays */
    shapes.one[0].p[0] = &keys[2];
    shapes.one[0].nb[0] = 1;
    draw_shape_motion(&nodes[0], NULL, &shape, 7.0F);
    check_point(&drawn_points[0][0], 4.0F, 0.0F, 0.0F);
}

TEST(a_normal_blends_each_way)
{
    Float first[3] = {1.0F, 2.0F, 3.0F}, second[3] = {5.0F, 6.0F, 11.0F};
    Float out[3];

    /* 2, 3, 5 at a unit's length */
    action_blend_normal(first, second, out, 0.25F);
    CHECK_NEAR(out[0], 0.324443F, 1e-4F);
    CHECK_NEAR(out[1], 0.486664F, 1e-4F);
    CHECK_NEAR(out[2], 0.811107F, 1e-4F);
    forced_length = 0.00001F; /* too short to have a way */
    action_blend_normal(first, second, out, 0.25F);
    CHECK_FLOAT(out[0], 0.0F);
    CHECK_FLOAT(out[1], 0.0F);
    CHECK_FLOAT(out[2], 1.0F);
}

TEST(a_shape_morphs_normals)
{
    setup_shape(NJD_MTYPE_NORM_5);
    shapes.one[0].p[0] = faces;
    shapes.one[0].nb[0] = 2;
    draw_shape_motion(&nodes[0], NULL, &shape, 2.0F);
    check_point(&drawn_normals[0][0], 0.7071F, 0.0F, 0.7071F);
    check_point(&drawn_normals[0][1], 0.0F, 0.0F, 1.0F); /* they cancel */
    check_point(&drawn_points[0][0], 50.0F, 0.0F, 0.0F);
    CHECK_PTR(models[0].normals, normals);
}

TEST(a_shape_morphs_both)
{
    setup_shape(NJD_MTYPE_VERT_4 | NJD_MTYPE_NORM_5);
    nodes[0].child = &nodes[1];
    shapes.two[1].p[0] = bends;
    shapes.two[1].nb[0] = 2;
    shapes.two[1].p[1] = faces;
    shapes.two[1].nb[1] = 2;
    draw_shape_motion(&nodes[0], NULL, &shape, 2.0F);
    check_point(&drawn_points[0][0], 50.0F, 0.0F, 0.0F);
    check_point(&drawn_points[1][0], 4.0F, 1.0F, 1.0F);
    check_point(&drawn_points[1][1], 2.0F, 4.0F, 6.0F);
    check_point(&drawn_normals[1][0], 0.7071F, 0.0F, 0.7071F);
    check_point(&drawn_normals[1][1], 0.0F, 0.0F, 1.0F);
    /* one factor alone has keys */
    shapes.two[1].p[0] = NULL;
    draw_shape_motion(&nodes[0], NULL, &shape, 2.0F);
    check_point(&drawn_points[1][0], 50.0F, 0.0F, 0.0F);
    check_point(&drawn_normals[1][0], 0.7071F, 0.0F, 0.7071F);
}

TEST(shape_flags)
{
    setup_shape(NJD_MTYPE_VERT_4);
    nodes[0].child = &nodes[1];
    nodes[1].child = &nodes[2];
    nodes[2].child = &nodes[3];
    nodes[0].evalflags = NJD_EVAL_SHAPE_SKIP; /* takes no record */
    nodes[1].evalflags = NJD_EVAL_SHAPE_SKIP | NJD_EVAL_HIDE;
    nodes[2].evalflags = NJD_EVAL_HIDE; /* takes one, and draws nothing */
    shapes.one[1].p[0] = bends;
    shapes.one[1].nb[0] = 2;
    draw_shape_motion(&nodes[0], NULL, &shape, 4.0F);
    CHECK_INT(draws, 2);
    CHECK_INT(drawn[0], 0);
    CHECK_INT(drawn[1], 3);
    check_point(&drawn_points[0][0], 50.0F, 0.0F, 0.0F);
    check_point(&drawn_points[3][0], 8.0F, 1.0F, 0.0F);
}
