/* src/chaos/ribbon.c: the beads that run along strands in a Chaos */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "chaos/ribbon.c"
#undef rand

#include "fakes/xmtrx.h"

#define HALF ((RAND_MAX + 1) / 2)
#define TASKS 16

static NJS_MATRIX stack[8], matrices[4];
static struct task tasks[TASKS];
static struct ribbon_bead beads[TASKS];
static int made, kills, frees;
static Bool full;
static struct chaos owner;
static NJS_POINT3 path[7] = {{0.0F, 0.0F, 0.0F}, {1.0F, 2.0F, 0.0F},
                             {2.0F, 0.0F, 3.0F}, {3.0F, 5.0F, 0.0F},
                             {4.0F, 0.0F, 1.0F}, {777.0F, 777.0F, 777.0F}};
static struct ribbon_strand strands[3] = {
    {1, 5, path}, {0, 5, NULL}, {0, 5, path}};
static struct ribbon_node nodes[2];
static struct ribbon ribbon = {2, 3, strands, nodes, 0.0F};

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, 0);
    CHECK_INT(level, 4);
    CHECK(made < TASKS);
    memset(&tasks[made], 0, sizeof tasks[0]);
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *task)
{
    kills++;
}

void *heap_calloc(int count, int size)
{
    CHECK_INT(count * size, sizeof beads[0]);
    if (full) {
        return NULL;
    }
    memset(&beads[made - 1], 0, sizeof beads[0]);
    return &beads[made - 1];
}

void *heap_alloc(int size)
{
    CHECK_INT(size, 2 * sizeof(NJS_MATRIX));
    return matrices;
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, matrices);
    frees++;
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    njUnitMatrix(out);
    njTranslate(out, (Float)node * 10.0F, 0.0F, 0.0F);
    return TRUE;
}

static int draws, source_now, destination_now;
static NJS_POINT3 drawn_at;
static NJS_ARGB *color_now;

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

void njSetConstantMaterial(NJS_ARGB *color)
{
    color_now = color;
}

void njControl3D(Uint32 flag)
{
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(sprite, &ribbon_sprite);
    CHECK_INT(n, 0);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_PTR(color_now, &ribbon_color);
    njCalcPoint(NULL, &zero, &drawn_at);
    draws++;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static void setup(void)
{
    int i;

    memset(&owner, 0, sizeof owner);
    made = kills = frees = draws = random_count = random_next = 0;
    full = FALSE;
    frame_step = 0;
    ribbon.scale = 0.0F;
    ribbon_sprite.ang = 5;
    memset(ribbon_hidden, 1, 64);
    for (i = 0; i < 16; i++) {
        ribbon_sizes[i] = 1.0F + (Float)i;
    }
    for (i = 0; i < 4; i++) {
        njUnitMatrix(&matrices[i]);
    }
    memset(nodes, 0, sizeof nodes);
    njInitMatrix(stack, 8, 0);
    ribbon_init(NULL, &owner, &ribbon);
    ribbon_spawn_ang = ribbon_update_ang = 0x4000 - 182;
}

TEST(a_ribbons_start)
{
    int i;

    setup();
    CHECK_FLOAT(ribbon_scale, 1.0F);
    CHECK_FLOAT(ribbon_rate, 6.0F);
    CHECK_FLOAT(ribbon_extra_rate, 0.0F);
    CHECK_PTR(ribbon_sprite.tlist, &chaos_effect_texlist);
    CHECK_PTR(ribbon_sprite.tanim, ribbon_texanim);
    CHECK_INT(ribbon_sprite.ang, 0);
    for (i = 0; i < 64; i++) {
        CHECK_INT(ribbon_hidden[i], 0);
    }
    ribbon.scale = 2.5F;
    ribbon_set_extra_rate(4.0F);
    CHECK_FLOAT(ribbon_extra_rate, 4.0F);
    ribbon_init(NULL, &owner, &ribbon);
    CHECK_FLOAT(ribbon_scale, 2.5F);
    CHECK_FLOAT(ribbon_extra_rate, 0.0F);
    ribbon_free();
    CHECK_INT(frees, 1);
}

/* a call draws the count twice: once for its sign, and once for itself.
 * then each bead draws its strand */
static void spawns(void (*spawn)(void), Angle *ang)
{
    setup();
    random_count = 5;
    randoms[0] = 0;
    randoms[1] = HALF; /* 3 of 6 */
    randoms[2] = RAND_MAX;
    randoms[3] = HALF; /* the strand with no path */
    randoms[4] = 0;
    spawn();
    CHECK_INT(*ang, 0x4000);
    CHECK_INT(made, 3);
    CHECK_INT(kills, 1);
    CHECK_INT(beads[0].strand, 2);
    CHECK_PTR(beads[0].path, path);
    CHECK_INT(beads[2].strand, 0);
    CHECK_PTR(tasks[2].step, ribbon_bead_step);
    /* the extra rate, and no room */
    setup();
    ribbon_set_extra_rate(4.0F);
    random_count = 1;
    randoms[0] = HALF;
    full = TRUE;
    spawn();
    CHECK_INT(made, 5);
    CHECK_INT(kills, 5);
    /* where the sine is below 0, the count is as many */
    setup();
    *ang = 0xc000 - 182;
    random_count = 1;
    randoms[0] = RAND_MAX;
    spawn();
    CHECK_INT(made, 5);
    /* half the sine, half as many */
    setup();
    *ang = 0x1555 - 182;
    random_count = 1;
    randoms[0] = RAND_MAX;
    spawn();
    CHECK_INT(made, 2);
    setup();
    *ang = -182;
    spawn();
    CHECK_INT(made, 0);
}

TEST(beads_start)
{
    spawns(ribbon_spawn, &ribbon_spawn_ang);
    spawns(ribbon_update, &ribbon_update_ang);
}

static void places(void (*place)(void))
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F}, at;
    NJS_VECTOR tip = {1.0F, 2.0F, 3.0F}, turned;

    setup();
    nodes[0].node = 3;
    nodes[0].pos.y = 5.0F;
    nodes[0].ang.x = 0x4000;
    nodes[0].ang.y = 0x4000;
    nodes[0].ang.z = 0x4000;
    nodes[1].node = 1;
    nodes[1].pos.z = 7.0F;
    njTranslate(NULL, 100.0F, 0.0F, 0.0F);
    place();
    njCalcPoint(&matrices[0], &zero, &at);
    check_point(&at, 130.0F, 5.0F, 0.0F);
    njCalcVector(&matrices[0], &tip, &turned);
    /* z first: -2 1 3, then y: 3 1 2, then x: 3 -2 1 */
    check_point(&turned, 3.0F, -2.0F, 1.0F);
    njCalcPoint(&matrices[1], &zero, &at);
    check_point(&at, 110.0F, 0.0F, 7.0F);
    njCalcVector(&matrices[1], &tip, &turned);
    check_point(&turned, 1.0F, 2.0F, 3.0F);
    CHECK_INT(_stack_size_, 1);
}

TEST(the_nodes_place)
{
    places(ribbon_place_nodes);
    places(ribbon_update);
}

static struct ribbon_bead *bead_setup(void)
{
    setup();
    tasks[0].extra = &beads[0];
    memset(&beads[0], 0, sizeof beads[0]);
    beads[0].path = path;
    return &beads[0];
}

TEST(a_beads_start)
{
    struct ribbon_bead *bead = bead_setup();

    ribbon_scale = 2.0F;
    random_count = 1;
    randoms[0] = HALF;
    ribbon_bead_step(&tasks[0]);
    CHECK_INT(bead->mode, BEAD_GROW);
    /* from its first point to its last, x and y grow by 4 in all */
    CHECK_NEAR(bead->speed, 2.0F * 0.17F / 4.0F, 0.0001F);
    CHECK_NEAR(bead->along, -0.425F + bead->speed, 0.0001F);
    CHECK_FLOAT(bead->end, 3.25F);
    CHECK_INT(bead->timer, 14);
    CHECK_INT(bead->spin, (int)(0.6F * 65536.0F / 12.0F));
    CHECK_NEAR(bead->sway, 0.1F, 0.0001F);
    CHECK_FLOAT(bead->size, 9.0F);
    CHECK_NEAR(bead->swell, 0.16F, 0.0001F);
}

/* its speed goes by how far the last point lies from the first */
TEST(a_beads_speed_on_another_strand)
{
    static NJS_POINT3 other[7] = {{1.0F, 3.0F, 0.0F},
                                  {0.0F, 0.0F, 0.0F},
                                  {0.0F, 0.0F, 0.0F},
                                  {0.0F, 0.0F, 0.0F},
                                  {10.0F, 20.0F, 5.0F},
                                  {777.0F, 777.0F, 777.0F},
                                  {50.0F, 60.0F, 70.0F}};
    struct ribbon_bead *bead = bead_setup();

    bead->path = other;
    random_count = 1;
    randoms[0] = HALF;
    ribbon_bead_step(&tasks[0]);
    CHECK_NEAR(bead->speed, 0.17F / 26.0F, 0.00001F);
}

TEST(a_beads_run)
{
    struct ribbon_bead *bead = bead_setup();
    int i;

    ribbon_bead_step(&tasks[0]);
    bead->speed = 0.25F;
    for (i = 0; i < 14; i++) {
        CHECK_INT(bead->mode, BEAD_GROW);
        ribbon_bead_step(&tasks[0]);
        CHECK_INT(bead->ang, 0);
    }
    CHECK_INT(bead->mode, BEAD_RUN);
    CHECK_NEAR(bead->swell, 1.0F, 0.001F);
    bead->along = 2.75F;
    ribbon_bead_step(&tasks[0]);
    CHECK_INT(bead->mode, BEAD_RUN);
    CHECK_FLOAT(bead->swell, 0.85F);
    CHECK_INT(bead->ang, bead->spin);
    ribbon_bead_step(&tasks[0]);
    CHECK_INT(bead->mode, BEAD_FADE);
    CHECK_FLOAT(bead->along, 3.25F);
    for (i = 1; i <= 7; i++) {
        ribbon_bead_step(&tasks[0]);
        CHECK_NEAR(bead->swell, 0.85F - (0.1125F * (Float)i), 0.001F);
    }
    CHECK_FLOAT(bead->along, 3.25F);
    CHECK_INT(draws, 1 + 14 + 2 + 7);
    CHECK_INT(kills, 0);
    ribbon_bead_step(&tasks[0]);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 24);
}

TEST(a_beads_place_on_its_strand)
{
    struct ribbon_bead *bead = bead_setup();

    njTranslate(&matrices[1], 50.0F, 0.0F, 0.0F);
    bead->mode = 9; /* only draws */
    bead->swell = 0.5F;
    bead->size = 4.0F;
    ribbon_scale = 2.0F;
    bead->along = 1.0F; /* on a point: half of it and half the next */
    ribbon_bead_step(&tasks[0]);
    check_point(&drawn_at, 51.5F, 1.0F, 1.5F);
    CHECK_NEAR(ribbon_sprite.sx, 4.0F, 0.001F);
    CHECK_NEAR(ribbon_sprite.sy, 8.0F * 0.8F, 0.001F);
    bead->along = 1.25F;
    ribbon_bead_step(&tasks[0]);
    check_point(&drawn_at,
                50.0F + (0.28125F * 1.0F) + (0.6875F * 2.0F) +
                    (0.03125F * 3.0F),
                (0.28125F * 2.0F) + (0.03125F * 5.0F), 0.6875F * 3.0F);
    bead->along = 1.5F; /* rounds to 2, half short */
    ribbon_bead_step(&tasks[0]);
    check_point(&drawn_at,
                50.0F + (1.125F * 2.0F) - (0.25F * 3.0F) + (0.125F * 4.0F),
                -0.25F * 5.0F, (1.125F * 3.0F) + 0.125F);
    bead->along = 3.0F; /* past the last point it takes the last */
    ribbon_bead_step(&tasks[0]);
    check_point(&drawn_at, 53.5F, 2.5F, 0.5F);
    bead->along = 3.25F;
    ribbon_bead_step(&tasks[0]);
    check_point(&drawn_at, 50.0F + (0.28125F * 3.0F) + (0.71875F * 4.0F),
                0.28125F * 5.0F, 0.71875F);
    /* its sway */
    bead->along = 0.0F;
    bead->sway = 6.0F;
    ribbon_bead_step(&tasks[0]);
    check_point(&drawn_at, 50.5F, 1.0F, 3.0F);
    bead->ang = 0x4000;
    ribbon_bead_step(&tasks[0]);
    check_point(&drawn_at, 53.5F, 1.0F, 0.0F);
    CHECK_NEAR(ribbon_sprite.sx, 8.0F * 0.8F, 0.001F);
    CHECK_NEAR(ribbon_sprite.sy, 4.0F, 0.001F);
    CHECK_INT(_stack_size_, 1);
}

TEST(when_a_bead_draws)
{
    struct ribbon_bead *bead = bead_setup();

    bead->mode = 9;
    frame_step = 1;
    ribbon_bead_step(&tasks[0]);
    frame_step = 0;
    owner.flags = CHAOS_NO_BEADS;
    ribbon_bead_step(&tasks[0]);
    owner.flags = ~CHAOS_NO_BEADS;
    ribbon_hidden[1] = 1;
    ribbon_bead_step(&tasks[0]);
    CHECK_INT(draws, 0);
    ribbon_hidden[1] = 0;
    ribbon_hidden[0] = 1;
    ribbon_bead_step(&tasks[0]);
    CHECK_INT(draws, 1);
}
