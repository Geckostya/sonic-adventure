/* modules/b_chaos2/ball.c: the ball leaps after player 0, and its shadow */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos2/ball.c"

#include "modules/b_chaos2/ball_world.h"

#define CORE_LEVELS boss_shapes[SHAPE_CORE].levels
#define LEAP 76.665F /* the steps of a leap */

static void step(int count)
{
    while (count-- > 0) {
        chaos2_bounce(&boss, &boss_motion, &chaos);
    }
}

static void begin(Float x, Float z)
{
    world_begin(BOSS_BOUNCE);
    hero.pos.x = x;
    hero.pos.z = z;
    CORE_LEVELS = (Uint32)~0U;
    bounce_phase = 0;
    bounce_wobble = 0.0F;
}

TEST(a_leap_peaks_at_twenty_and_lands_on_the_player)
{
    Float top = 0.0F;
    int count = 0;

    begin(30.0F, -40.0F);
    step(1);
    CHECK_INT(shapes_row, SHAPES_CORE);
    CHECK_FLOAT(boss_shapes[SHAPE_CORE].radius, 19.590952F);
    CHECK_FLOAT(boss_shapes[SHAPE_CORE].center.y, 19.590952F);
    CHECK_INT(CORE_LEVELS & SHAPE_GUARD, 0);
    CHECK_INT(chaos.figures, FIGURE_BALL);
    CHECK_INT(chaos.flags, CHAOS_NO_BEADS);
    CHECK_INT(played[0x158], 1);
    CHECK_NEAR(boss_motion.speed.x, 30.0F / LEAP, 1e-3F);
    CHECK_NEAR(boss_motion.speed.z, -40.0F / LEAP, 1e-3F);
    while (body.submode == 2) {
        top = body.pos.y > top ? body.pos.y : top;
        step(1);
        CHECK(++count < 100);
    }
    CHECK_NEAR(top, 19.5F, 0.1F);
    CHECK_NEAR(body.pos.x, 30.0F, 0.6F);
    CHECK_NEAR(body.pos.z, -40.0F, 0.6F);
    CHECK_FLOAT(body.pos.y, 0.0F);
    CHECK_INT(body.submode, 4);
    CHECK_INT(splashes, 1);
    CHECK_INT(splash_count, 48);
    CHECK_INT(ripples, 1);
    CHECK_INT(shakes, 1);
    CHECK_INT(landing_beads, 1);
    CHECK_INT(trail_beads, count + 1);
    CHECK_INT(played[0x158], 2);
    step(2); /* one to see it has landed, and one to leap */
    CHECK_INT(body.submode, 2);
    CHECK_INT(played[0x158], 3);
}

TEST(a_leap_reaches_fifty_at_most)
{
    begin(0.0F, 300.0F);
    step(1);
    CHECK_NEAR(boss_motion.speed.x, 0.0F, 1e-5F);
    CHECK_NEAR(boss_motion.speed.z, 50.0F / LEAP, 1e-3F);
    begin(0.0F, 0.0F); /* right on the player, it gets no direction at all */
    chaos.flags = 0;
    body.submode = 1;
    step(1);
    CHECK(boss_motion.speed.x != boss_motion.speed.x);
}

/* a bug: each leap at a player who stands still lands nearer his exact place.
 * from some places it lands right on it, and the next leap divides nothing by
 * nothing, so the ball's place is no number from then on */
TEST(a_still_player_can_lose_the_ball)
{
    int lost = 0, start;

    for (start = 1; start <= 60; start++) {
        begin((Float)start, 0.0F);
        while (body.pos.x == body.pos.x && body.submode != 3) {
            step(1);
        }
        lost += body.pos.x != body.pos.x;
    }
    CHECK(lost > 0);
}

TEST(a_struck_boss_leaps_fifty_and_wide)
{
    static const struct {
        Float share, x, z;
    } cases[] = {
        {0.5F, 0.0F, 1.0F}, {0.0F, -0.6428F, 0.766F}, {1.0F, 0.6428F, 0.766F}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(0.0F, 5.0F);
        chaos.flags = CHAOS2_STRUCK;
        roll_all(cases[i].share < 1.0F ? cases[i].share : 0.99997F);
        step(1);
        CHECK_NEAR(boss_motion.speed.x, cases[i].x * 50.0F / LEAP, 1e-3F);
        CHECK_NEAR(boss_motion.speed.z, cases[i].z * 50.0F / LEAP, 1e-3F);
    }
}

TEST(a_hit_in_the_air_knocks_it_away)
{
    begin(30.0F, 0.0F);
    step(10);
    to_player = 0x4000;
    body.flags = COLLISION_DAMAGED;
    step(1);
    body.flags = 0;
    CHECK_NEAR(boss_motion.speed.x, 0.0F, 1e-4F);
    CHECK_NEAR(boss_motion.speed.z, -50.0F / 30.0F, 1e-4F);
    CHECK_NEAR(boss_motion.speed.y, 30.0F * 0.0272222F, 1e-4F);
    CHECK_INT(CORE_LEVELS & SHAPE_GUARD, SHAPE_GUARD);
    CHECK_INT(shakes, 1);
    CHECK_INT(played[0x158], 2);
    while (body.submode == 2) {
        step(1);
    }
    /* over the hall's edge or down, it leaps no more */
    CHECK_INT(body.submode, 3);
    CHECK_FLOAT(boss_motion.speed.x, 0.0F);
}

TEST(the_halls_edge_drops_it)
{
    begin(-300.0F, 0.0F);
    body.pos.x = -80.0F;
    step(1); /* 80.4 is the edge, less its own radius */
    CHECK_INT(body.submode, 3);
    CHECK_FLOAT(boss_motion.speed.x, 0.0F);
    CHECK_FLOAT(boss_motion.speed.z, 0.0F);
    CHECK_NEAR(boss_motion.speed.y, -0.272222F, 1e-5F);
    CHECK_INT(played[0x158], 2);
}

TEST(leaps_end_after_600_steps_and_the_figure_returns)
{
    int count = 0;

    begin(1.0F, 0.0F);
    while (body.submode != MODE_DONE) {
        if (body.submode == 3) {
            chaos.flags |= CHAOS2_STRUCK;
        }
        hero.pos.x = body.pos.x > 0.0F ? -5.0F : 5.0F; /* he keeps moving */
        step(1);
        CHECK(++count < 900);
        if (body.submode != MODE_DONE) {
            CHECK_INT(boss_next_mode, -1);
        }
    }
    CHECK(count > 600);
    CHECK_INT(childless, 1);
    CHECK_INT(boss_next_mode, BOSS_FROM_BALL);
    CHECK_INT(boss_last_mode, BOSS_BOUNCE);
    CHECK_INT(boss_return_mode, BOSS_CHASE);
    CHECK_INT(chaos.flags & CHAOS2_STRUCK, 0);
    CHECK_FLOAT(body.pos.y, 0.0F);
}

TEST(it_comes_to_rest_facing_the_player)
{
    begin(50.0F, 0.0F);
    body.submode = 3;
    body.pos.y = 1.0F;
    boss_motion.speed.y = -3.0F;
    to_player = 0x1234;
    step(1);
    CHECK_NEAR(boss_motion.speed.y, 3.0272222F * 0.6F, 1e-4F);
    CHECK_INT(body.submode, 3);
    CHECK_INT(landing_beads, 1);
    CHECK_INT(ripples, 1);
    CHECK_FLOAT(body.pos.y, 0.0F);
    chaos.ground = 2.0F;
    body.pos.y = 2.5F;
    boss_motion.speed.y = -1.6F;
    step(1); /* bouncing slower than 1, it rests */
    CHECK_INT(body.submode, MODE_DONE);
    CHECK_FLOAT(body.pos.y, 0.0F);
    CHECK_INT(body.ang.y, 0x1234);
    CHECK_INT(ripples, 2);
}

TEST(it_squashes_and_stretches)
{
    begin(50.0F, 0.0F);
    step(1);
    CHECK_NEAR(chaos.scale.x, 1.0F + (0.22F * 0.99F * 0.17365F), 1e-4F);
    CHECK_NEAR(chaos.scale.y, 1.0F - (0.22F * 0.99F * 0.17365F), 1e-4F);
    CHECK_FLOAT(chaos.scale.z, chaos.scale.x);
    step(8);
    CHECK_NEAR(chaos.scale.x, 1.0F + (0.22F * 0.91352F), 1e-4F);
    step(18);
    CHECK_NEAR(chaos.scale.x, 1.0F - (0.22F * 0.76234F), 1e-4F);
}

TEST(a_shadow_shrinks_with_height)
{
    NJS_POINT3 pos = {10.0F, 0.0F, 20.0F};

    begin(0.0F, 0.0F);
    chaos2_shadow_draw(&pos, 4.0F);
    CHECK_INT(sprites, 1);
    CHECK_NEAR(sprite_size, 0.48F, 1e-5F);
    CHECK_AT(sprite_at, 10.0F, 0.2F, 20.0F);
    CHECK_AT(sprite_z, 10.0F, -0.8F, 20.0F);
    CHECK_FLOAT(material[0], 0.8F);
    pos.y = 25.0F;
    chaos2_shadow_draw(&pos, 4.0F);
    CHECK_NEAR(sprite_size, 0.24F, 1e-5F);
    CHECK_AT(sprite_at, 10.0F, 0.2F, 20.0F);
    pos.y = 50.1F;
    chaos2_shadow_draw(&pos, 4.0F);
    CHECK_INT(sprites, 2);
}
