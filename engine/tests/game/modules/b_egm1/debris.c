/* modules/b_egm1/debris.c: a model flung apart: a piece for each node, its
 * flight, its trail and the end of them all */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_egm1/debris.c"

#define CHILD_FLAGS 0
#include "modules/b_egm1/hornet.h"

#define NODES 5
#define PIECE(i) (&pieces.array[i])

static union {
    void *pointer;
    struct debris_piece array[NODES];
} pieces;
static NJS_OBJECT nodes[NODES];
static NJS_MODEL models[NODES];
static NJS_TEXLIST textures;
static NJS_POINT3 middle, drawn_at[NODES], drawn_x[NODES], trailed;
static struct angles turned;
static struct debris_config config;
static int given_back, drawn, trails, trail_steps;

void *heap_alloc(int size)
{
    CHECK_INT(size, NODES * (int)sizeof(struct debris_piece));
    memset(&pieces, 0, sizeof pieces);
    return &pieces;
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, &pieces);
    given_back++;
}

void njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p)
{
    p->x = (*m)[12];
    p->y = (*m)[13];
    p->z = (*m)[14];
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &textures);
    return 0;
}

void draw_model(NJS_MODEL *model)
{
    CHECK(model != NULL);
    CHECK(drawn < NODES);
    drawn_at[drawn] = placed(0.0F, 0.0F, 0.0F);
    drawn_x[drawn++] = placed(1.0F, 0.0F, 0.0F);
}

static void trail(NJS_POINT3 *pos, int steps)
{
    trailed = *pos;
    trail_steps = steps;
    trails++;
}

/* node 0's child is 1, whose child is 2 and sibling 3. 0's sibling is 4 */
static void begin(void)
{
    int i;

    hornet_begin(WRECK_BURST);
    given_back = drawn = trails = 0;
    memset(nodes, 0, sizeof nodes);
    for (i = 0; i < NODES; i++) {
        nodes[i].model = &models[i];
    }
    nodes[0].child = &nodes[1];
    nodes[0].sibling = &nodes[4];
    nodes[1].child = &nodes[2];
    nodes[1].sibling = &nodes[3];
    nodes[0].pos[1] = 1.0F;
    nodes[1].pos[0] = 10.0F;
    nodes[2].pos[0] = 5.0F;
    nodes[3].pos[2] = -10.0F;
    nodes[4].pos[1] = 7.0F;
    middle.x = 100.0F;
    middle.y = 50.0F;
    middle.z = 0.0F;
    turned.x = turned.y = turned.z = 0;
    config.texlist = &textures;
    config.object = &nodes[0];
    config.pos = &middle;
    config.ang = &turned;
    config.trail = trail;
    config.spin = 0x1000;
    config.speed = 2.0F;
    config.delay = 12;
}

static void step(int count)
{
    while (count-- > 0) {
        drawn = 0;
        STEP_CHILD(0);
    }
}

TEST(each_node_gives_a_piece_at_twice_its_size)
{
    begin();
    egg_hornet_debris_create(&config);
    CHECK_INT(((struct debris *)children[0].task.extra)->count, NODES);
    CHECK_AT(PIECE(1)->pos, 120.0F, 52.0F, 0.0F);
    CHECK_AT(PIECE(2)->pos, 130.0F, 52.0F, 0.0F);
    CHECK_AT(PIECE(3)->pos, 100.0F, 52.0F, -20.0F);
    CHECK_AT(PIECE(4)->pos, 100.0F, 64.0F, 0.0F);
    CHECK_FLOAT(PIECE(1)->matrix[0], 2.0F);
    CHECK_FLOAT(PIECE(1)->matrix[12], 0.0F);
    CHECK_PTR(PIECE(0)->model, NULL); /* the first never draws */
    CHECK_PTR(PIECE(4)->model, &models[4]);
    children[0].task.draw(&children[0].task);
    CHECK_INT(drawn, 4);
    CHECK_AT(drawn_at[0], 120.0F, 52.0F, 0.0F);
    CHECK_AT(drawn_x[0], 122.0F, 52.0F, 0.0F);
}

TEST(nodes_and_the_whole_are_turned)
{
    begin();
    turned.y = 0x4000;
    nodes[1].ang[2] = 0x4000;
    egg_hornet_debris_create(&config);
    CHECK_AT(PIECE(1)->pos, 100.0F, 52.0F, -20.0F);
    CHECK_AT(PIECE(2)->pos, 100.0F, 62.0F, -20.0F); /* past the turned one */
    CHECK_AT(PIECE(3)->pos, 80.0F, 52.0F, 0.0F); /* its sibling isn't */
}

TEST(pieces_fly_out_and_up)
{
    begin();
    roll_all(0.75F);
    egg_hornet_debris_create(&config);
    CHECK_AT(PIECE(1)->speed, 2.0F, 1.0F, 0.0F);
    CHECK_AT(PIECE(3)->speed, 0.0F, 1.0F, -2.0F);
    CHECK_AT(PIECE(4)->speed, 2.0F, 1.0F, 0.0F); /* right above */
    CHECK_AT(PIECE(1)->accel, 0.0F, -0.04F, 0.0F);
    CHECK_INT(PIECE(2)->spin.x, 0x400);
    CHECK_INT(PIECE(2)->spin.y, 0x400);
    CHECK_INT(PIECE(2)->spin.z, 0x400);
    CHECK_INT(PIECE(3)->delay, 36);
    step(1);
    CHECK_AT(PIECE(1)->pos, 122.0F, 53.0F, 0.0F);
    CHECK_NEAR(PIECE(1)->speed.y, 0.96F, 1e-5F);
    CHECK_INT(PIECE(1)->ang.x, 0x400);
    step(1);
    CHECK_AT(PIECE(1)->pos, 124.0F, 53.96F, 0.0F);
    CHECK_INT(PIECE(1)->ang.z, 0x800);
    CHECK_AT(drawn_x[0], 126.0F, 53.96F, 0.0F); /* it is drawn unspun */
}

TEST(each_piece_trails)
{
    begin();
    egg_hornet_debris_create(&config);
    step(3);
    CHECK_INT(trails, 12);
    CHECK_INT(trail_steps, 3);
    CHECK_FLOAT(trailed.x, PIECE(4)->pos.x);
    CHECK_FLOAT(trailed.y, PIECE(4)->pos.y);
    begin();
    config.trail = NULL;
    egg_hornet_debris_create(&config);
    step(3);
    CHECK_INT(trails, 0);
}

TEST(a_node_without_a_model_gives_none)
{
    begin();
    nodes[1].model = NULL;
    egg_hornet_debris_create(&config);
    CHECK_INT(((struct debris *)children[0].task.extra)->count, NODES);
    CHECK_AT(PIECE(2)->pos, 130.0F, 52.0F, 0.0F); /* its child still does */
    step(1);
    CHECK_INT(drawn, 3);
    CHECK_INT(trails, 3);
}

TEST(they_end_once_all_are_down)
{
    int count = 0;

    begin();
    egg_hornet_debris_create(&config);
    while (killed == 0) {
        step(1);
        CHECK(++count < 1000);
    }
    CHECK_INT(given_back, 1);
    CHECK_INT(drawn, 0);
    CHECK_NEAR(PIECE(4)->pos.y, -1.0F, 1.5F); /* the highest falls last */
    CHECK(PIECE(1)->pos.y < PIECE(4)->pos.y);
    /* 64 + n - 0.02 * n * (n - 1) comes to 0 after 87 steps */
    CHECK_INT(count, 88);
}

TEST(without_a_task_there_are_none)
{
    begin();
    no_tasks = TRUE;
    egg_hornet_debris_create(&config);
    CHECK_INT(made, 0);
}
