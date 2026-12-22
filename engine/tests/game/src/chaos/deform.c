/* src/chaos/deform.c: a Chaos's model melted, and put back */
#include <stdlib.h>

#include "check.h"

#include "chaos/deform.c"

#include "fakes/xmtrx.h"

static NJS_MATRIX stack[8];
static NJS_MATRIX poses[4];
static struct chaos_form form;
static int blocks;

void *heap_alloc(int size)
{
    blocks++;
    return memset(malloc((size_t)size + 1), 0xff, (size_t)size + 1);
}

void *heap_calloc(int count, int size)
{
    return memset(heap_alloc(count * size), 0, (size_t)count * (size_t)size);
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    blocks--;
    free(mem);
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    CHECK(node < 4);
    memcpy(out, &poses[node], sizeof *out);
    return TRUE;
}

/* the inverse of a turn and a move, by two calls of its own on the axes */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    Float *f = (Float *)m;
    Float in[16];
    int i, j;

    memcpy(in, f, sizeof in);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            f[(i * 4) + j] = in[(j * 4) + i];
        }
        f[12 + i] = -((in[12] * in[i * 4]) + (in[13] * in[(i * 4) + 1]) +
                      (in[14] * in[(i * 4) + 2]));
    }
    return TRUE;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

/* a root with a child, whose sibling holds nothing, and a node past both */
static NJS_OBJECT nodes[4];
static NJS_MODEL models[4];
static NJS_POINT3 points[4][9];
static NJS_POINT3 was[4][9];

static struct deform *setup(void)
{
    int i, j;

    memset(nodes, 0, sizeof nodes);
    njInitMatrix(stack, 8, 0);
    for (i = 0; i < 4; i++) {
        njUnitMatrix(&poses[i]);
        nodes[i].model = &models[i];
        models[i].points = points[i];
        models[i].nbPoint = i == 3 ? 9 : 2;
        for (j = 0; j < 9; j++) {
            points[i][j].x = (Float)(i + j);
            points[i][j].y = (Float)(10 + j);
            points[i][j].z = (Float)(-i - 1);
        }
    }
    nodes[0].child = &nodes[1];
    nodes[1].sibling = &nodes[2];
    nodes[0].sibling = &nodes[3];
    nodes[2].model = NULL;
    memcpy(was, points, sizeof was);
    chaos_params = &form;
    form.height = 32.0F;
    form.melt_grain = 16.0F;
    form.melt_spread = 3.0F;
    form.model_y = 5.0F;
    blocks = 0;
    return deform_create(nodes, NULL);
}

TEST(a_deformer_lists_the_tree)
{
    struct deform *deform = setup();
    static const int depths[4] = {0, 1, 1, 0};
    int i;

    CHECK_INT(deform->count, 4);
    CHECK_INT(deform->mode, DEFORM_IDLE);
    for (i = 0; i < 4; i++) {
        CHECK_PTR(deform->nodes[i].object, &nodes[i]);
        CHECK_INT(deform->nodes[i].depth, depths[i]);
        if (i != 2) {
            CHECK_INT(memcmp(deform->nodes[i].points, was[i],
                             sizeof(NJS_POINT3) * (size_t)models[i].nbPoint),
                      0);
        }
    }
    CHECK_PTR(deform->nodes[2].points, NULL);
    CHECK_INT(memcmp(points, was, sizeof was), 0);
    CHECK_INT(blocks, 2 + 6);
    CHECK_INT(_stack_size_, 1);
    deform_free(deform);
    CHECK_INT(blocks, 0);
}

TEST(a_deformer_of_deeper_trees)
{
    struct deform *deform;

    setup();
    nodes[1].sibling = NULL;
    nodes[1].child = &nodes[2]; /* climbs two at once to 3 */
    deform = deform_create(nodes, NULL);
    CHECK_INT(deform->count, 4);
    CHECK_INT(deform->nodes[2].depth, 2);
    CHECK_INT(deform->nodes[3].depth, 0);
    CHECK_PTR(deform->nodes[3].object, &nodes[3]);
    deform_free(deform);
    memset(nodes, 0, sizeof nodes);
    deform = deform_create(nodes, NULL);
    CHECK_INT(deform->count, 1);
    deform_free(deform);
}

TEST(a_deformer_keeps_where_the_pose_put_points)
{
    struct deform *deform;

    setup();
    njRotateY(&poses[1], 0x4000); /* x to -z, z to x */
    njTranslate(&poses[1], 0.0F, 0.0F, 0.0F);
    deform = deform_create(nodes, NULL);
    /* 1, 10, -2 */
    check_point(&deform->nodes[1].posed[0].pos, -2.0F, 10.0F, -1.0F);
    CHECK_NEAR((Float)deform->nodes[1].posed[0].ang_y,
               atan2f(-1.0F, -2.0F) * 32768.0F / 3.14159265F, 2.0F);
    CHECK_NEAR((Float)deform->nodes[1].posed[0].ang_z,
               atan2f(10.0F, -2.0F) * 32768.0F / 3.14159265F, 2.0F);
    deform_free(deform);
}

TEST(points_go_back)
{
    struct deform *deform = setup();

    memset(points, 0, sizeof points);
    deform_step(deform); /* idle: they stay */
    CHECK_FLOAT(points[3][8].y, 0.0F);
    deform->unk_18 = deform->unk_1c = deform->unk_24 = 7;
    fun_8c0fce40(deform);
    CHECK_INT(deform->mode, DEFORM_HOLD);
    CHECK_FLOAT(deform->unk_0c, 1.0F);
    CHECK_FLOAT(deform->unk_10, 0.98F);
    CHECK_INT(deform->unk_18, 0);
    CHECK_INT(deform->unk_1c, 0);
    CHECK_INT(deform->unk_24, 0x200);
    deform_step(deform);
    CHECK_FLOAT(points[3][8].y, 0.0F);
    CHECK_INT(deform->mode, DEFORM_HOLD);
    deform->mode = DEFORM_RESTORE;
    deform_step(deform);
    CHECK_INT(deform->mode, DEFORM_IDLE);
    CHECK_INT(memcmp(points[3], was[3], sizeof was[3]), 0);
    CHECK_INT(memcmp(points[0], was[0], 2 * sizeof was[0][0]), 0);
    CHECK_FLOAT(points[0][2].y, 0.0F); /* past its count */
    deform_free(deform);
}

/* each point sinks by at most its limit, which goes by its index's low 3
 * bits, to model_y under the origin. it spreads by the scale squared */
TEST(points_melt)
{
    struct deform *deform = setup();
    int j;

    deform->mode = DEFORM_MELT;
    deform->scale = 0.0F;
    deform_step(deform);
    CHECK_INT(memcmp(points[3], was[3], sizeof was[3]), 0);
    deform->scale = 0.25F;
    deform_step(deform);
    for (j = 0; j < 9; j++) {
        /* the angle's sine moves x and its cosine z */
        Float x = (Float)(3 + j), z = -4.0F;
        Float length = njSqrt((x * x) + (z * z));
        Float reach = 0.0625F * 3.0F;
        Float sink = 0.25F * (Float)(16 + (j & 7)) * 2.0F;

        check_point(&points[3][j], x + (reach * z / length),
                    (Float)(10 + j) - sink, z + (reach * x / length));
    }
    CHECK_INT(deform->mode, DEFORM_MELT);
    deform->scale = 10.0F; /* all the way: model_y below */
    deform_step(deform);
    CHECK_NEAR(points[3][0].y, -5.0F, 0.01F);
    CHECK_NEAR(points[3][8].y, -5.0F, 0.01F);
    CHECK_INT(_stack_size_, 1);
    /* one lower already comes up to it */
    deform->scale = 0.0F;
    deform->nodes[3].points[0].y = -9.0F;
    deform_step(deform);
    CHECK_NEAR(points[3][0].y, -5.0F, 0.01F);
    deform_free(deform);
}

/* the sink is down in the pose, whichever way the node lies */
TEST(a_turned_node_melts_down)
{
    struct deform *deform;

    setup();
    njTranslate(&poses[0], 0.0F, 40.0F, 0.0F);
    njRotateZ(&poses[0], 0x4000); /* its x is the pose's y */
    form.melt_spread = 0.0F;
    deform = deform_create(nodes, NULL);
    deform->mode = DEFORM_MELT;
    deform->scale = 0.25F;
    deform_step(deform);
    check_point(&points[0][0], 0.0F - 8.0F, 10.0F, -1.0F);
    check_point(&points[0][1], 1.0F - 8.5F, 11.0F, -1.0F);
    deform_free(deform);
}

TEST(moved_points_are_used)
{
    struct deform *deform = setup();
    NJS_POINT3 moved[2], others[9];

    deform->nodes[0].moved = moved;
    deform->nodes[3].moved = others;
    deform_use_moved(deform);
    CHECK_PTR(models[0].points, moved);
    CHECK_PTR(models[1].points, NULL);
    CHECK_PTR(models[3].points, others);
    CHECK_PTR(models[2].points, points[2]); /* its node has no model */
    deform_free(deform);
}
