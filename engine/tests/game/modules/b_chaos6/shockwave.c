/* modules/b_chaos6/shockwave.c: the ring that spreads over the deck, and
 * the ball on its edge */
#include "check.h"

#include <ninja.h>

#include "b_chaos6/shockwave.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define SPREAD (399.0F / 71.0F)

static NJS_MATRIX stack[16];
static struct task_work hero, body;
static int draws, plays;
static NJS_POINT3 at, side[SHOCK_COPIES], top;

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    (void)id;
    CHECK_INT(se, 390);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 127);
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, 752.0F);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    CHECK_INT(updates, 2);
    plays++;
    return 0;
}

void draw_tree(NJS_OBJECT *object)
{
    int copy = draws % SHOCK_COPIES;

    CHECK_PTR(object, &shock_object);
    at = placed(0.0F, 0.0F, 0.0F);
    side[copy] = placed(5.0F, 0.0F, 0.0F);
    top = placed(0.0F, 1.0F, 0.0F);
    draws++;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&body, 0, sizeof body);
    body.pos.x = 100.0F;
    body.pos.y = 5.0F;
    body.pos.z = 200.0F;
    player_work[0] = &hero;
    frame_step = 0;
    draws = plays = 0;
    chaos6_shockwave_create(&body);
}

TEST(it_starts_behind_him)
{
    begin();
    CHECK_AT(CHILD(0)->pos, 85.0F, 752.0F, 200.0F);
    CHECK_FLOAT(children[0].collision.radius, 1000.0F);
    CHECK_INT(children[0].collision.kind, COLLISION_ITEM);
    body.ang.y = 0x4000;
    chaos6_shockwave_create(&body);
    CHECK_AT(CHILD(1)->pos, 100.0F, 752.0F, 185.0F);
    no_tasks = TRUE;
    chaos6_shockwave_create(&body);
    CHECK_INT(made, 2);
}

TEST(its_ball_keeps_to_the_edge_toward_the_player)
{
    int i;

    begin();
    hero.pos.x = 85.0F + 30.0F;
    hero.pos.y = 900.0F; /* his height doesn't count */
    hero.pos.z = 200.0F + 40.0F;
    for (i = 1; i <= 70; i++) {
        Float radius = 1.0F + (SPREAD * (Float)i);

        STEP_CHILD(0);
        CHECK_AT(children[0].shapes[0].center, 85.0F + (0.6F * radius), 752.0F,
                 200.0F + (0.8F * radius));
        CHECK_INT(registered, i);
        CHECK_INT(plays, i);
        CHECK_INT(draws, 12 * i);
    }
    CHECK_NEAR(children[0].shapes[0].radius, SPREAD, 1e-4F);
    CHECK_INT(killed, 0);
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
    CHECK_INT(registered, 70);
}

TEST(twelve_bands_make_the_ring)
{
    int i;
    Float radius;

    begin();
    hero.pos.x = 1.0F;
    STEP_CHILD(0);
    radius = 1.0F + SPREAD;
    CHECK_AT(at, 85.0F, 752.0F, 200.0F);
    CHECK_AT(top, 85.0F, 752.0F + SPREAD, 200.0F);
    for (i = 0; i < SHOCK_COPIES; i++) {
        CHECK_NEAR(side[i].x, 85.0F + (radius * njCos(i * 0x1555)), 1e-2F);
        CHECK_NEAR(side[i].z, 200.0F - (radius * njSin(i * 0x1555)), 1e-2F);
    }
    CHECK_NEAR(shock_model.r, radius, 1e-4F);
    frame_step = 1;
    STEP_CHILD(0);
    CHECK_INT(draws, 12);
}

TEST(it_flashes_every_two_steps)
{
    int i;

    begin();
    hero.pos.x = 1.0F;
    for (i = 1; i <= 12; i++) {
        STEP_CHILD(0);
        CHECK_INT((int)shock_materials[0].attr_texId, 18 + ((i >> 1) & 1));
        CHECK_PTR(quad.col, &quad_colors[((i >> 1) & 1) * 4]);
    }
}
