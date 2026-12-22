/* modules/al_main/hold.c: a Chao takes a fruit and eats it */
#include <stdlib.h>

static int number = 0x4000;

#include "check.h"

#define rand() number
#include "al_main/hold.c"
#undef rand

#include "pet.h"

static struct alife_entry own, fruit, other;
static Angle facing;
static struct task fruit_task;
static struct task_work fruit_work;

Angle alife_turn_to_target(struct task_work *work, struct alife_chao *chao)
{
    return facing;
}

void status_eat_fruit(struct task_work *work, struct alife_chao *chao,
                      Sint8 kind)
{
    say("eat %d;", kind);
}

void status_raise_like(struct task_work *work, struct alife_chao *chao,
                       int amount)
{
    say("like %d;", amount);
}

static void begin(void)
{
    pet_begin();
    pet_unit.task.extra = &own;
    fruit_task.work = &fruit_work;
    fruit.task = &fruit_task;
    fruit.kind = ALIFE_FRUIT;
    own.flags = ENTRY_TOUCHING;
    own.hit_count = 1;
    own.hits[0] = &fruit;
}

static void step(int steps)
{
    pet_step(alife_hold, steps);
}

/* up to the fruit in its hands */
static void taken(void)
{
    begin();
    CHECK_INT(alife_try_hold(PET, &pet), TRUE);
    step(2);
    CHECK_INT(PET->submode, HOLD_HOLD);
    world_log[0] = 0;
}

TEST(it_takes_the_first_free_fruit)
{
    begin();
    own.flags = 0;
    CHECK_INT(alife_try_hold(PET, &pet), FALSE);
    own.flags = ENTRY_TOUCHING;
    fruit.held = &other; /* another's */
    CHECK_INT(alife_try_hold(PET, &pet), FALSE);
    fruit.held = NULL;
    fruit.kind = ALIFE_FRUIT + 1;
    CHECK_INT(alife_try_hold(PET, &pet), FALSE);
    fruit.kind = ALIFE_FRUIT;
    fruit.task = NULL;
    CHECK_INT(alife_try_hold(PET, &pet), FALSE);
    fruit.task = &fruit_task;
    own.hits[1] = &fruit;
    own.hits[0] = &other;
    CHECK_INT(alife_try_hold(PET, &pet), FALSE); /* past the count */
    own.hit_count = 2;
    fruit_work.flags = CARRY_HELD; /* a player's hands don't stop it */
    CHECK_INT(alife_try_hold(PET, &pet), TRUE);
    CHECK_PTR(own.held, &fruit);
    CHECK_INT(PET->mode, MODE_HOLD);
    CHECK_INT(PET->timer, 0);
    CHECK_INT(alife_try_hold(PET, &pet), FALSE); /* one at a time */
}

TEST(it_picks_up_only_what_it_faces)
{
    begin();
    alife_try_hold(PET, &pet);
    facing = HOLD_FACING;
    step(100);
    CHECK_INT(PET->submode, HOLD_GO);
    facing = HOLD_FACING - 1;
    step(1);
    CHECK_INT(PET->submode, HOLD_HOLD);
    CHECK_INT(fruit.flags & ENTRY_HELD, ENTRY_HELD);
    CHECK_PTR(fruit.held, &own);
    CHECK_INT(voice, SE_HOLD);
}

/* turning takes as long as it takes: the wait counts only once it faces */
TEST(it_gives_a_taken_fruit_up)
{
    begin();
    alife_try_hold(PET, &pet);
    step(1);
    fruit.held = &other;
    facing = 0x4000;
    step(500);
    CHECK_INT(PET->mode, MODE_HOLD);
    facing = 0;
    step(1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_PTR(own.held, NULL);
}

TEST(it_gives_a_fruit_out_of_reach_up_at_once)
{
    begin();
    alife_try_hold(PET, &pet);
    step(1);
    own.flags = 0;
    step(1);
    CHECK_INT(PET->mode, MODE_IDLE);
}

TEST(the_fruit_rides_before_it)
{
    taken();
    PET->ang.y = 0;
    step(1);
    CHECK_VEC(fruit_work.pos, 3.0F, 3.2F, 3.0F, 1e-5F);
    PET->ang.y = 0x4000;
    step(1);
    CHECK_VEC(fruit_work.pos, 1.0F, 3.2F, 1.0F, 1e-5F);
    CHECK_POPPED();
}

TEST(a_bite_comes_when_the_tick_runs_out)
{
    int i;

    taken();
    PET->tick = 0;
    for (i = 0; i < 181; i++) {
        step(1);
        CHECK_INT(fruit.flags & ENTRY_LET_GO, 0);
    }
    step(1);
    CHECK_INT(fruit.flags & ENTRY_LET_GO, ENTRY_LET_GO);
    CHECK_INT(PET->tick, 0);
}

TEST(a_fruit_eaten_up_pleases_it)
{
    taken();
    pet_record.pleasure = 150;
    fruit_work.tick = 3;
    own.flags |= ENTRY_LET_GO;
    step(1);
    CHECK_LOG("eat 3;like 3;");
    CHECK_INT(pet_record.pleasure, 200);
    CHECK_PTR(own.held, NULL);
    CHECK_INT(fruit.flags & ENTRY_HELD, 0);
    CHECK_INT(own.flags & ENTRY_LET_GO, 0);
    /* the fruit itself still names it, so no Chao can take it again */
    CHECK_PTR(fruit.held, &own);
    CHECK_INT(PET->submode, HOLD_PUT_DOWN);
    step(1);
    CHECK_INT(PET->mode, MODE_HOLD);
    pet.motion.flags |= MOTION_ENDED;
    step(1);
    CHECK_INT(PET->mode, MODE_IDLE);
}

/* held too long, it is let go as if eaten, and the timer is already past
 * the put-down's end */
TEST(a_fruit_held_too_long_pays_as_if_eaten)
{
    taken();
    PET->timer = HOLD_STEPS;
    step(1);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("eat 0;like 3;");
    CHECK_INT(pet_record.pleasure, 100);
    step(1);
    CHECK_INT(PET->mode, MODE_IDLE);
}

TEST(it_slows_to_a_stop)
{
    taken();
    pet.speed.x = 8.0F;
    pet.speed.y = 1.0F;
    step(3);
    CHECK_FLOAT(pet.speed.x, 1.0F);
    CHECK_FLOAT(pet.speed.y, 1.0F);
    CHECK_INT(eyes_shown, 2);
}
