/* modules/b_egm2/flames.c: the Egg Walker's sweep of flames, when it stops,
 * and each flame's flight, burning and fading */
#include "check.h"

#include "b_egm2/flames.c"

#include "modules/b_egm2/walker.h"

static int sprites;
static struct task_work camera;

void njDrawSprite3D(NJS_SPRITE *sprite, Int frame, Uint32 attr)
{
    CHECK_PTR(sprite, &flame_sprite);
    CHECK(frame >= 0);
    CHECK(frame < FLAME_FRAMES);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    sprites++;
}

static void begin(void)
{
    walker_begin(EGG_WALKER_FLAMES);
    hero.pos.z -= 150.0F;
    camera_work = &camera;
    frame_step = 0;
    sprites = 0;
    last_flame_burns = 0;
}

TEST(he_breathes_three_seconds)
{
    int steps, burning = 0, i;

    begin();
    for (steps = 0; boss_next_mode == EGG_WALKER_FLAMES; steps++) {
        egg_walker_flames(&boss);
    }
    CHECK_INT(steps, FLAMES_TIME + 1);
    CHECK_INT(whirls, steps);
    CHECK_LOG("stop 1dc;");
    CHECK_INT(boss_next_mode, EGG_WALKER_WALK);
    CHECK_INT(boss_last_mode, EGG_WALKER_FLAMES);
    CHECK_INT(boss_body.submode, 0);
    CHECK_INT(made, 91); /* each other step */
    for (i = 0; i < made; i++) {
        CHECK_INT(((struct flame *)children[i].task.extra)->burns, i % 2 == 0);
        burning += children[i].collision.count;
    }
    CHECK_INT(burning, 46);
    CHECK_INT(allocated, given_back);
}

TEST(he_stops_with_player_0_near)
{
    begin();
    hero.pos.z = boss_body.pos.z - 90.0F;
    egg_walker_flames(&boss);
    CHECK_INT(boss_next_mode, EGG_WALKER_FLAMES);
    hero.pos.z = boss_body.pos.z - 89.0F;
    egg_walker_flames(&boss);
    CHECK_INT(boss_next_mode, EGG_WALKER_WALK);
    CHECK_LOG("stop 1dc;");
}

TEST(he_sweeps_to_each_side_and_tips)
{
    Angle aim;

    begin();
    flames_aim(&boss);
    aim = walker.turret_aim;
    egg_walker_flames(&boss);
    CHECK_INT(walker.turret_aim, aim - TURRET_SWEEP);
    CHECK_INT(walker.nozzle_aim, -NOZZLE_TIP);
    CHECK_INT(walker.turret_hold, 45);
    CHECK_INT(walker.nozzle_hold, 21);
    walker.turret_hold = walker.nozzle_hold = 0;
    egg_walker_flames(&boss);
    CHECK_INT(walker.turret_aim, aim + TURRET_SWEEP);
    CHECK_INT(walker.nozzle_aim, NOZZLE_TIP);
    egg_walker_flames(&boss); /* held */
    CHECK_INT(walker.turret_aim, aim + TURRET_SWEEP);
    CHECK_INT(walker.turret_hold, 44);
}

TEST(his_aim_leads_the_nozzle_at_player_0)
{
    static const int angles[3] = {0, 0x2000, 0xd000};
    Float x, z, across, ahead;
    NJS_POINT3 from;
    Angle yaw;
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        boss_body.ang.y = angles[i];
        hero.pos.x += 70.0F;
        flames_aim(&boss);
        walker.turret_yaw = walker.turret_aim;
        flames_breathe(&boss);
        nozzle_pos(&from, boss_body.ang.y, walker.turret_yaw);
        x = hero.pos.x - from.x;
        z = hero.pos.z - from.z;
        yaw = HALF_TURN - boss_body.ang.y - walker.turret_yaw;
        across = (x * njCos(yaw)) - (z * njSin(yaw));
        ahead = (x * njSin(yaw)) + (z * njCos(yaw));
        CHECK(ahead > 100.0F);
        CHECK_NEAR(across, 0.0F, 8.0F);
        CHECK_FLOAT(CHILD(0)->pos.x, from.x);
    }
}

TEST(a_flame_slows_and_falls_to_the_ground)
{
    struct flame *flame;
    int steps;

    begin();
    flame_shoot(&part_at[0], 0.0F, 0.0F, 4.0F);
    flame = children[0].task.extra;
    CHECK_FLOAT(flame->velocity.z, 4.0F);
    STEP_CHILD(0);
    CHECK_FLOAT(CHILD(0)->pos.z, WALK_Z_MIDDLE + 4.0F);
    CHECK_FLOAT(flame->velocity.z, 4.0F * FLAME_DRAG);
    CHECK_FLOAT(flame->velocity.y, FLAME_FALL);
    CHECK_INT(VARS(CHILD(0))->life, 72 + 15 - 1);
    for (steps = 1; CHILD(0)->mode != FLAME_DOWN; steps++) {
        STEP_CHILD(0);
        CHECK(steps < 87);
    }
    CHECK_FLOAT(CHILD(0)->pos.y, FLAME_GROUND);
    while (killed == 0) {
        STEP_CHILD(0);
        steps++;
        CHECK(steps < 200);
    }
    CHECK_INT(steps, 88);
    CHECK_FLOAT(CHILD(0)->pos.y, FLAME_GROUND);
    CHECK_INT(registered, 87 - 29); /* harmless as it fades */
    CHECK_INT(sprites, 88);
}

TEST(each_other_flame_only_shows)
{
    begin();
    flame_shoot(&part_at[0], 0.0F, 0.0F, 4.0F);
    flame_shoot(&part_at[0], 0.0F, 0.0F, 4.0F);
    STEP_CHILD(1);
    CHECK_INT(registered, 0);
    CHECK_PTR(CHILD(1)->collision, NULL);
    STEP_CHILD(0);
    CHECK_INT(registered, 1);
}

TEST(a_flame_grows_at_first)
{
    begin();
    flame_shoot(&part_at[0], 0.0F, 0.0F, 4.0F);
    roll_all(0.0F);
    STEP_CHILD(0);
    CHECK_NEAR(CHILD(0)->scl.x, 5.0F + (10.0F * (1.0F - (59.0F / 60.0F))),
               1e-3F);
    VARS(CHILD(0))->life = 13;
    STEP_CHILD(0);
    CHECK_FLOAT(CHILD(0)->scl.x, 15.0F);
}

TEST(no_task_or_memory_no_flame)
{
    begin();
    no_memory = TRUE;
    flame_shoot(&part_at[0], 0.0F, 0.0F, 4.0F);
    CHECK_INT(killed, 1);
    no_tasks = TRUE;
    flame_shoot(&part_at[0], 0.0F, 0.0F, 4.0F);
    CHECK_INT(made, 1);
    CHECK_INT(last_flame_burns, 0);
}
