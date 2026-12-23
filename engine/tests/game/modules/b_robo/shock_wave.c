/* modules/b_robo/shock_wave.c: the ring ZERO's landing sends along the deck,
 * and the sphere on its edge that hurts player 0 */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_robo/shock_wave.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"

#include "modules/b_chaos0/children.h"

#define WAVE CHILD(0)

static union {
    void *pointer;
    Uint8 bytes[0x2000];
} models;
Uint8 *erobo_models = models.bytes;
NJS_TEXLIST *erobo_textures;
static NJS_MODEL ring_model;
static NJS_MATERIAL ring_paint;
static NJS_MATRIX stack[16];
static int rings;
static NJS_POINT3 ring_at, ring_edge, ring_top;

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    (void)list;
    return 0;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 middle = {0.0F, 0.0F, 0.0F}, x = {5.0F, 0.0F, 0.0F};
    NJS_POINT3 y = {0.0F, 1.0F, 0.0F};

    CHECK_PTR(object, models.bytes + RING_OBJECT);
    njCalcPoint(NULL, &middle, &ring_at);
    njCalcPoint(NULL, &x, &ring_edge);
    njCalcPoint(NULL, &y, &ring_top);
    rings++;
}

static void begin(int heading)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    ring_model.mats = &ring_paint;
    ((NJS_OBJECT *)(models.bytes + RING_OBJECT))->model = &ring_model;
    rings = 0;
    frame_step = 0;
    boss_body.pos.x = 100.0F;
    boss_body.pos.y = 900.0F;
    boss_body.pos.z = -300.0F;
    boss_body.ang.y = heading;
    hero.pos = boss_body.pos;
    hero.pos.x = 300.0F;
    erobo_shock_wave_create(&boss_body);
}

TEST(it_starts_ahead_of_him_on_the_deck)
{
    begin(0);
    CHECK_FLOAT(WAVE->pos.x, 85.0F);
    CHECK_FLOAT(WAVE->pos.y, 752.0F);
    CHECK_FLOAT(WAVE->pos.z, -300.0F);
    CHECK_FLOAT(WAVE->scl.x, 1.0F);
    CHECK_FLOAT(children[0].collision.radius, 1000.0F);
    CHECK_PTR(children[0].task.draw, shock_wave_draw);
    begin(0x4000);
    CHECK_NEAR(WAVE->pos.x, 100.0F, 1e-3F);
    CHECK_NEAR(WAVE->pos.z, -315.0F, 1e-3F);
    no_tasks = TRUE;
    erobo_shock_wave_create(&boss_body);
    CHECK_INT(made, 1);
}

TEST(it_grows_for_thirty_four_steps)
{
    int i;

    begin(0);
    for (i = 1; i <= 34; i++) {
        STEP_CHILD(0);
        CHECK_NEAR(WAVE->scl.x, 1.0F + ((Float)i * GROWTH), 1e-3F);
        CHECK_INT(WAVE->ang.y, i * 0x800);
        CHECK_INT(registered, i);
    }
    CHECK_INT(killed, 0);
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
    CHECK_INT(registered, 34);
    CHECK_INT(rings, 34);
}

TEST(its_sphere_keeps_to_the_edge_nearest_player_0)
{
    NJS_POINT3 *center;

    begin(0);
    center = &children[0].shapes[0].center;
    STEP_CHILD(0);
    CHECK_NEAR(center->x, 85.0F + 3.8286F, 1e-3F);
    CHECK_FLOAT(center->y, 752.0F); /* however high they are */
    CHECK_NEAR(center->z, -300.0F, 1e-3F);
    hero.pos.x = 85.0F + 30.0F;
    hero.pos.z = -300.0F - 40.0F;
    STEP_CHILD(0);
    CHECK_NEAR(center->x, 85.0F + (0.6F * 6.6571F), 1e-2F);
    CHECK_NEAR(center->z, -300.0F - (0.8F * 6.6571F), 1e-2F);
}

TEST(its_ring_changes_texture_every_two_steps)
{
    static const int textures[] = {34, 35, 35, 34, 34, 35, 35};
    int i;

    begin(0);
    for (i = 0; i < 7; i++) {
        STEP_CHILD(0);
        CHECK_INT((int)ring_paint.attr_texId, textures[i]);
    }
    CHECK_FLOAT(ring_at.x, 85.0F);
    CHECK_NEAR(njDistanceP2P(&ring_at, &ring_edge), WAVE->scl.x, 1e-3F);
    CHECK_NEAR(ring_top.y, 753.0F, 1e-3F);
    CHECK(ring_edge.z < -300.0F); /* turned */
    frame_step = 1;
    STEP_CHILD(0);
    CHECK_INT(rings, 7);
}
