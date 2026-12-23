/* modules/b_egm1/wreck.c: the Egg Hornet's wreck: his smoke, his shudders,
 * the burst, its trails, and the bob after it */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_egm1/wreck.c"

#define CHILD_FLAGS 0
#include "modules/b_egm1/hornet.h"

static NJS_POINT3 bomb_at, dust_at;
static Float bomb_scale, dust_scale;
static int bombs, dusts, bursts;
static struct debris_config burst;

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    bomb_at = *pos;
    bomb_scale = scale;
    bombs++;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(speed->x, 0.0F);
    CHECK_FLOAT(speed->y, 0.0F);
    CHECK_FLOAT(speed->z, 0.0F);
    dust_at = *pos;
    dust_scale = scale;
    dusts++;
}

void egg_hornet_debris_create(struct debris_config *config)
{
    burst = *config;
    bursts++;
}

/* he smokes, as child 0 */
static void begin(int state)
{
    hornet_begin(state);
    bombs = dusts = bursts = 0;
    wreck_smoke_create(&boss_body.pos);
}

static void step(int count)
{
    while (count-- > 0) {
        wreck_step(&boss, &boss_body);
    }
}

/* ---- the smoke ---------------------------------------------------------- */

TEST(smoke_puffs_every_third_step_about_him)
{
    int i;

    begin(WRECK_START);
    for (i = 1; i <= 12; i++) {
        STEP_CHILD(0);
        CHECK_INT(bombs, i / 3);
    }
    CHECK_AT(bomb_at, 832.0F, 185.0F, 1000.0F);
    CHECK_FLOAT(bomb_scale, 1.0F);
    boss_body.pos.x = 0.0F; /* it follows him */
    roll_all(0.0F);
    for (i = 0; i < 3; i++) {
        STEP_CHILD(0);
    }
    CHECK_AT(bomb_at, -19.0F, 166.0F, 981.0F);
    roll_all(0.75F);
    for (i = 0; i < 3; i++) {
        STEP_CHILD(0);
    }
    CHECK_AT(bomb_at, 9.5F, 194.5F, 1009.5F);
    wreck_smoke_set_mode(SMOKE_OFF);
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
    CHECK_INT(bombs, 6);
    no_tasks = TRUE;
    wreck_smoke_create(&boss_body.pos);
    CHECK_INT(made, 1);
}

/* ---- the shudders ------------------------------------------------------- */

TEST(he_shudders_twice_then_bursts)
{
    begin(WRECK_BOB);
    wreck_reset(&boss);
    CHECK_INT(hornet.state, WRECK_START);
    step(1);
    CHECK_INT(hornet.motion.wanted, ACTION_SHUDDER);
    CHECK_INT(hornet.count, 2);
    CHECK_INT(hornet.state, WRECK_SHUDDER);
    hornet.motion.current = ACTION_SHUDDER;
    step(40);
    CHECK_INT(hornet.count, 2);
    hornet.motion.current = hornet.motion.wanted = ACTION_IDLE;
    step(1);
    CHECK_INT(hornet.motion.wanted, ACTION_SHUDDER);
    CHECK_INT(hornet.count, 1);
    hornet.motion.current = ACTION_SHUDDER;
    step(40);
    hornet.motion.current = hornet.motion.wanted = ACTION_IDLE;
    step(1);
    CHECK_INT(hornet.motion.wanted, ACTION_IDLE);
    CHECK_INT(hornet.state, WRECK_BURST);
    CHECK_INT(bursts, 0);
}

TEST(a_shudder_too_long_bursts_him_anyway)
{
    begin(WRECK_START);
    hornet.motion.current = ACTION_CLIMB;
    step(700);
    CHECK_INT(hornet.state, WRECK_SHUDDER); /* player 0 is in the air */
    hero_state.last_flags = PLAYER_ON_GROUND;
    step(1);
    CHECK_INT(hornet.state, WRECK_DELAY);
    CHECK_INT(hornet.timer, 180);
    step(179);
    CHECK_INT(hornet.state, WRECK_DELAY);
    step(1);
    CHECK_INT(hornet.state, WRECK_BURST);
    begin(WRECK_START);
    hornet.motion.current = ACTION_CLIMB;
    hero_state.last_flags = PLAYER_ON_GROUND;
    step(599);
    CHECK_INT(hornet.state, WRECK_SHUDDER);
    step(1);
    CHECK_INT(hornet.state, WRECK_DELAY);
}

/* ---- the burst ---------------------------------------------------------- */

TEST(he_bursts_and_what_is_left_bobs)
{
    begin(WRECK_BURST);
    hornet.bob = 0x1234;
    step(1);
    CHECK_LOG("sound 1d0;");
    CHECK_INT(bursts, 1);
    CHECK_PTR(burst.pos, &boss_body.pos);
    CHECK_PTR(burst.ang, &boss_body.ang);
    CHECK_PTR(burst.object, &egg_hornet_object);
    CHECK_PTR(burst.texlist, &egg_hornet_texlist);
    CHECK_INT(burst.spin, NJM_DEG_ANG(8));
    CHECK_FLOAT(burst.speed, 1.0F);
    CHECK_INT(burst.delay, 12);
    CHECK_INT(hornet.burst, TRUE);
    CHECK_FLOAT(hornet.hover_y, 185.0F);
    CHECK_INT(hornet.state, WRECK_BOB);
    CHECK_INT(hornet.count, 1);
    CHECK_INT(hornet.bob, 546);
    CHECK_NEAR(boss_body.pos.y, 185.0F - 0.523F, 0.01F);
    STEP_CHILD(0); /* the smoke ends */
    CHECK_INT(killed, 1);
    step(29);
    CHECK_NEAR(boss_body.pos.y, 175.0F, 0.01F);
    step(60);
    CHECK_NEAR(boss_body.pos.y, 195.0F, 0.01F);
    step(90);
    CHECK_INT(hornet.state, WRECK_BOB);
    step(1);
    CHECK_INT(hornet.state, WRECK_DONE);
    step(29);
    CHECK_NEAR(boss_body.pos.y, 195.0F, 0.02F); /* it bobs on */
    CHECK_INT(hornet.state, WRECK_DONE);
    CHECK_INT(bursts, 1);
}

TEST(a_pieces_trail_is_dust_and_smoke)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    int i;

    begin(WRECK_BURST);
    step(1);
    for (i = 1; i <= 24; i++) {
        burst.trail(&pos, i);
        CHECK_INT(dusts, (i + 1) / 2);
        CHECK_INT(bombs, i / 8);
    }
    CHECK_AT(dust_at, 10.0F, 20.0F, 30.0F);
    CHECK_FLOAT(dust_scale, 0.7F);
    CHECK_AT(bomb_at, 10.0F, 20.0F, 30.0F);
    CHECK_FLOAT(bomb_scale, 0.3F);
    roll_all(0.0F);
    burst.trail(&pos, 32);
    CHECK_AT(bomb_at, 6.0F, 16.0F, 26.0F);
}
