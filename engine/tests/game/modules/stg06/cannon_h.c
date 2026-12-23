/* modules/stg06/cannon_h.c: the big cannon that stands, and shells the deck
 * along headings it picks at random */
#include "check.h"

#include <ninja.h>

#include "stg06/cannon_h.c"

#define CANNON_WORK cannon_h_work
#define cannon_step cannon_h_step
#define cannon_debris cannon_h_debris
#define UP 1
#define PICK CANNON_PICK
#define RELOAD CANNON_RELOAD
#define BROKEN CANNON_BROKEN
#define WRECK_SPEED 2.0F
#define WRECK_FLOOR GUN->pos.y
#define act_step sky_deck_change_act_step
#define NEAR_BARREL 0.0F
#include "modules/stg06/big_cannon.h"

void sky_deck_change_act_step(struct task *task)
{
    (void)task;
}

struct task *sky_deck_shell_fire(NJS_POINT3 *pos, NJS_POINT3 *target,
                                 NJS_VECTOR *speed, struct shell_spec *spec)
{
    CHECK_PTR(spec, &cannon_h_shell);
    CHECK_PTR(target, &GUN->target);
    fired_from = *pos;
    fired_at = *target;
    fired_speed = *speed;
    shots++;
    return NULL;
}

/* rand gives the heading way */
static void roll_way(int way)
{
    roll_all((Float)way / ((Float)RAND_MAX + 1.0F));
}

TEST(it_opens_for_a_player_within_1000)
{
    raise_cannon();
    nearest_slot = 1; /* player 0 is near still */
    heroes[1].pos.x = 1000.0F;
    run(3);
    CHECK_INT(GUN->mode, CANNON_WAIT);
    heroes[1].pos.x = 999.0F;
    run(1);
    CHECK_INT(GUN->mode, CANNON_OPEN);
    CHECK_INT(GUN->timer, 0);
}

TEST(its_first_shot_lands_600_off_along_one_of_five_headings)
{
    static const Float x[] = {-600.0F, -424.264F, 0.0F, 424.264F, 600.0F};
    static const Float z[] = {0.0F, 424.264F, 600.0F, 424.264F, 0.0F};
    int way;

    for (way = 0; way < 5; way++) {
        open_cannon();
        GUN->ang.y = 0x1000; /* its own turn is nothing to them */
        enter(CANNON_PICK);
        roll_way(way);
        CHECK_INT(until_change(), 1);
        CHECK_INT(GUN->mode, CANNON_AIM);
        CHECK_INT(GUN->way, way);
        CHECK_INT(GUN->shots, 1);
        CHECK_NEAR(GUN->target.x, 1000.0F + x[way], 0.1F);
        CHECK_FLOAT(GUN->target.y, 2000.0F);
        CHECK_NEAR(GUN->target.z, 3000.0F + z[way], 0.1F);
    }
    open_cannon();
    enter(CANNON_PICK);
    roll_way(8);
    run(1);
    CHECK_INT(GUN->way, 3);
}

TEST(a_first_shot_waits_for_the_barrel_to_level)
{
    int side;

    for (side = -1; side <= 1; side += 2) {
        open_cannon();
        enter(CANNON_PICK);
        GUN->aim[0] = (Uint16)(side * 1000);
        run(1);
        CHECK_INT((Sint16)GUN->aim[0], side * (1000 - PITCH_SPEED));
        CHECK_INT(1 + until_change(), steps_to_turn(1000, PITCH_SPEED) + 1);
        CHECK_INT(GUN->aim[0], 0);
        CHECK_INT(GUN->mode, CANNON_AIM);
    }
}

TEST(it_fires_three_along_a_heading_each_100_past_the_last)
{
    int i, count;

    open_cannon();
    enter(CANNON_PICK);
    roll_way(4);
    for (i = 0; i < 4; i++) {
        until_change();
        CHECK_INT(GUN->mode, CANNON_AIM);
        CHECK_INT(GUN->shots, (i + 1) % 3);
        turn_sounds = 0;
        count = until_change();
        CHECK_INT(turn_sounds, count);
        CHECK_INT(turn_volume, 64);
        CHECK_INT(GUN->mode, CANNON_FIRE);
        CHECK_NEAR(GUN->recoil_speed, -7.36F, 0.1F);
        until_change();
        CHECK(GUN->recoil < 0.0F);
        CHECK_INT(GUN->mode, CANNON_RELOAD);
        CHECK_INT(shots, i + 1);
        CHECK_INT(fire_sounds, i + 1);
        if (i < 3) {
            CHECK_NEAR(fired_at.x, 1600.0F + (100.0F * (Float)i), 0.1F);
            CHECK_FLOAT(fired_at.y, 2000.0F);
            CHECK_NEAR(fired_at.z, 3000.0F, 0.1F);
        } else {
            CHECK_AT(fired_at, 1000.0F, 2000.0F, 3600.0F);
        }
        check_arc();
        if (i == 2) {
            roll_way(2);
        }
        until_change();
        CHECK_INT(GUN->mode, CANNON_PICK);
    }
}

TEST(the_barrel_turns_to_the_shot)
{
    int count;

    open_cannon();
    enter(CANNON_AIM);
    GUN->target = GUN->pos;
    GUN->target.x -= 610.0F; /* a quarter turn */
    count = until_change();
    CHECK_INT(count, steps_to_turn(0x4000, YAW_SPEED) + 1);
    CHECK_NEAR((Sint16)GUN->aim[0], -29, 29.0F);
    CHECK_NEAR((Sint16)GUN->aim[1], -0x4000, 1.0F);
    until_change();
    CHECK_NEAR(fired_from.x, 640.0F, 1.0F);
    CHECK_NEAR(fired_from.y, 2195.0F, 2.0F);
    CHECK_NEAR(fired_from.z, 3000.0F, 0.1F);
    open_cannon();
    enter(CANNON_AIM);
    GUN->target = GUN->pos;
    GUN->target.z += 1000.0F;
    GUN->target.y += 180.0F;
    /* it rises at 5 for 50 steps: 125 up in 500 */
    CHECK_INT(until_change(), steps_to_turn(2555, PITCH_SPEED) + 1);
    CHECK_NEAR((Sint16)GUN->aim[0], -2555, 1.0F);
    until_change();
    CHECK_NEAR(fired_from.y, 2276.5F, 0.1F);
    CHECK_NEAR(fired_from.z, 3301.95F, 0.1F);
    check_arc();
    open_cannon();
    enter(CANNON_AIM);
    GUN->target = GUN->pos;
    GUN->target.z += 100.0F;
    GUN->target.y += 80.0F;
    /* it falls from the start, by 9.5 in 10 */
    until_change();
    CHECK_NEAR((Sint16)GUN->aim[0], 7925, 2.0F);
}

/* the shell's arc tops at its start, 600 off and level with the cannon's
 * foot, where the first shot of a heading lands. its way there scales to
 * nothing, and the heading with it */
TEST(a_shell_that_starts_level_leaves_the_barrel_ahead)
{
    int count;

    open_cannon();
    enter(CANNON_AIM);
    GUN->target = GUN->pos;
    GUN->target.x -= 600.0F;
    count = until_change();
    CHECK_INT(count, 1);
    CHECK_INT(GUN->aim[0], 0);
    CHECK_INT(GUN->aim[1], 0);
    until_change();
    CHECK_AT(fired_from, 1000.0F, 2195.0F, 3360.0F);
    check_arc();
}
