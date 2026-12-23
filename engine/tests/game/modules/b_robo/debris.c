/* modules/b_robo/debris.c: ZERO's debris: a piece for each node of his
 * model, its wait, its flight and its end */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_robo/debris.c"

#define OWN_TASK_KILL
#define CHILD_FLAGS 0
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/reckon.h"

#define TASK (&children[0].task)
#define PIECE(i) (&pieces.array[i])

NJS_TEXLIST *erobo_textures;
static struct debris record;
static union {
    void *pointer;
    struct debris_piece array[8];
} pieces;
static NJS_MATRIX stack[16];
static NJS_MODEL models[4];
static NJS_OBJECT nodes[4];
static NJS_ACTION action = {&nodes[0], NULL};
static NJS_POINT3 origin;
static Bool no_room;
static int asked, destroyed, given_back, drawn;
static NJS_POINT3 drawn_at[8];
static NJS_MODEL *drawn_model[8];

void *heap_alloc(int size)
{
    if (no_room) {
        return NULL;
    }
    if (asked++ == 0) {
        CHECK_INT(size, (int)sizeof record);
        return &record;
    }
    CHECK_INT(size, 4 * (int)sizeof(struct debris_piece));
    memset(&pieces, 0xcd, sizeof pieces);
    return &pieces;
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, &pieces);
    given_back++;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, TASK);
    destroyed++;
}

/* each node lies 10 along x and 10 below for each before it */
Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    CHECK(node < 4);
    njGetMatrix(out);
    (*out)[12] = 10.0F * (Float)node;
    (*out)[13] = -10.0F * (Float)node;
    return TRUE;
}

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *posed, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, NULL);
    CHECK_PTR(posed, &action);
    CHECK_FLOAT(frame, 7.0F);
    CHECK_INT((int)node, 4);
    CHECK_PTR(out, &pieces.array[3].matrix);
    return TRUE;
}

void njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p)
{
    p->x = (*m)[12];
    p->y = (*m)[13];
    p->z = (*m)[14];
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    (void)list;
    return 0;
}

void draw_model(NJS_MODEL *model)
{
    NJS_POINT3 middle = {0.0F, 0.0F, 0.0F};

    CHECK(drawn < 8);
    drawn_model[drawn] = model;
    njCalcPoint(NULL, &middle, &drawn_at[drawn++]);
}

/* node 0 has a child, 1, without a model. 2 is 1's sibling, and 3 is 0's */
static void begin(Float share)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(nodes, 0, sizeof nodes);
    nodes[0].model = &models[0];
    nodes[0].child = &nodes[1];
    nodes[0].sibling = &nodes[3];
    nodes[1].sibling = &nodes[2];
    nodes[2].model = &models[2];
    nodes[3].model = &models[3];
    asked = destroyed = given_back = drawn = 0;
    no_room = FALSE;
    frame_step = 0;
    roll_all(share);
    erobo_debris_create(&origin, &action, 7.0F);
}

static void step(int count)
{
    while (count-- > 0) {
        drawn = 0;
        TASK->step(TASK);
    }
}

TEST(each_node_becomes_a_piece)
{
    begin(0.5F);
    CHECK_INT(record.count, 4);
    CHECK_FLOAT(PIECE(2)->matrix[12], 20.0F);
    CHECK_INT(PIECE(0)->steps, -30);
    CHECK_FLOAT(PIECE(3)->offset.x, 0.0F);
    TASK->draw(TASK);
    CHECK_INT(drawn, 3);
    CHECK_PTR(drawn_model[0], &models[0]);
    CHECK_PTR(drawn_model[1], &models[2]);
    CHECK_PTR(drawn_model[2], &models[3]);
    CHECK_FLOAT(drawn_at[1].x, 20.0F); /* the pieces are walked in step */
    CHECK_FLOAT(drawn_at[2].x, 30.0F);
    frame_step = 1;
    TASK->draw(TASK);
    CHECK_INT(drawn, 3);
    TASK->destructor(TASK);
    CHECK_INT(given_back, 1);
}

TEST(without_room_there_is_none)
{
    begin(0.5F);
    no_room = TRUE;
    children_begin();
    erobo_debris_create(&origin, &action, 7.0F);
    CHECK_INT(destroyed, 1);
    no_tasks = TRUE;
    erobo_debris_create(&origin, &action, 7.0F);
    CHECK_INT(destroyed, 1);
}

TEST(a_piece_waits_then_flies_out_and_falls)
{
    begin(0.0F);
    CHECK_INT(PIECE(3)->steps, -60);
    roll_all(0.5F);
    PIECE(3)->steps = -2;
    step(1);
    CHECK_FLOAT(PIECE(3)->speed.x, 0.0F);
    step(1);
    /* away from the middle, but always up */
    CHECK_NEAR(PIECE(3)->speed.x, 0.7071F, 1e-3F);
    CHECK_NEAR(PIECE(3)->speed.y, 1.2071F, 1e-3F);
    CHECK_FLOAT(PIECE(3)->offset.x, 0.0F);
    step(1);
    CHECK_NEAR(PIECE(3)->offset.x, 0.7071F, 1e-3F);
    CHECK_NEAR(PIECE(3)->offset.y, 1.1871F, 1e-3F);
    CHECK_NEAR(drawn_at[2].x, 30.7071F, 1e-3F);
    CHECK_FLOAT(PIECE(2)->offset.x, 0.0F);
}

TEST(its_take_off_scatters_at_random)
{
    static const struct {
        Float share, across, up;
        int spin;
    } cases[] = {{0.0F, -0.5F, 0.0F, -1820}, {0.75F, 0.25F, 0.75F, 910}};
    int i;

    for (i = 0; i < 2; i++) {
        begin(0.0F);
        roll_all(cases[i].share);
        PIECE(1)->steps = -1;
        step(1);
        CHECK_NEAR(PIECE(1)->speed.x, 0.7071F + cases[i].across, 1e-3F);
        CHECK_NEAR(PIECE(1)->speed.y, 0.7071F + cases[i].up, 1e-3F);
        CHECK_NEAR(PIECE(1)->speed.z, cases[i].across, 1e-3F);
        CHECK_NEAR(PIECE(1)->spin_x, cases[i].spin, 1.0F);
        CHECK_NEAR(PIECE(1)->spin_z, cases[i].spin, 1.0F);
        step(1);
        CHECK(PIECE(1)->matrix[0] < 1.0F); /* it spins in its place */
        CHECK_FLOAT(PIECE(1)->matrix[12], 10.0F);
    }
}

TEST(a_piece_with_no_wait_only_falls)
{
    begin(0.999F); /* less than a step's wait truncates to none */
    CHECK_INT(PIECE(1)->steps, 0);
    step(10);
    CHECK_FLOAT(PIECE(1)->speed.x, 0.0F);
    CHECK_NEAR(PIECE(1)->offset.y, -1.1F, 1e-4F);
    CHECK_INT(PIECE(1)->spin_x, 0);
    CHECK_FLOAT(PIECE(1)->matrix[0], 1.0F);
}

TEST(it_goes_once_the_last_piece_has_flown)
{
    begin(0.0F);
    PIECE(0)->steps = PIECE(1)->steps = PIECE(2)->steps = 0;
    step(309);
    CHECK_INT(killed, 0);
    CHECK_INT(drawn, 3);
    step(1);
    CHECK_INT(killed, 1);
    CHECK_INT(drawn, 0);
}
