/* modules/b_egm1/jets.c: the Egg Hornet's jets: how they grow, stretch and
 * go out, their textures, and where each flame and glow is drawn */
#include "check.h"

#include <ninja.h>
#include <stdlib.h>
#include <string.h>

#include "b_egm1/jets.c"

#define CHILD_FLAGS 0
#include "modules/b_egm1/hornet.h"

#define JETS (&children[0].record)
#define POINTS 3

static NJS_MODEL flame_models[FLAMES], long_models[FLAMES];
static NJS_MATERIAL paints[FLAMES];
static NJS_POINT3 flame_points[FLAMES][POINTS], long_shapes[FLAMES][POINTS];
static int allocated, given_back, trees, glows;
static NJS_OBJECT *drawn[8];
static NJS_POINT3 drawn_at[8], glow_at[4];
static Float drawn_size;
static int glow_frames[4];

/* ---- the fakes ---------------------------------------------------------- */

void *heap_alloc(int size)
{
    CHECK_INT(size, POINTS * (int)sizeof(NJS_POINT3));
    allocated++;
    return malloc((size_t)size);
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    given_back++;
    free(mem);
}

void egg_hornet_place(struct task *task)
{
    CHECK_PTR(task, &boss);
    njTranslateV(NULL, &boss_body.pos);
}

/* his node 0 lies 1 along x from where he is */
Bool egg_hornet_node_matrix(struct task *task, Uint16 node, NJS_MATRIX *matrix)
{
    CHECK_PTR(task, &boss);
    CHECK_INT(node, 0);
    njGetMatrix(matrix);
    (*matrix)[12] += 1.0F;
    return TRUE;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK(list == &egm1jet_texlist || list == &egm1jetb_texlist);
    return 0;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 up;

    drawn[trees % 8] = object;
    drawn_at[trees % 8] = placed(0.0F, 0.0F, 0.0F);
    up = placed(0.0F, 1.0F, 0.0F);
    drawn_size = up.y - drawn_at[trees % 8].y;
    trees++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &glow_sprite);
    CHECK_INT((int)attr, NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    CHECK_FLOAT(sp->sx, 0.3F);
    glow_frames[glows % 4] = n;
    glow_at[glows++ % 4] = placed(0.0F, 0.0F, 0.0F);
}

/* ---- the setting -------------------------------------------------------- */

static void begin(int mode)
{
    static struct task *owner[1];
    int i, j;

    hornet_begin(FLIGHT_START);
    allocated = given_back = trees = glows = 0;
    for (i = 0; i < FLAMES; i++) {
        flame_objects[i]->model = &flame_models[i];
        long_objects[i]->model = &long_models[i];
        flame_models[i].points = flame_points[i];
        long_models[i].points = long_shapes[i];
        flame_models[i].nbPoint = long_models[i].nbPoint = POINTS;
        flame_models[i].mats = &paints[i];
        for (j = 0; j < POINTS; j++) {
            flame_points[i][j].x = (Float)i;
            flame_points[i][j].y = (Float)j;
            flame_points[i][j].z = 0.0F;
            long_shapes[i][j].x = (Float)i + 10.0F;
            long_shapes[i][j].y = (Float)j + 20.0F;
            long_shapes[i][j].z = -40.0F;
        }
    }
    owner[0] = &boss;
    egg_hornet_jets_create(owner);
    egg_hornet_jets_set_mode(mode);
}

static struct jets *jets(void)
{
    return children[0].task.extra;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- their modes -------------------------------------------------------- */

TEST(they_start_at_full_size_and_hold)
{
    begin(JETS_HOLD);
    CHECK_FLOAT(jets()->scale, 1.0F);
    CHECK_FLOAT(jets()->stretch, 0.0F);
    CHECK_INT(allocated, 2 * FLAMES);
    step(50);
    CHECK_FLOAT(jets()->scale, 1.0F);
    CHECK_FLOAT(jets()->stretch, 0.0F);
    CHECK_INT((int)egg_hornet_jets_done_steps(), 0);
}

TEST(a_boost_stretches_them)
{
    begin(JETS_BOOST);
    step(1);
    CHECK_NEAR(jets()->stretch, 0.05F, 1e-5F);
    step(9);
    CHECK_NEAR(jets()->stretch, 0.5F, 1e-5F);
    CHECK_INT((int)egg_hornet_jets_done_steps(), 0);
    step(40);
    CHECK_NEAR(jets()->stretch, 1.0F, 0.051F);
    CHECK_NEAR((int)egg_hornet_jets_done_steps(), 30, 1.0F);
    egg_hornet_jets_set_mode(JETS_ON);
    CHECK_INT((int)egg_hornet_jets_done_steps(), 0);
    step(10);
    CHECK_NEAR(jets()->stretch, 0.5F, 0.051F);
    step(20);
    CHECK_FLOAT(jets()->stretch, 0.0F);
    CHECK_FLOAT(jets()->scale, 1.0F);
    CHECK_NEAR((int)egg_hornet_jets_done_steps(), 10, 1.0F);
}

TEST(a_boost_from_nothing_grows_them_first)
{
    begin(JETS_BOOST);
    jets()->scale = 0.5F;
    step(5);
    CHECK_NEAR(jets()->scale, 0.75F, 1e-5F);
    CHECK_FLOAT(jets()->stretch, 0.0F);
    step(8);
    CHECK_FLOAT(jets()->scale, 1.0F);
    CHECK(jets()->stretch > 0.0F);
}

TEST(turned_on_small_they_grow_unstretched)
{
    begin(JETS_ON);
    jets()->scale = 0.5F;
    jets()->stretch = 0.5F;
    step(1);
    CHECK_NEAR(jets()->scale, 0.55F, 1e-5F);
    CHECK_FLOAT(jets()->stretch, 0.0F);
    step(12);
    CHECK_FLOAT(jets()->scale, 1.0F);
    CHECK((int)egg_hornet_jets_done_steps() > 0);
}

TEST(turned_off_they_shorten_then_shrink)
{
    begin(JETS_OFF);
    jets()->stretch = 0.5F;
    step(5);
    CHECK_NEAR(jets()->stretch, 0.25F, 1e-5F);
    CHECK_FLOAT(jets()->scale, 1.0F);
    step(12);
    CHECK_FLOAT(jets()->stretch, 0.0F);
    CHECK(jets()->scale < 1.0F);
    step(30);
    CHECK_FLOAT(jets()->scale, 0.0F);
    CHECK((int)egg_hornet_jets_done_steps() > 5);
    trees = glows = 0;
    step(1);
    CHECK_INT(trees, 0);
    CHECK_INT(glows, 0);
}

/* ---- their shapes and textures ------------------------------------------ */

TEST(only_each_flames_first_point_stretches)
{
    int i;

    begin(JETS_HOLD);
    jets()->stretch = 0.25F;
    step(1);
    for (i = 0; i < FLAMES; i++) {
        CHECK_AT(flame_points[i][0], (Float)i + 2.5F, 5.0F, -10.0F);
        CHECK_AT(flame_points[i][1], (Float)i, 1.0F, 0.0F); /* a known bug */
        CHECK_AT(flame_points[i][2], (Float)i, 2.0F, 0.0F);
    }
    children[0].task.destructor(&children[0].task);
    CHECK_INT(given_back, 2 * FLAMES);
    for (i = 0; i < FLAMES; i++) {
        CHECK_AT(flame_points[i][0], (Float)i, 0.0F, 0.0F);
        CHECK_AT(flame_points[i][2], (Float)i, 2.0F, 0.0F);
    }
}

TEST(their_textures_turn_by_their_intervals)
{
    int i;

    begin(JETS_HOLD);
    for (i = 0; i < FLAMES; i++) {
        jets()->texture_timer[i] = 0;
        jets()->texture_interval[i] = i;
        jets()->texture[i] = 0;
        paints[i].attr_texId = 0xa0000077;
    }
    for (i = 0; i < GLOWS; i++) {
        jets()->glow_timer[i] = 0;
        jets()->glow_interval[i] = i + 2;
        jets()->glow_frame[i] = 0;
    }
    step(4);
    for (i = 0; i < FLAMES; i++) {
        static const int shown[] = {1, 1, 2, 1, 1};

        CHECK_INT((int)jets()->texture[i], shown[i]);
        CHECK_INT((int)(paints[i].attr_texId & 0x1fffffff), shown[i]);
        CHECK_INT((int)(paints[i].attr_texId >> 29), 5);
    }
    CHECK_INT(jets()->glow_frame[0], 2);
    CHECK_INT(jets()->glow_frame[1], 1);
    CHECK_INT(jets()->glow_frame[2], 1);
    step(2);
    CHECK_INT(jets()->glow_frame[0], 0);
    CHECK_INT(jets()->glow_frame[1], 2);
}

/* ---- their drawing ------------------------------------------------------ */

TEST(five_flames_and_three_glows_are_drawn)
{
    int i;

    begin(JETS_HOLD);
    jets()->scale = 0.5F;
    jets()->glow_frame[0] = 5;
    jets()->glow_frame[1] = 6;
    jets()->glow_frame[2] = 7;
    children[0].task.draw(&children[0].task);
    CHECK_INT(trees, 5);
    CHECK_NEAR(drawn_size, 0.5F, 1e-4F);
    for (i = 0; i < 3; i++) {
        CHECK_AT(drawn_at[i], 833.0F, 194.0F, 956.0F);
    }
    CHECK_PTR(drawn[0], &jet_ring_object);
    CHECK_PTR(drawn[1], &jet_cone_object);
    CHECK_PTR(drawn[2], &jet_core_object);
    CHECK_PTR(drawn[3], &jet_plus_x_object);
    CHECK_AT(drawn_at[3], 847.0F, 187.0F, 971.0F);
    CHECK_PTR(drawn[4], &jet_minus_x_object);
    CHECK_AT(drawn_at[4], 819.0F, 187.0F, 971.0F);
    CHECK_INT(glows, 3);
    CHECK_AT(glow_at[0], 833.0F, 194.0F, 956.0F);
    CHECK_AT(glow_at[1], 847.0F, 187.0F, 971.0F);
    CHECK_AT(glow_at[2], 819.0F, 187.0F, 971.0F);
    CHECK_INT(glow_frames[0], 5);
    CHECK_INT(glow_frames[1], 6);
    CHECK_INT(glow_frames[2], 7);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
}

TEST(small_flames_have_no_glow)
{
    begin(JETS_HOLD);
    jets()->scale = 0.3F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(trees, 5);
    CHECK_INT(glows, 0);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
}

TEST(they_need_a_task_and_a_boss)
{
    struct task *owner[1] = {&boss};

    begin(JETS_BOOST);
    jets()->hornet = NULL;
    step(3);
    CHECK_FLOAT(jets()->stretch, 0.0F);
    CHECK_INT(trees, 0);
    egg_hornet_jets_kill();
    CHECK_INT(killed, 1);
    no_tasks = TRUE;
    egg_hornet_jets_create(owner);
    CHECK_INT(made, 1);
}
