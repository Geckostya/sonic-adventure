/* src/player/weld.c: a player's welds under a motion the caller gives */
#include "check.h"
#include "fakes/xmtrx.h"

#include "player/weld.c"

static NJS_MATRIX stack[8];
static struct player record;
static struct player_action actions[1];
static NJS_OBJECT model, other_model, part_a, part_b;
static NJS_MODEL model_a, model_b;
static NJS_POINT3 points_a[4], points_b[4], normals_a[4], normals_b[4];
static NJS_MATRIX nodes[8];
static NJS_MOTION motion;
static int poses, inverses;

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 3);
    return &record;
}

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, &_unit_matrix_);
    CHECK_PTR(action->object, &model);
    CHECK_PTR(action->motion, &motion);
    CHECK_FLOAT(frame, 2.5F);
    CHECK_INT(node, 17);
    CHECK_PTR(out, NULL);
    poses++;
    return TRUE;
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    memcpy(out, &nodes[node], sizeof *out);
    return TRUE;
}

/* a turn and a move's inverse */
Bool njInvertMatrix(NJS_MATRIX *matrix)
{
    Float *m = (Float *)matrix, from[16];
    int i, j;

    memcpy(from, m, sizeof from);
    for (i = 0; i < 3; i++) {
        m[12 + i] = 0.0F;
        for (j = 0; j < 3; j++) {
            m[(i * 4) + j] = from[(j * 4) + i];
            m[12 + i] -= from[12 + j] * from[(i * 4) + j];
        }
    }
    inverses++;
    return TRUE;
}

/* node 1 is moved by 10 along x, and node 2 is moved by 4 along y and turned
 * so that its x is the world's y and its y the world's -x */
static void setup(struct weld *welds)
{
    njInitMatrix(stack, 8, 0);
    njUnitMatrix(&nodes[1]);
    njTranslate(&nodes[1], 10.0F, 0.0F, 0.0F);
    njUnitMatrix(&nodes[2]);
    njTranslate(&nodes[2], 0.0F, 4.0F, 0.0F);
    njRotateZ(&nodes[2], 0x4000);
    model_a.points = points_a;
    model_a.normals = normals_a;
    model_b.points = points_b;
    model_b.normals = normals_b;
    part_a.model = &model_a;
    part_b.model = &model_b;
    actions[0].nodes = 17;
    record.anim.actions = actions;
    record.anim.welds = welds;
    record.anim.weld_mode = PLAYER_WELDING;
}

static void near(NJS_POINT3 *at, Float x, Float y, Float z)
{
    CHECK_NEAR(at->x, x, 0.001F);
    CHECK_NEAR(at->y, y, 0.001F);
    CHECK_NEAR(at->z, z, 0.001F);
}

/* two shared vertices: a's point and normal, then b's */
static NJS_POINT3 vertices[8] = {
    {1.0F, 2.0F, 3.0F}, {1.0F, 0.0F, 0.0F}, {5.0F, 6.0F, 7.0F},
    {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F},
    {0.0F, 0.0F, 3.0F}, {0.0F, 0.0F, 1.0F},
};
static Uint16 indices[4] = {2, 1, 0, 3};

TEST(a_player_with_no_welds_is_only_posed)
{
    struct weld welds[1] = {{0}};

    setup(welds);
    player_weld(3, &model, &motion, 2.5F);
    CHECK_INT(poses, 1);
}

TEST(a_weld_of_both_meets_halfway)
{
    struct weld welds[2] = {
        {&model, &part_a, &part_b, 2, WELD_BOTH, 1, 2, vertices, indices}, {0}};

    setup(welds);
    player_weld(3, &model, &motion, 2.5F);
    /* a's is at 11, 2, 3 and b's at -6, 9, 7 */
    near(&points_a[2], 2.5F - 10.0F, 5.5F, 5.0F);
    near(&points_b[1], 1.5F, -2.5F, 5.0F);
    /* the normals: x and y, halved */
    near(&normals_a[2], 0.7071F, 0.7071F, 0.0F);
    near(&normals_b[1], 0.7071F, -0.7071F, 0.0F);
    /* the second: 10, 0, 1 and 0, 4, 3 */
    near(&points_a[0], -5.0F, 2.0F, 2.0F);
    near(&points_b[3], -2.0F, -5.0F, 2.0F);
    near(&normals_a[0], 0.0F, 0.0F, 1.0F);
    near(&normals_b[3], 0.0F, 0.0F, 1.0F);
    near(&points_a[1], 0.0F, 0.0F, 0.0F);
    CHECK_INT(inverses, 2);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_weld_to_a_moves_bs_vertices_onto_as)
{
    struct weld welds[2] = {
        {&model, &part_a, &part_b, 1, WELD_TO_A, 1, 2, vertices, indices}, {0}};

    setup(welds);
    player_weld(3, &model, &motion, 2.5F);
    near(&points_a[2], 1.0F, 2.0F, 3.0F);
    near(&normals_a[2], 1.0F, 0.0F, 0.0F);
    /* 11, 2, 3 in b's terms */
    near(&points_b[1], -2.0F, -11.0F, 3.0F);
    near(&normals_b[1], 0.0F, -1.0F, 0.0F);
    near(&points_b[3], 0.0F, 0.0F, 0.0F);
    CHECK_INT(inverses, 1);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_weld_to_b_moves_as_vertices_onto_bs)
{
    struct weld welds[2] = {
        {&model, &part_a, &part_b, 2, WELD_TO_B, 1, 2, vertices, indices}, {0}};

    setup(welds);
    player_weld(3, &model, &motion, 2.5F);
    near(&points_b[1], 5.0F, 6.0F, 7.0F);
    near(&normals_b[1], 1.0F, 0.0F, 0.0F);
    /* -6, 9, 7 in a's terms */
    near(&points_a[2], -16.0F, 9.0F, 7.0F);
    near(&normals_a[2], 0.0F, 1.0F, 0.0F);
    near(&points_a[0], -10.0F, 4.0F, 3.0F);
    near(&normals_a[0], 0.0F, 0.0F, 1.0F);
    CHECK_INT(inverses, 1);
    CHECK_INT(_stack_size_, 1);
}

TEST(marks_keep_a_nodes_point_and_axis)
{
    struct weld welds[7] = {
        {&model, &part_a, NULL, 0, WELD_MARK, 2, 0, NULL, NULL},
        {&model, &part_a, NULL, 1, WELD_MARK + 1, 2, 0, NULL, NULL},
        {&model, &part_a, NULL, 2, WELD_MARK + 2, 2, 0, NULL, NULL},
        {&model, &part_a, NULL, 0, WELD_MARK + 3, 1, 0, NULL, NULL},
        {&model, &part_a, NULL, 1, WELD_MARK + 4, 1, 0, NULL, NULL},
        {&model, &part_a, NULL, 9, WELD_MARK + 5, 1, 0, NULL, NULL},
        {0}};

    setup(welds);
    player_weld(3, &model, &motion, 2.5F);
    near(&record.weld_point0, 0.0F, 4.0F, 0.0F);
    near(&record.weld_axis0, 0.0F, 1.0F, 0.0F);
    near(&record.weld_point1, 0.0F, 4.0F, 0.0F);
    near(&record.weld_axis1, -1.0F, 0.0F, 0.0F);
    near(&record.weld_point2, 0.0F, 4.0F, 0.0F);
    near(&record.weld_axis2, 0.0F, 0.0F, 1.0F);
    near(&record.weld_point3, 10.0F, 0.0F, 0.0F);
    near(&record.weld_axis3, 1.0F, 0.0F, 0.0F);
    near(&record.weld_point4, 10.0F, 0.0F, 0.0F);
    near(&record.weld_axis4, 0.0F, 1.0F, 0.0F);
    near(&record.weld_point5, 10.0F, 0.0F, 0.0F);
    near(&record.weld_axis5, 0.0F, 0.0F, 1.0F);
    CHECK_INT(inverses, 0);
    CHECK_INT(_stack_size_, 1);
}

TEST(another_models_weld_and_one_turned_off_do_nothing)
{
    struct weld welds[3] = {
        {&other_model, &part_a, &part_b, 1, WELD_TO_A, 1, 2, vertices, indices},
        {&model, &part_a, &part_b, 1, WELD_OFF, 1, 2, vertices, indices},
        {0}};

    setup(welds);
    player_weld(3, &model, &motion, 2.5F);
    near(&points_a[2], 0.0F, 0.0F, 0.0F);
    near(&points_b[1], 0.0F, 0.0F, 0.0F);
    CHECK_INT(_stack_size_, 1);
}
