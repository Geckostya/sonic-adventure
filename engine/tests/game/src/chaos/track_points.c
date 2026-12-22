/* src/chaos/chaos.c's chaos_track_points: marks on a posed model, in the
 * world */
#include "check.h"

#include "chaos/chaos.c"

#include "fakes/xmtrx.h"

struct boss_point boss_points[BOSS_POINTS];
Sint8 chaos_current_form;

static NJS_MATRIX stack[8];
static NJS_MATRIX block;
static int blocks;

void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof(NJS_MATRIX));
    blocks++;
    return &block;
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, &block);
    blocks--;
}

/* node n stands n along x */
Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    njUnitMatrix(out);
    njTranslate(out, (Float)node, 0.0F, 0.0F);
    return TRUE;
}

TEST(points_follow_the_marks_up_to_the_end)
{
    static struct boss_mark marks[3] = {{2, 0, {10.0F, 0.0F, 0.0F}},
                                        {0, 1, {0.0F, 0.0F, 5.0F}},
                                        {-1, 0, {0.0F, 0.0F, 0.0F}}};
    struct task_work work;

    memset(&work, 0, sizeof work);
    njInitMatrix(stack, 8, 0);
    chaos_axes[0].x = chaos_axes[1].y = chaos_axes[2].z = 1.0F;
    work.pos.x = 100.0F;
    work.ang.y = NJM_DEG_ANG(180);
    boss_points[0].pos.x = 9.0F;
    boss_points[2].pos.x = 77.0F;
    chaos_track_points(&work, marks, 3.0F);
    CHECK_FLOAT(boss_points[0].last.x, 9.0F);
    CHECK_NEAR(boss_points[0].pos.x, 112.0F, 0.01F);
    CHECK_NEAR(boss_points[0].pos.y, 3.0F, 0.01F);
    CHECK_NEAR(boss_points[0].axis.x, 1.0F, 0.01F);
    CHECK_NEAR(boss_points[1].pos.z, 5.0F, 0.01F);
    CHECK_NEAR(boss_points[1].axis.y, 1.0F, 0.01F);
    CHECK_FLOAT(boss_points[2].pos.x, 77.0F);
    CHECK_INT(blocks, 0);
    /* Chaos 6's model faces a quarter turn off the others' */
    chaos_current_form = CHAOS_6;
    work.ang.y = NJM_DEG_ANG(90);
    chaos_track_points(&work, marks, 0.0F);
    CHECK_NEAR(boss_points[0].pos.x, 112.0F, 0.01F);
    CHECK_NEAR(boss_points[0].last.x, 112.0F, 0.01F);
    CHECK_FLOAT(boss_points[0].pos.y, 0.0F);
    CHECK_NEAR(boss_points[0].pos.z, 0.0F, 0.01F);
    chaos_current_form = 0;
    njPushMatrix(NULL);
    chaos_track_points(&work, marks, 0.0F); /* a quarter turn: x to -z */
    CHECK_INT(_stack_size_, 2);
    CHECK_NEAR(boss_points[0].pos.x, 100.0F, 0.01F);
    CHECK_NEAR(boss_points[0].pos.z, -12.0F, 0.01F);
}
