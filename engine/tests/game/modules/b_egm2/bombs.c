/* modules/b_egm2/bombs.c: the bombs the Egg Walker drops as he walks, how
 * they bounce, rest and burst */
#include "check.h"

#include "b_egm2/bombs.c"

#include "modules/b_egm2/walker.h"

#define BOMB(i) ((struct bomb *)children[i].task.extra)

static void begin(void)
{
    walker_begin(EGG_WALKER_BOMBS);
    walker.walk = WALK_LOWER_Z;
    frame_step = 0;
}

static NJS_VECTOR no_speed;

TEST(he_drops_five_as_he_walks)
{
    int steps, at[BOMBS], last = 0;

    begin();
    for (steps = 1; boss_next_mode == EGG_WALKER_BOMBS; steps++) {
        egg_walker_bombs(&boss);
        CHECK(made <= BOMBS);
        if (made > last) {
            at[last] = steps;
            last = made;
        }
    }
    CHECK_INT(made, 5);
    CHECK_INT(at[0], BOMBS_DELAY + 1);
    CHECK_INT(at[1] - at[0], 52); /* 36 / 0.7 and a step */
    CHECK_INT(at[4] - at[3], 52);
    CHECK_INT(boss_next_mode, EGG_WALKER_WALK);
    CHECK_INT(boss_last_mode, EGG_WALKER_BOMBS);
    CHECK_INT(BOMB(0)->kind, BOMB_LOBBED);
    CHECK_FLOAT(BOMB(0)->speed.x, 0.0F);
    CHECK_FLOAT(CHILD(0)->pos.y, 30.0F);
    CHECK_LOG("sound 1e4;sound 1e4;sound 1e4;sound 1e4;sound 1e4;");
}

TEST(stopped_he_drops_one)
{
    int steps;

    begin();
    walker.walk = WALK_STOPPED;
    for (steps = 0; boss_next_mode == EGG_WALKER_BOMBS; steps++) {
        egg_walker_bombs(&boss);
    }
    CHECK_INT(made, 1);
    CHECK_INT(steps, BOMBS_DELAY + 2);
}

TEST(a_dropped_bomb_bounces_and_bursts)
{
    Float fell;
    int bounces = 0, steps = 0;

    begin();
    no_speed.x = 1.0F;
    egg_walker_bomb_create(&part_at[0], &no_speed, BOMB_LOBBED);
    while (killed == 0) {
        fell = BOMB(0)->speed.y;
        STEP_CHILD(0);
        if (BOMB(0)->speed.y > fell && killed == 0) {
            bounces++;
            CHECK_FLOAT(CHILD(0)->pos.y, 0.0F);
        }
        CHECK(++steps < 1000);
    }
    CHECK_INT(bounces, 1);
    CHECK_LOG("sound 1e4;sound 1e5;shake 3;"); /* at rest it hurts itself */
    CHECK_INT(CHILD(0)->mode, BOMB_REST);
    CHECK_INT(BOMB_VARS(CHILD(0))->rest, BOMB_REST_TIME);
    CHECK_FLOAT(BOMB(0)->speed.x, 0.36F);
    CHECK_INT(blasts, 1);
    CHECK_INT(blast.grow_end, 30);
    CHECK_INT(blast.fade_start, 60);
    CHECK_INT(blast.end, 70);
    CHECK_FLOAT(blast.size, 35.0F);
    CHECK_FLOAT(blast_pos.y, 0.0F);
    CHECK_INT(registered, steps);
}

TEST(a_scattered_bomb_hardly_bounces)
{
    begin();
    no_speed.x = 1.0F;
    egg_walker_bomb_create(&part_at[0], &no_speed, BOMB_SCATTER);
    while (killed == 0) {
        STEP_CHILD(0);
    }
    CHECK_FLOAT(BOMB(0)->speed.x, 0.2F);
}

TEST(a_hit_bursts_it_in_the_air)
{
    begin();
    egg_walker_bomb_create(&part_at[0], &no_speed, BOMB_LOBBED);
    STEP_CHILD(0);
    CHECK_INT(blasts, 0);
    children[0].shapes[0].levels |= SHAPE_HURT;
    STEP_CHILD(0);
    CHECK_INT(blasts, 1);
    CHECK_INT(killed, 1);
    CHECK(blast_pos.y > 29.0F);
}

/* not reached in play, as its hurt bursts it first */
TEST(a_bomb_at_rest_unhurt_goes)
{
    int steps;

    begin();
    egg_walker_bomb_create(&part_at[0], &no_speed, BOMB_LOBBED);
    CHILD(0)->mode = BOMB_REST;
    BOMB_VARS(CHILD(0))->rest = 3;
    for (steps = 0; killed == 0; steps++) {
        STEP_CHILD(0);
    }
    CHECK_INT(steps, 5);
    CHECK_INT(blasts, 0);
}

TEST(no_task_or_memory_no_bomb)
{
    begin();
    no_memory = TRUE;
    egg_walker_bomb_create(&part_at[0], &no_speed, BOMB_LOBBED);
    CHECK_INT(killed, 1);
    no_tasks = TRUE;
    egg_walker_bomb_create(&part_at[0], &no_speed, BOMB_LOBBED);
    CHECK_INT(made, 1);
    CHECK_LOG("");
}
