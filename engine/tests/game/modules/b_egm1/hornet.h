/* the Egg Hornet's fight for the tests of modules/b_egm1: his task and
 * record, player 0, and the module's own helpers as they are. include it
 * after the game's file */
#ifndef TESTS_GAME_B_EGM1_HORNET_H
#define TESTS_GAME_B_EGM1_HORNET_H

#include "b_egm1/barrier.h"
#include "b_egm1/debris.h"
#include "b_egm1/egg_hornet.h"
#include "b_egm1/flight.h"
#include "b_egm1/ground.h"
#include "b_egm1/jets.h"
#include "b_egm1/shapes.h"
#include "b_egm1/shots.h"
#include "b_egm1/util.h"
#include "b_egm1/wreck.h"

/* the helpers curves and turns go by do their own work */
#include "b_egm1/util.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

static struct egg_hornet hornet;
static struct player hero_state;
static NJS_MATRIX stack[16];

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_state;
}

/* he hangs at his start in state of the fight, and player 0 stands below,
 * 100 off along z */
static void hornet_begin(int state)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hornet, 0, sizeof hornet);
    memset(&hero_state, 0, sizeof hero_state);
    boss.extra = &hornet;
    boss_body.mode = EGG_HORNET_FIGHT;
    boss_body.pos.x = 832.0F;
    boss_body.pos.y = 185.0F;
    boss_body.pos.z = 1000.0F;
    hero.pos = boss_body.pos;
    hero.pos.y = 100.0F;
    hero.pos.z = 1100.0F;
    hornet.state = state;
    hornet.volley_limit = 1;
    hornet.health = 3;
}

/* where the current matrix puts a point */
__attribute__((unused)) static NJS_POINT3 placed(Float x, Float y, Float z)
{
    NJS_POINT3 from, to;

    from.x = x;
    from.y = y;
    from.z = z;
    njCalcPoint(NULL, &from, &to);
    return to;
}

#define CHECK_AT(p, px, py, pz)                                                \
    do {                                                                       \
        CHECK_NEAR((p).x, px, 2e-2F);                                          \
        CHECK_NEAR((p).y, py, 2e-2F);                                          \
        CHECK_NEAR((p).z, pz, 2e-2F);                                          \
    } while (0)

#endif
