/* src/draw/action_link.c: a model tree drawn between two motions, each at a
 * frame of its own */
#include "check.h"

#include "draw/action_link.c"

#include "fakes/xmtrx.h"

/* the console's FIPR */
static Float squared_length(Float x, Float y, Float z, Float fourth)
{
    return (x * x) + (y * y) + (z * z) + (fourth * fourth);
}

#define NODES 4
#define FRAMES 10

union node_data {
    NJS_MDATA1 one[NODES];
    NJS_MDATA2 two[NODES];
    NJS_MDATA3 three[NODES];
    NJS_MDATA4 four[NODES];
};

static NJS_OBJECT nodes[NODES];
static NJS_MODEL models[NODES];
static NJS_POINT3 points[2], normals[2];
static NJS_MATRIX stack[16];
static union node_data data[2];
static union node_data shapes[2];
static NJS_MOTION motions[2], shape_motions[2];
static NJS_MOTION_LINK link, shape_link;
static NJS_ACTION_LINK action = {&nodes[0], &link};
static int drawn[16], draws, buffers, calls;
static NJS_POINT3 origin[NODES], corner[NODES];
static NJS_POINT3 drawn_points[NODES][2];
static NJS_POINT3 *points_at[NODES];
static NJS_VECTOR *normals_at[NODES];
static Float buffer[48];

void njGetkmPointer(void)
{
    buffers++;
}

void njSetkmPointer(void)
{
    buffers--;
}

void draw_model(NJS_MODEL *model)
{
    int node = (int)(model - models);
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 one = {1.0F, 2.0F, 3.0F};

    CHECK_INT(buffers, 1);
    CHECK(node >= 0 && node < NODES && draws < 16);
    drawn[draws++] = node;
    njCalcPoint(NULL, &zero, &origin[node]);
    njCalcPoint(NULL, &one, &corner[node]);
    points_at[node] = model->points;
    normals_at[node] = model->normals;
    memcpy(drawn_points[node], model->points, sizeof drawn_points[0]);
}

/* note where the matrix stands, as node 0's draw does */
static void draw_model_at_origin(void)
{
    njGetkmPointer();
    draw_model(&models[0]);
    njSetkmPointer();
}

static void called(NJS_OBJECT *object)
{
    calls++;
}

static void setup(int type, int factors)
{
    int i;

    memset(nodes, 0, sizeof nodes);
    memset(data, 0, sizeof data);
    memset(shapes, 0, sizeof shapes);
    memset(buffer, 0, sizeof buffer);
    for (i = 0; i < NODES; i++) {
        nodes[i].model = &models[i];
        nodes[i].scl[0] = nodes[i].scl[1] = nodes[i].scl[2] = 1.0F;
        models[i].points = points;
        models[i].normals = normals;
        models[i].nbPoint = 2;
    }
    for (i = 0; i < 2; i++) {
        motions[i].mdata = &data[i];
        motions[i].nbFrame = FRAMES;
        motions[i].type = (Uint16)type;
        motions[i].inp_fn = (Uint16)factors;
        link.motion[i] = &motions[i];
        link.frame[i] = 0.0F;
        shape_motions[i].mdata = &shapes[i];
        shape_motions[i].nbFrame = FRAMES;
        shape_motions[i].type = 0;
        shape_link.motion[i] = &shape_motions[i];
        shape_link.frame[i] = 0.0F;
    }
    _nj_shape_buf_ = buffer;
    _nj_motion_callback_ = NULL;
    _nj_motion_data_info_.m = NULL;
    draws = calls = buffers = 0;
    njInitMatrix(stack, 16, 0);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static NJS_MKEY_F moves[3] = {{0, {0.0F, 0.0F, 0.0F}},
                              {4, {8.0F, 4.0F, -4.0F}},
                              {8, {20.0F, 0.0F, 0.0F}}};
static NJS_MKEY_F still[1] = {{0, {100.0F, 200.0F, 300.0F}}};

static void give(int slot, int factors, int node, void *keys, int count)
{
    switch (factors) {
    case 1:
        data[slot].one[node].p[0] = keys;
        data[slot].one[node].nb[0] = count;
        break;
    case 2:
        data[slot].two[node].p[0] = keys;
        data[slot].two[node].nb[0] = count;
        break;
    case 3:
        data[slot].three[node].p[0] = keys;
        data[slot].three[node].nb[0] = count;
        break;
    case 4:
        data[slot].four[node].p[0] = keys;
        data[slot].four[node].nb[0] = count;
        break;
    }
}

TEST(a_position_blends_the_two_motions)
{
    static const Float at[][5] = {
        /* the frame, the ratio, and the place */
        {1.0F, 0.0F, 2.0F, 1.0F, -1.0F},
        {4.0F, 0.0F, 8.0F, 4.0F, -4.0F},
        {6.0F, 0.0F, 14.0F, 2.0F, -2.0F},
        {8.0F, 0.0F, 20.0F, 0.0F, 0.0F},
        {8.5F, 0.0F, 10.0F, 0.0F, 0.0F}, /* toward the first */
        {4.0F, 0.25F, 31.0F, 53.0F, 72.0F},
        {4.0F, 1.0F, 100.0F, 200.0F, 300.0F},
    };
    int i, factors;

    for (factors = 1; factors <= 4; factors++) {
        setup(NJD_MTYPE_POS_0, factors);
        nodes[0].child = &nodes[1];
        give(0, factors, 1, moves, 3); /* each node takes its own record */
        give(1, factors, 1, still, 1);
        for (i = 0; i < 7; i++) {
            draws = 0;
            link.frame[0] = at[i][0];
            draw_motion_link(&nodes[0], &link, at[i][1]);
            check_point(&origin[0], 0.0F, 0.0F, 0.0F);
            check_point(&origin[1], at[i][2], at[i][3], at[i][4]);
            draw_action_link(&action, at[i][1]);
            check_point(&origin[1], at[i][2], at[i][3], at[i][4]);
        }
        CHECK_INT(buffers, 0);
    }
}

TEST(one_motion_keyed_blends_with_the_nodes_own)
{
    setup(NJD_MTYPE_POS_0, 1);
    nodes[0].pos[0] = 50.0F;
    give(1, 1, 0, still, 1);
    draw_motion_link(&nodes[0], &link, 0.5F);
    check_point(&origin[0], 75.0F, 100.0F, 150.0F);
    /* and a slot with no motion too */
    link.motion[0] = NULL;
    draw_motion_link(&nodes[0], &link, 0.5F);
    check_point(&origin[0], 75.0F, 100.0F, 150.0F);
    link.motion[1] = NULL;
    draw_motion_link(&nodes[0], &link, 0.5F);
    check_point(&origin[0], 50.0F, 0.0F, 0.0F);
}

TEST(angles_blend_as_plain_numbers)
{
    static NJS_MKEY_A turns[2] = {{0, {0, 0, 0}}, {4, {0, 0, 0x8000}}};
    static NJS_MKEY_A turned[1] = {{0, {0, 0, 0xc000}}};

    setup(NJD_MTYPE_ANG_1, 1);
    give(0, 1, 0, turns, 2);
    give(1, 1, 0, turned, 1);
    link.frame[0] = 2.0F;
    draw_motion_link(&nodes[0], &link, 0.0F);
    check_point(&corner[0], -2.0F, 1.0F, 3.0F);
    draw_motion_link(&nodes[0], &link, 0.5F); /* 0x4000 and 0xc000 */
    check_point(&corner[0], -1.0F, -2.0F, 3.0F);
}

TEST(each_axis_of_an_angle)
{
    static NJS_MKEY_A from[1] = {{0, {0x1000, 0x2000, 0x3000}}};
    static NJS_MKEY_A to[1] = {{0, {0x3000, 0x6000, 0x4000}}};
    int zxy;

    for (zxy = 0; zxy < 2; zxy++) {
        NJS_MATRIX matrix;
        NJS_POINT3 want = {1.0F, 2.0F, 3.0F};

        setup(NJD_MTYPE_ANG_1, 1);
        nodes[0].evalflags = zxy ? NJD_EVAL_ZXY_ANG : 0;
        give(0, 1, 0, from, 1);
        give(1, 1, 0, to, 1);
        draw_motion_link(&nodes[0], &link, 0.5F);
        njUnitMatrix(&matrix);
        (zxy ? njRotateZXY : njRotateXYZ)(&matrix, 0x2000, 0x4000, 0x3800);
        njCalcPoint(&matrix, &want, &want);
        check_point(&corner[0], want.x, want.y, want.z);
    }
}

TEST(a_keyed_scale_takes_the_positions)
{
    static NJS_MKEY_F grown[1] = {{0, {9.0F, 9.0F, 9.0F}}};

    /* the game's bug: the blend of the scales reads the positions */
    setup(NJD_MTYPE_SCL_2, 1);
    nodes[0].pos[0] = 2.0F;
    nodes[0].pos[1] = 3.0F;
    nodes[0].pos[2] = 4.0F;
    give(0, 1, 0, grown, 1);
    give(1, 1, 0, grown, 1);
    draw_motion_link(&nodes[0], &link, 0.5F);
    check_point(&corner[0], 2.0F + 2.0F, 3.0F + 6.0F, 4.0F + 12.0F);
    /* unkeyed, it's the node's own */
    setup(NJD_MTYPE_SCL_2, 1);
    nodes[0].scl[0] = 5.0F;
    nodes[0].scl[1] = 6.0F;
    nodes[0].scl[2] = 7.0F;
    draw_motion_link(&nodes[0], &link, 0.5F);
    check_point(&corner[0], 5.0F, 12.0F, 21.0F);
    motions[0].type = motions[1].type = 0;
    draw_motion_link(&nodes[0], &link, 0.5F);
    check_point(&corner[0], 5.0F, 12.0F, 21.0F);
}

TEST(what_draws_nothing)
{
    setup(NJD_MTYPE_POS_0, 1);
    draw_action_link(&action, 1.01F);
    draw_motion_link(&nodes[0], &link, 1.01F);
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 1.01F);
    link.frame[0] = (Float)FRAMES;
    draw_action_link(&action, 0.0F);
    draw_motion_link(&nodes[0], &link, 0.0F);
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.0F);
    link.frame[0] = 0.0F;
    link.frame[1] = (Float)FRAMES;
    draw_action_link(&action, 0.0F);
    draw_motion_link(&nodes[0], &link, 0.0F);
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.0F);
    link.frame[1] = 0.0F;
    shape_link.frame[0] = (Float)FRAMES;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.0F);
    shape_link.frame[0] = 0.0F;
    shape_link.frame[1] = (Float)FRAMES;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.0F);
    CHECK_INT(draws, 0);
    CHECK_INT(buffers, 0);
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
        nodes[2].evalflags = NJD_EVAL_SKIP; /* and it takes no record */
        nodes[2].pos[0] = 6.0F;
        nodes[2].ang[2] = 0x4000;
        nodes[2].scl[1] = 2.0F;
        nodes[2].sibling = &nodes[3];
        give(0, 1, 2, moves, 3);
        give(1, 1, 2, moves, 3);
        link.frame[0] = link.frame[1] = 4.0F;
        _nj_motion_callback_ = called;
        if (shaped) {
            draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
        } else {
            draw_motion_link(&nodes[0], &link, 0.5F);
        }
        CHECK_INT(draws, 2);
        CHECK_INT(calls, 4);
        CHECK_INT(_stack_size_, 1);
        check_point(&corner[2], 2.0F, 1.0F, 3.0F);
        check_point(&origin[3], 8.0F, 4.0F, -4.0F);
        nodes[2].ang[0] = 0x4000;
        nodes[2].evalflags |= NJD_EVAL_ZXY_ANG;
        if (shaped) {
            draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
        } else {
            draw_motion_link(&nodes[0], &link, 0.5F);
        }
        check_point(&corner[2], 2.0F, -3.0F, 1.0F); /* z before x */
    }
}

static NJS_POINT3 bent[2][2] = {{{0.0F, 1.0F, 2.0F}, {4.0F, 4.0F, 4.0F}},
                                {{8.0F, 1.0F, 0.0F}, {0.0F, 4.0F, 8.0F}}};
static NJS_POINT3 facing[2][2] = {{{1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}},
                                  {{0.0F, 0.0F, 1.0F}, {0.0F, -1.0F, 0.0F}}};
static NJS_MKEY_P bends[2];
static NJS_MKEY_P faces[2];

static void setup_shape(int type)
{
    int i;

    setup(0, 0);
    for (i = 0; i < 2; i++) {
        shape_motions[i].type = (Uint16)type;
        bends[i].keyframe = faces[i].keyframe = i * 4;
        bends[i].key = bent[i];
        faces[i].key = facing[i];
    }
}

TEST(points_alone_draw_the_models_own)
{
    /* the slots' points are morphed, but only points and normals together
     * reach the model */
    setup_shape(NJD_MTYPE_VERT_4);
    shapes[0].one[0].p[0] = bends;
    shapes[0].one[0].nb[0] = 2;
    shape_link.frame[0] = 1.0F;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
    CHECK_PTR(points_at[0], points);
    CHECK_NEAR(buffer[0], 2.0F, 0.01F);
    CHECK_NEAR(buffer[2], 1.5F, 0.01F);
    setup_shape(NJD_MTYPE_NORM_5);
    shapes[1].one[0].p[0] = faces;
    shapes[1].one[0].nb[0] = 2;
    shape_link.frame[1] = 2.0F;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
    CHECK_PTR(normals_at[0], normals);
    /* slot 1's part starts 6 Floats a point in, and its normals 3 more */
    CHECK_NEAR(buffer[18], 0.7071F, 0.01F);
    CHECK_NEAR(buffer[20], 0.7071F, 0.01F);
    CHECK_NEAR(buffer[23], 1.0F, 0.01F); /* the two that cancel */
}

TEST(both_blend_between_the_slots)
{
    int i;

    setup_shape(NJD_MTYPE_VERT_4 | NJD_MTYPE_NORM_5);
    for (i = 0; i < 2; i++) {
        shapes[i].two[0].p[0] = bends;
        shapes[i].two[0].nb[0] = 2;
        shapes[i].two[0].p[1] = faces;
        shapes[i].two[0].nb[1] = 2;
    }
    shape_link.frame[0] = 0.0F;
    shape_link.frame[1] = 4.0F;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.25F);
    /* the blends follow both slots' parts: points, then normals */
    CHECK_NEAR(buffer[24], 2.0F, 0.01F);
    CHECK_NEAR(buffer[26], 1.5F, 0.01F);
    CHECK_NEAR(buffer[27], 3.0F, 0.01F);
    CHECK_NEAR(buffer[30], 0.9487F, 0.01F);
    CHECK_NEAR(buffer[32], 0.3162F, 0.01F);
    CHECK_NEAR(buffer[34], 1.0F, 0.01F);
    /* the game's bug: the model takes each pointer after its run, so the
     * normals for its points, and what follows them for its normals */
    CHECK_PTR(points_at[0], &buffer[30]);
    CHECK_PTR(normals_at[0], &buffer[36]);
    CHECK_PTR(models[0].points, points);
    CHECK_PTR(models[0].normals, normals);
    /* a factor without keys keeps the model's own */
    shapes[0].two[0].p[0] = NULL;
    shapes[1].two[0].p[0] = NULL;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.25F);
    CHECK_PTR(points_at[0], points);
}

TEST(a_shape_key_runs_on_to_the_first)
{
    setup_shape(NJD_MTYPE_VERT_4);
    shapes[0].one[0].p[0] = bends;
    shapes[0].one[0].nb[0] = 2;
    shape_link.frame[0] = 4.5F;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.0F);
    CHECK_NEAR(buffer[0], 4.0F, 0.01F);
    CHECK_NEAR(buffer[2], 1.0F, 0.01F);
}

/* the parts, called alone */

TEST(how_a_motion_starts)
{
    struct nj_motlink_data_info *info = &_nj_motlink_data_info_[1];

    setup(NJD_MTYPE_POS_0, 2);
    link.frame[1] = 3.0F;
    info->factor = info->unk_18 = 9;
    CHECK_INT(action_link_start_motion(&link, 1), 0);
    CHECK_INT(info->factor, 0);
    CHECK_INT(info->unk_18, 0);
    CHECK_FLOAT(info->frame, 3.0F);
    CHECK_PTR(info->mdata, &data[1]);
    CHECK_INT(_nj_motlink_data_cnt_[1], 2);
    CHECK_INT(_nj_motlink_data_type_[1], NJD_MTYPE_POS_0);
    link.frame[1] = (Float)FRAMES;
    CHECK_INT(action_link_start_motion(&link, 1), 1);
    link.motion[1] = NULL;
    CHECK_INT(action_link_start_motion(&link, 1), 0);
    CHECK_INT(_nj_motlink_data_cnt_[1], 0);
    CHECK_INT(_nj_motlink_data_type_[1], 0);
}

TEST(how_a_shape_motion_starts)
{
    struct nj_motlink_data_info *info = &_nj_shapelink_data_info_[1];

    setup(0, 0);
    shape_motions[1].type = NJD_MTYPE_VERT_4 | NJD_MTYPE_NORM_5;
    shape_motions[1].inp_fn = 2;
    _nj_mot_shape_spline_cnt_ = 7;
    info->factor = info->unk_18 = 9;
    CHECK_INT(action_link_start_shape(&shape_link, 1), 0);
    CHECK_INT(info->factor, 0);
    CHECK_INT(info->unk_18, 0);
    CHECK_INT(_nj_mot_shape_spline_cnt_, 0);
    CHECK_INT(_nj_motlink_shape_data_cnt_[1], SHAPE_BOTH);
    CHECK_INT(_nj_motlink_shape_data_type_[1],
              NJD_MTYPE_VERT_4 | NJD_MTYPE_NORM_5);
    shape_motions[1].inp_fn = 2 | 0x40;
    action_link_start_shape(&shape_link, 1);
    CHECK_INT(_nj_mot_shape_spline_cnt_, 1);
    shape_link.frame[1] = (Float)FRAMES;
    CHECK_INT(action_link_start_shape(&shape_link, 1), 1);
    shape_link.motion[1] = NULL;
    CHECK_INT(action_link_start_shape(&shape_link, 1), 0);
    CHECK_INT(_nj_motlink_shape_data_cnt_[1], 0);
    CHECK_INT(_nj_motlink_shape_data_type_[1], 0);
}

TEST(angles_between_later_keys)
{
    static NJS_MKEY_A keys[3] = {
        {2, {100, 200, 300}}, {4, {1000, 2000, 3000}}, {8, {-600, 400, 7000}}};
    Angle out[3];

    setup(0, 0);
    _nj_mot_current_data_ = 1;
    _nj_motlink_data_info_[1].frame = 5.0F; /* a quarter on */
    action_link_sample_angles(keys, 1, 3, out);
    CHECK_NEAR(out[0], 600, 1);
    CHECK_NEAR(out[1], 1600, 1);
    CHECK_NEAR(out[2], 4000, 1);
}

/* each keyed step fills its slot's three, marks the slot, and goes on to the
 * next factor. without keys it takes the node's own, and marks nothing */
TEST(the_keyed_steps)
{
    static NJS_MKEY_A turns[1] = {{0, {11, 12, 13}}};
    void *with[2] = {NULL, NULL};
    Uint32 counts[2] = {0, 1};
    int slot, i;

    setup(0, 0);
    _nj_pos_int_flag_ = _nj_ang_int_flag_ = _nj_scl_int_flag_ = 0;
    for (i = 0; i < 3; i++) {
        nodes[0].pos[i] = 1.0F + (Float)i;
        nodes[0].ang[i] = 21 + i;
        nodes[0].scl[i] = 5.0F + (Float)i;
    }
    for (slot = 0; slot < 2; slot++) {
        struct nj_motlink_data_info *info = &_nj_motlink_data_info_[slot];
        Float *pos = &_nj_motion_link_pos_[slot * 3];
        Float *scl = &_nj_motion_link_scl_[slot * 3];
        Angle *ang = &_nj_motion_link_ang_[slot * 3];
        int before = slot == 0 ? 0 : 1, after = slot == 0 ? 1 : 3;

        _nj_mot_current_data_ = slot;
        info->p = (void *)with;
        info->nb = counts;
        info->frame = 0.0F;
        info->factor = 0;
        action_link_translate_keys(&nodes[0]);
        CHECK_INT(info->factor, 1);
        info->factor = 0;
        action_link_scale_keys(&nodes[0]);
        CHECK_INT(info->factor, 1);
        info->factor = 0;
        action_link_rotate_keys(&nodes[0]);
        CHECK_INT(info->factor, 1);
        CHECK_INT(_nj_pos_int_flag_, before);
        CHECK_INT(_nj_scl_int_flag_, before);
        CHECK_INT(_nj_ang_int_flag_, before);
        for (i = 0; i < 3; i++) {
            CHECK_FLOAT(pos[i], 1.0F + (Float)i);
            CHECK_FLOAT(scl[i], 5.0F + (Float)i);
            CHECK_INT(ang[i], 21 + i);
            pos[i] = scl[i] = -1.0F;
            ang[i] = -1;
        }
        action_link_translate_object(&nodes[0]);
        action_link_scale_object(&nodes[0]);
        action_link_rotate_object(&nodes[0]);
        for (i = 0; i < 3; i++) {
            CHECK_FLOAT(pos[i], 1.0F + (Float)i);
            CHECK_FLOAT(scl[i], 5.0F + (Float)i);
            CHECK_INT(ang[i], 21 + i);
        }
        with[1] = still;
        action_link_translate_keys(&nodes[0]);
        CHECK_INT(info->factor, 2);
        info->factor = 1;
        action_link_scale_keys(&nodes[0]);
        CHECK_INT(info->factor, 2);
        with[1] = turns;
        info->factor = 1;
        action_link_rotate_keys(&nodes[0]);
        CHECK_INT(info->factor, 2);
        with[1] = NULL;
        CHECK_INT(_nj_pos_int_flag_, after);
        CHECK_INT(_nj_scl_int_flag_, after);
        CHECK_INT(_nj_ang_int_flag_, after);
        for (i = 0; i < 3; i++) {
            CHECK_FLOAT(pos[i], 100.0F * (Float)(i + 1));
            CHECK_FLOAT(scl[i], 100.0F * (Float)(i + 1));
            CHECK_INT(ang[i], 11 + i);
        }
    }
}

TEST(the_four_shape_keys_round_one)
{
    static NJS_POINT3 at[4];
    static NJS_MKEY_P keys[4] = {
        {0, &at[0]}, {2, &at[1]}, {4, &at[2]}, {8, &at[3]}};
    static const int round[4][4] = {
        {3, 0, 1, 2}, {0, 1, 2, 3}, {1, 2, 3, 0}, {2, 3, 0, 0}};
    static const Float weights[4] = {0.5F, 0.5F, 0.25F, 1.0F};
    NJS_POINT3 *found[4];
    Uint32 index;
    int i, j;

    setup(0, 0);
    _nj_mot_current_data_ = 1;
    for (i = 0; i < 4; i++) {
        _nj_shapelink_data_info_[1].frame = (Float)keys[i].keyframe + 1.0F;
        action_link_find_shape_key(keys, 4, &index);
        CHECK_INT(index, i);
        CHECK_NEAR(action_link_sample_shape(keys, index, 4, found), weights[i],
                   0.001F);
        for (j = 0; j < 4; j++) {
            CHECK_PTR(found[j], &at[round[i][j]]);
        }
    }
    /* a key alone has no span to weigh by */
    _nj_shapelink_data_info_[1].frame = 2.0F;
    CHECK_FLOAT(action_link_sample_shape(keys, 0, 1, found), 2.0F);
    CHECK_PTR(found[0], &at[0]);
    CHECK_PTR(found[3], &at[0]);
}

TEST(how_two_vectors_blend)
{
    Float first[3] = {1.0F, 2.0F, -3.0F}, second[3] = {5.0F, -6.0F, 9.0F};
    Float out[3], length;
    int i;

    action_link_blend_point(first, second, out, 0.25F);
    CHECK_FLOAT(out[0], 2.0F);
    CHECK_FLOAT(out[1], 0.0F);
    CHECK_FLOAT(out[2], 0.0F);
    action_link_blend_point(first, second, out, 0.5F);
    CHECK_FLOAT(out[1], -2.0F);
    action_link_blend_normal(first, second, out, 0.5F); /* 3, -2, 3 */
    length = sqrtf(22.0F);
    CHECK_NEAR(out[0], 3.0F / length, 0.001F);
    CHECK_NEAR(out[1], -2.0F / length, 0.001F);
    CHECK_NEAR(out[2], 3.0F / length, 0.001F);
    /* a blend whose squared length is just 0.00001 counts as none */
    memset(first, 0, sizeof first);
    memset(second, 0, sizeof second);
    first[0] = 0.003F;
    first[1] = sqrtf(0.00001F - (0.003F * 0.003F));
    for (i = 0; i < 64; i++) {
        length = squared_length(first[0], first[1], 0.0F, 0.0F);
        if (length == 0.00001F) {
            break;
        }
        first[1] = nextafterf(first[1], length < 0.00001F ? 1.0F : 0.0F);
    }
    CHECK_FLOAT(length, 0.00001F);
    action_link_blend_normal(first, second, out, 0.0F);
    CHECK_FLOAT(out[0], 0.0F);
    CHECK_FLOAT(out[1], 0.0F);
    CHECK_FLOAT(out[2], 1.0F);
}

/* which slots' keys gave points and normals */
TEST(the_slots_marks)
{
    int slot;

    for (slot = 0; slot < 2; slot++) {
        setup_shape(NJD_MTYPE_VERT_4);
        shapes[slot].one[0].p[0] = bends;
        shapes[slot].one[0].nb[0] = 2;
        draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
        CHECK_INT(_nj_pnt_int_flag_, slot + 1);
        CHECK_INT(_nj_nml_int_flag_, 0);
        setup_shape(NJD_MTYPE_NORM_5);
        shapes[slot].one[0].p[0] = faces;
        shapes[slot].one[0].nb[0] = 2;
        draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
        CHECK_INT(_nj_pnt_int_flag_, 0);
        CHECK_INT(_nj_nml_int_flag_, slot + 1);
        setup_shape(NJD_MTYPE_VERT_4 | NJD_MTYPE_NORM_5);
        shapes[slot].two[0].p[0] = bends;
        shapes[slot].two[0].nb[0] = 2;
        shapes[slot].two[0].p[1] = faces;
        shapes[slot].two[0].nb[1] = 2;
        draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
        CHECK_INT(_nj_pnt_int_flag_, slot + 1);
        CHECK_INT(_nj_nml_int_flag_, slot + 1);
        CHECK_PTR(points_at[0], &buffer[30]); /* one slot's are enough */
        CHECK_PTR(_nj_shapelink_data_info_[slot].mdata, &shapes[slot].two[1]);
        CHECK_INT(_nj_pos_int_flag_, 0);
        CHECK_INT(_nj_ang_int_flag_, 0);
        CHECK_INT(_nj_scl_int_flag_, 0);
    }
}

TEST(a_slot_that_morphs_nothing)
{
    static NJS_POINT3 kept;

    setup(0, 0);
    _nj_mot_current_data_ = 0;
    _nj_shape_link_point_[0] = _nj_shape_link_normal_[0] = &kept;
    nodes[0].evalflags = NJD_EVAL_HIDE;
    action_link_shape_node_0(&nodes[0]);
    CHECK_PTR(_nj_shape_link_point_[0], &kept);
    nodes[0].evalflags = 0;
    action_link_shape_node_0(&nodes[0]);
    CHECK_PTR(_nj_shape_link_point_[0], points);
    CHECK_PTR(_nj_shape_link_normal_[0], normals);
}

/* the slots may differ in what they key */
TEST(slots_unlike_each_other)
{
    int shaped;

    for (shaped = 0; shaped < 3; shaped++) {
        setup_shape(0);
        motions[0].type = NJD_MTYPE_POS_0;
        motions[0].inp_fn = 1;
        give(0, 1, 0, still, 1);
        shape_motions[0].type = NJD_MTYPE_VERT_4;
        shapes[0].one[0].p[0] = bends;
        shapes[0].one[0].nb[0] = 2;
        shape_link.frame[0] = 4.0F;
        nodes[0].pos[0] = 50.0F;
        if (shaped == 0) {
            draw_action_link(&action, 0.5F);
        } else if (shaped == 1) {
            draw_motion_link(&nodes[0], &link, 0.5F);
        } else {
            draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
            CHECK_NEAR(buffer[0], 8.0F, 0.01F);
        }
        /* slot 0's keys alone are enough */
        check_point(&origin[0], 75.0F, 100.0F, 150.0F);
        CHECK_INT(_nj_pos_int_flag_, 1);
        CHECK_INT(_nj_ang_int_flag_, 0);
        /* the scale's too, which then takes the positions */
        motions[0].type = NJD_MTYPE_SCL_2;
        draw_motion_link(&nodes[0], &link, 0.5F);
        check_point(&corner[0], 100.0F, 0.0F, 0.0F);
        CHECK_INT(_nj_scl_int_flag_, 1);
        CHECK_INT(_nj_pos_int_flag_, 0);
    }
}

static Angle turned_by[3];

static void turn_note(NJS_MATRIX *matrix, Angle x, Angle y, Angle z)
{
    CHECK_PTR(matrix, NULL);
    turned_by[0] = x;
    turned_by[1] = y;
    turned_by[2] = z;
}

/* unkeyed, a node keeps its own to the last bit: slot 0's */
TEST(unkeyed_values_do_not_blend)
{
    int i;

    setup(0, 0);
    _nj_pos_int_flag_ = _nj_ang_int_flag_ = _nj_scl_int_flag_ = 0;
    _nj_rotate_func_ = turn_note;
    _nj_mot_current_frame_ = 0.5F;
    for (i = 0; i < 3; i++) {
        _nj_motion_link_pos_[i] = 1.0F + (Float)i;
        _nj_motion_link_pos_[i + 3] = 100.0F;
        _nj_motion_link_ang_[i] = 7 + i;
        _nj_motion_link_ang_[i + 3] = 1000;
        _nj_motion_link_scl_[i] = 1.0F;
        _nj_motion_link_scl_[i + 3] = 50.0F;
    }
    action_link_transform();
    draw_model_at_origin();
    check_point(&origin[0], 1.0F, 2.0F, 3.0F);
    check_point(&corner[0], 2.0F, 4.0F, 6.0F);
    for (i = 0; i < 3; i++) {
        CHECK_INT(turned_by[i], 7 + i);
    }
}

TEST(at_a_ratio_of_1_all_draw)
{
    setup(0, 0);
    draw_action_link(&action, 1.0F);
    draw_motion_link(&nodes[0], &link, 1.0F);
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 1.0F);
    CHECK_INT(draws, 3);
}

/* a node that skips both turns about x, y, then z, and starts no slot */
TEST(a_skipping_nodes_turns)
{
    NJS_POINT3 want = {1.0F, 2.0F, 3.0F};
    NJS_MATRIX matrix;
    int way;

    setup(0, 0);
    nodes[0].evalflags = NJD_EVAL_SKIP | NJD_EVAL_SHAPE_SKIP;
    nodes[0].ang[0] = 0x1000;
    nodes[0].ang[1] = 0x2000;
    nodes[0].ang[2] = 0x3000;
    njUnitMatrix(&matrix);
    njRotateXYZ(&matrix, 0x1000, 0x2000, 0x3000);
    njCalcPoint(&matrix, &want, &want);
    for (way = 0; way < 3; way++) {
        memset(corner, 0, sizeof corner);
        _nj_mot_current_data_ = 1;
        if (way == 0) {
            draw_action_link(&action, 0.5F);
        } else if (way == 1) {
            draw_motion_link(&nodes[0], &link, 0.5F);
        } else {
            draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
        }
        check_point(&corner[0], want.x, want.y, want.z);
        CHECK_INT(_nj_mot_current_data_, 0);
    }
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
    shapes[0].one[1].p[0] = bends;
    shapes[0].one[1].nb[0] = 2;
    shape_link.frame[0] = 4.0F;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.0F);
    CHECK_INT(draws, 2);
    CHECK_INT(drawn[0], 0);
    CHECK_INT(drawn[1], 3);
    CHECK_NEAR(buffer[0], 8.0F, 0.01F);
    /* no shape motion, or one that morphs nothing */
    setup_shape(0);
    shape_link.motion[0] = NULL;
    draw_shape_motion_link(&nodes[0], &link, &shape_link, 0.5F);
    CHECK_PTR(points_at[0], points);
    CHECK_INT(draws, 1);
}
