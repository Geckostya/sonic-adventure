/* src/draw/tree.c: each node's moves, on the matrix stack the calls reach */
#include "check.h"

#include "draw/tree.c"

#include "fakes/xmtrx.h"

#define NODES 8

static NJS_OBJECT nodes[NODES];
static NJS_MODEL models[NODES];
static NJS_MATRIX stack[16];
static int drawn[NODES * 2], draws;
static NJS_POINT3 origin[NODES], corner[NODES];
static int buffers;

void njGetkmPointer(void)
{
    buffers++;
}

void njSetkmPointer(void)
{
    buffers--;
}

/* where the model's 0, 0, 0 and 1, 2, 3 land */
void draw_model_nested(NJS_MODEL *model)
{
    int node = (int)(model - models);
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 one = {1.0F, 2.0F, 3.0F};

    CHECK_INT(buffers, 1);
    CHECK(node >= 0 && node < NODES);
    drawn[draws++] = node;
    njCalcPoint(NULL, &zero, &origin[node]);
    njCalcPoint(NULL, &one, &corner[node]);
}

static void setup(void)
{
    int i;

    memset(nodes, 0, sizeof nodes);
    for (i = 0; i < NODES; i++) {
        nodes[i].model = &models[i];
        nodes[i].evalflags = NJD_EVAL_BREAK;
        nodes[i].scl[0] = nodes[i].scl[1] = nodes[i].scl[2] = 1.0F;
    }
    draws = buffers = 0;
    njInitMatrix(stack, 16, 0);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

TEST(every_flag_set_skips_its_own_moves_alone)
{
    Uint32 flags;

    for (flags = 0; flags <= UNIT_ALL; flags++) {
        NJS_POINT3 point = {1.0F, 2.0F, 3.0F};
        Float swap;

        setup();
        nodes[0].evalflags |= flags;
        nodes[0].pos[0] = 10.0F;
        nodes[0].pos[1] = 20.0F;
        nodes[0].pos[2] = 30.0F;
        nodes[0].ang[2] = 0x4000; /* x goes to y, and y to -x */
        nodes[0].scl[0] = 2.0F;
        nodes[0].scl[2] = 3.0F;
        draw_tree(&nodes[0]);
        if (!(flags & NJD_EVAL_UNIT_SCL)) {
            point.x *= 2.0F;
            point.z *= 3.0F;
        }
        if (!(flags & NJD_EVAL_UNIT_ANG)) {
            swap = point.x;
            point.x = -point.y;
            point.y = swap;
        }
        if (!(flags & NJD_EVAL_UNIT_POS)) {
            point.x += 10.0F;
            point.y += 20.0F;
            point.z += 30.0F;
        }
        CHECK_INT(draws, 1);
        check_point(&corner[0], point.x, point.y, point.z);
        CHECK_INT(buffers, 0);
    }
}

/* each set of flags, against the same moves made by hand, with every value
 * its own, and the stack back where it was */
TEST(every_value_goes_where_it_belongs)
{
    Uint32 flags;

    for (flags = 0; flags < 16; flags++) {
        Uint32 set = (flags & UNIT_ALL) | (flags & 8 ? NJD_EVAL_ZXY_ANG : 0);
        NJS_POINT3 want = {1.0F, 2.0F, 3.0F};
        NJS_MATRIX matrix;

        setup();
        nodes[0].evalflags |= set;
        nodes[0].pos[0] = 10.0F;
        nodes[0].pos[1] = 20.0F;
        nodes[0].pos[2] = 30.0F;
        nodes[0].ang[0] = 0x1000;
        nodes[0].ang[1] = 0x2700;
        nodes[0].ang[2] = 0x4300;
        nodes[0].scl[0] = 2.0F;
        nodes[0].scl[1] = 5.0F;
        nodes[0].scl[2] = 7.0F;
        njUnitMatrix(&matrix);
        if (!(set & NJD_EVAL_UNIT_POS)) {
            njTranslate(&matrix, 10.0F, 20.0F, 30.0F);
        }
        if (!(set & NJD_EVAL_UNIT_ANG)) {
            if (set & NJD_EVAL_ZXY_ANG) {
                njRotateZXY(&matrix, 0x1000, 0x2700, 0x4300);
            } else {
                njRotateXYZ(&matrix, 0x1000, 0x2700, 0x4300);
            }
        }
        if (!(set & NJD_EVAL_UNIT_SCL)) {
            njScale(&matrix, 2.0F, 5.0F, 7.0F);
        }
        njCalcPoint(&matrix, &want, &want);
        njPushMatrix(NULL);
        njPushMatrix(NULL);
        draw_tree(&nodes[0]);
        check_point(&corner[0], want.x, want.y, want.z);
        CHECK_INT(_stack_size_, 3);
    }
}

TEST(zxy_turns_in_its_own_order)
{
    static const Uint32 sets[4] = {0, NJD_EVAL_UNIT_POS, NJD_EVAL_UNIT_SCL,
                                   NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_SCL};
    int i;

    for (i = 0; i < 4; i++) {
        NJS_POINT3 xyz;

        setup();
        nodes[0].evalflags |= sets[i];
        nodes[0].ang[0] = 0x4000;
        nodes[0].ang[2] = 0x4000;
        draw_tree(&nodes[0]);
        xyz = corner[0];
        nodes[0].evalflags |= NJD_EVAL_ZXY_ANG;
        draw_tree(&nodes[0]);
        CHECK(fabsf(xyz.x - corner[0].x) + fabsf(xyz.y - corner[0].y) +
                  fabsf(xyz.z - corner[0].z) >
              0.5F);
        CHECK_NEAR(njScalor(&corner[0]), njScalor(&xyz), 0.001F);
    }
}

TEST(children_ride_their_parent_and_siblings_do_not)
{
    setup();
    nodes[0].evalflags = 0;
    nodes[0].child = &nodes[1];
    nodes[0].sibling = &nodes[2];
    nodes[0].pos[0] = 10.0F;
    nodes[1].pos[1] = 5.0F;
    nodes[1].sibling = &nodes[3];
    nodes[2].pos[0] = 1.0F;
    nodes[3].pos[2] = 7.0F;
    draw_tree(&nodes[0]);
    CHECK_INT(draws, 4);
    CHECK_INT(drawn[0], 0);
    CHECK_INT(drawn[1], 1);
    CHECK_INT(drawn[2], 3);
    CHECK_INT(drawn[3], 2);
    check_point(&origin[1], 10.0F, 5.0F, 0.0F);
    check_point(&origin[3], 10.0F, 0.0F, 7.0F);
    check_point(&origin[2], 1.0F, 0.0F, 0.0F);
}

TEST(a_hidden_node_still_moves_its_children)
{
    Uint32 flags;

    for (flags = 0; flags <= UNIT_ALL; flags++) {
        setup();
        nodes[0].evalflags = NJD_EVAL_HIDE | flags;
        nodes[0].child = &nodes[1];
        nodes[0].pos[0] = 10.0F;
        draw_tree(&nodes[0]);
        CHECK_INT(draws, 1);
        CHECK_INT(drawn[0], 1);
        check_point(&origin[1], flags & NJD_EVAL_UNIT_POS ? 0.0F : 10.0F, 0.0F,
                    0.0F);
        /* and one with the break bit draws no child */
        setup();
        nodes[0].evalflags = NJD_EVAL_BREAK | flags;
        nodes[0].child = &nodes[1];
        draw_tree(&nodes[0]);
        CHECK_INT(draws, 1);
        CHECK_INT(drawn[0], 0);
    }
}
