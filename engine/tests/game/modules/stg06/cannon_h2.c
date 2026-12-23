/* modules/stg06/cannon_h2.c: the big cannon that hangs, and shells what
 * player 0 stands on */
#include "check.h"

#include <ninja.h>

#include "stg06/cannon_h2.c"

#define CANNON_WORK cannon_h2_work
#define cannon_step cannon_h2_step
#define cannon_debris cannon_h2_debris
#define UP (-1)
#define PICK CANNON_H2_PICK
#define RELOAD CANNON_H2_RELOAD
#define BROKEN CANNON_H2_BROKEN
#define WRECK_SPEED 0.0F
#define WRECK_FLOOR (-10000.0F)
#define act_step sky_deck_voice_change_act_step
#define NEAR_BARREL 80.0F
#include "modules/stg06/big_cannon.h"

static struct sky_deck_target own, stood, lowest;
static struct task_work stood_work, lowest_work;
static Bool stands, has_lower;
static int removed, hits, knocks;

void sky_deck_voice_change_act_step(struct task *task)
{
    (void)task;
}

struct sky_deck_target *sky_deck_target_add(struct task_work *work)
{
    memset(&own, 0x55, sizeof own);
    own.work = work;
    return &own;
}

Bool sky_deck_target_remove(struct sky_deck_target *target)
{
    CHECK_PTR(target, &own);
    removed++;
    return TRUE;
}

struct sky_deck_target *sky_deck_target_find_stood_on(Sint8 unused)
{
    CHECK_INT(unused, 4);
    return stands ? &stood : NULL;
}

struct sky_deck_target *sky_deck_target_find_lowest_below(Sint8 group,
                                                          NJS_POINT3 *pos,
                                                          Sint8 state,
                                                          Float radius)
{
    CHECK_INT(group, TARGET_CYLINDER);
    CHECK_PTR(pos, &stood_work.pos);
    CHECK_INT(state, 0);
    CHECK_FLOAT(radius, 25.0F);
    return has_lower ? &lowest : NULL;
}

struct task *sky_deck_shell_fire_at(NJS_POINT3 *pos, NJS_POINT3 *target,
                                    NJS_VECTOR *speed,
                                    struct sky_deck_target *entry,
                                    struct shell_spec *spec)
{
    CHECK_PTR(entry, GUN->aimed);
    CHECK_PTR(target, &entry->work->pos);
    CHECK_PTR(spec, &cannon_h2_shell);
    fired_from = *pos;
    fired_at = *target;
    fired_speed = *speed;
    shots++;
    return NULL;
}

void sky_deck_knock_back(struct task_work *work)
{
    CHECK_PTR(work, &stood_work);
    knocks++;
}

/* an open cannon about to pick, with player 0 on a platform 1000 ahead of it
 * and as high as the barrel */
static void begin(void)
{
    open_cannon();
    enter(CANNON_H2_PICK);
    memset(&stood, 0, sizeof stood);
    memset(&lowest, 0, sizeof lowest);
    memset(&stood_work, 0, sizeof stood_work);
    memset(&lowest_work, 0, sizeof lowest_work);
    stood.work = &stood_work;
    stood.group = TARGET_PLATFORM;
    lowest.work = &lowest_work;
    stood_work.pos.x = 1000.0F;
    stood_work.pos.y = 1820.0F;
    stood_work.pos.z = 4000.0F;
    heroes[0].pos = GUN->pos;
    stands = TRUE;
    has_lower = FALSE;
    hits = knocks = 0;
}

TEST(it_keeps_a_target_of_its_placements_id)
{
    raise_cannon();
    CHILD(0)->scl.x = 7.0F;
    run(1);
    CHECK_PTR(GUN->target, &own);
    CHECK_INT(own.id, 7);
    CHECK_INT(own.group, TARGET_CANNON_H2);
    CHECK(own.hit == NULL);
    CHECK_FLOAT(GUN->recoil, 7.0F); /* the barrel starts that far out */
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removed, 1);
}

TEST(it_opens_for_a_player_near_while_player_0_stands_on_a_target)
{
    raise_cannon();
    nearest_slot = 1;
    heroes[1].pos.x = 999.0F;
    run(3);
    CHECK_INT(GUN->mode, CANNON_H2_WAIT);
    stands = TRUE;
    heroes[1].pos.x = 1000.0F;
    run(1);
    CHECK_INT(GUN->mode, CANNON_H2_WAIT);
    heroes[1].pos.x = 999.0F;
    run(1);
    CHECK_INT(GUN->mode, CANNON_H2_OPEN);
    CHECK_INT(GUN->timer, 0);
}

TEST(it_picks_the_platform_or_the_lowest_cylinder)
{
    static const struct {
        int group;
        Bool lower;
        struct sky_deck_target *aimed;
    } cases[] = {{TARGET_PLATFORM, TRUE, &stood},
                 {TARGET_CYLINDER, TRUE, &lowest},
                 {TARGET_CYLINDER, FALSE, &stood},
                 {TARGET_LAUNCHER, TRUE, NULL}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        stood.group = (Sint8)cases[i].group;
        has_lower = cases[i].lower;
        run(1);
        CHECK_PTR(GUN->aimed, cases[i].aimed);
        CHECK_INT(GUN->mode, cases[i].aimed ? CANNON_H2_AIM : CANNON_H2_PICK);
    }
}

TEST(with_no_target_it_turns_level_to_player_0_at_his_spot)
{
    static const struct {
        Float off;
        int pitch, yaw, next_pitch, next_yaw;
    } cases[] = {{99.0F, 1000, 0, 855, 145},
                 {99.0F, -1000, 0x7000, -855, 0x7000 - 145},
                 {99.0F, 100, 0x4000 - 100, 0, 0x4000},
                 {101.0F, 1000, 0, 1000, 0}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        stands = FALSE;
        heroes[0].pos.x = 755.0F;
        heroes[0].pos.y = -339.0F + cases[i].off;
        heroes[0].pos.z = 5477.0F;
        GUN->pos = heroes[0].pos;
        GUN->pos.x -= 800.0F;
        GUN->aim[0] = (Uint16)cases[i].pitch;
        GUN->aim[1] = (Uint16)cases[i].yaw;
        run(1);
        CHECK_INT(GUN->mode, CANNON_H2_PICK);
        CHECK_INT((Sint16)GUN->aim[0], cases[i].next_pitch);
        CHECK_NEAR((Sint16)GUN->aim[1], cases[i].next_yaw, 1.0F);
        CHECK_INT(turn_sounds, 0);
    }
}

TEST(it_aims_holds_kicks_and_fires)
{
    begin();
    run(1);
    /* it rises at 5 for 50 steps: 125 up in 500, or 2555 */
    CHECK_INT(until_change(), steps_to_turn(2555, 145) + 1);
    CHECK_INT(turn_sounds, 19);
    CHECK_INT(turn_volume, 64);
    CHECK_INT(GUN->mode, CANNON_H2_HOLD);
    CHECK_NEAR(GUN->aim[0], 2555, 1.0F);
    CHECK_INT(GUN->aim[1], 0);
    CHECK_INT(until_change(), 16);
    CHECK_INT(GUN->mode, CANNON_H2_FIRE);
    CHECK_NEAR(GUN->recoil_speed, -7.36F, 1e-3F);
    CHECK_INT(shots, 0);
    until_change();
    CHECK(GUN->recoil < -7.36F);
    CHECK_INT(GUN->mode, CANNON_H2_RELOAD);
    CHECK_INT(shots, 1);
    CHECK_INT(fire_sounds, 1);
    CHECK_NEAR(fired_from.x, 1000.0F, 0.1F);
    CHECK_NEAR(fired_from.y, 1898.1F, 0.2F);
    CHECK_NEAR(fired_from.z, 3396.6F, 0.2F);
    check_arc();
}

TEST(it_waits_on_aim_for_player_0_to_be_near)
{
    begin();
    run(1);
    heroes[0].pos.x += 1000.0F;
    run(60);
    CHECK_INT(GUN->mode, CANNON_H2_AIM);
    heroes[0].pos.x -= 1.0F;
    run(1);
    CHECK_INT(GUN->mode, CANNON_H2_HOLD);
}

TEST(it_wont_fire_at_a_tilted_target)
{
    begin();
    stood_work.ang.z = 1;
    run(1);
    until_change();
    CHECK_INT(GUN->mode, CANNON_H2_RELOAD);
    CHECK_INT(shots, 0);
}

TEST(it_aims_down_along_a_shells_fall)
{
    begin();
    stood_work.pos.x = 900.0F; /* a quarter turn back, 100 off and below */
    stood_work.pos.y = 1720.0F;
    stood_work.pos.z = 3000.0F;
    run(1);
    CHECK_INT(until_change(), steps_to_turn(0x4000, 145) + 1);
    CHECK_NEAR((Sint16)GUN->aim[0], -7925, 2.0F);
    CHECK_NEAR((Sint16)GUN->aim[1], -0x4000, 1.0F);
}

/* ---- its shell's landing ------------------------------------------------- */

static Bool take_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct task_work *work)
{
    CHECK_FLOAT(pos->x, 1.0F);
    CHECK_FLOAT(speed->x, 2.0F);
    CHECK_PTR(work, &stood_work);
    hits++;
    return TRUE;
}

TEST(its_shell_hits_the_target_and_who_stands_on_it)
{
    NJS_POINT3 pos = {1.0F, 0.0F, 0.0F};
    NJS_VECTOR speed = {2.0F, 0.0F, 0.0F};

    begin();
    cannon_h2_shell.arrive(NULL, &pos, &speed);
    stood.state = TARGET_STOOD_ON;
    cannon_h2_shell.arrive(&stood, &pos, &speed); /* nothing hits it */
    CHECK_INT(knocks, 0);
    stood.hit = take_hit;
    cannon_h2_shell.arrive(&stood, &pos, &speed);
    CHECK_INT(hits, 1);
    CHECK_INT(knocks, 1);
    stood.state = (Sint8)~TARGET_STOOD_ON;
    cannon_h2_shell.arrive(&stood, &pos, &speed);
    CHECK_INT(hits, 2);
    CHECK_INT(knocks, 1);
    stood.work = NULL; /* it's gone */
    cannon_h2_shell.arrive(&stood, &pos, &speed);
    CHECK_INT(hits, 2);
}
