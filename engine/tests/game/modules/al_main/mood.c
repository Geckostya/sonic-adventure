/* modules/al_main/mood.c: a Chao's moods, each a motion and a voice until its
 * time is up */
#include <stdlib.h>

static int number; /* rand's, always */

#include "check.h"

#define rand() number
#include "al_main/mood.c"
#undef rand

#include "modules/al_main/pet.h"

void alife_drag(struct task_work *work, struct alife_chao *chao, Float drag)
{
    CHECK_FLOAT(drag, 0.3F);
    chao->accel.x = 1.0F;
}

Bool status_require_minimal(struct alife_chao *chao, int kind)
{
    minimal_asked = kind;
    if (untaught) {
        chao->task->work->mode = MODE_IDLE;
        return FALSE;
    }
    return TRUE;
}

/* the fraction of rand's range */
static void luck(Float fraction)
{
    number = (int)(fraction * (RAND_MAX + 1));
}

/* steps until it is idle again */
static int last(pet_behavior *behave)
{
    int steps = 0;

    while (PET->mode != MODE_IDLE) {
        CHECK(steps++ < 5000);
        pet_step(behave, 1);
        CHECK_FLOAT(pet.accel.x, 1.0F);
    }
    CHECK_INT(PET->submode, 0);
    return steps;
}

/* a mood that lasts its limit, with luck in the middle: the steps it lasts,
 * its motion and its first voice */
static void check_timed(pet_behavior *behave, int limit, int motion, int first)
{
    pet_begin();
    luck(0.5F);
    pet_step(behave, 1);
    CHECK_INT(pet.limit, limit);
    CHECK_INT(pet.motion.id, motion);
    CHECK(pet.motion.flags & MOTION_NEW);
    CHECK_INT(voice, first);
    CHECK_INT(voices, first != 0);
    CHECK_INT(last(behave), limit + 1);
}

TEST(the_timed_moods_last_their_limits)
{
    check_timed(alife_hungry, 600, 62, 0x365);
    CHECK_INT(eyes_shown, 1);
    CHECK_INT(mouth_shown, 6);
    check_timed(fun_0c911c38, 300, 64, 0);
    CHECK_INT(pet.icon.kind, ICON_SYMBOL_5);
    check_timed(fun_0c911e14, 170, 115, 0x355);
    CHECK_INT(pet.icon.kind, ICON_SYMBOL_3);
    CHECK_INT(pet.last_mode, 21);
    CHECK_INT(pet.mode_timer, 0);
    check_timed(fun_0c911f40, 450, 84, 0);
    CHECK_INT(pet.last_mode, 21);
    check_timed(fun_0c912120, 180, 70, 0x39c);
    CHECK_INT(pet.icon.kind, ICON_HURT);
    CHECK_INT(mouth_shown, 2);
    check_timed(fun_0c91221a, 900, 82, 0x360);
    CHECK_INT(mouth_shown, 5);
    check_timed(fun_0c912600, 1200, 155, 0x36e);
    CHECK_INT(minimal_asked, 3);
}

TEST(its_nature_picks_the_voice)
{
    pet_begin();
    pet_record.curio = -1;
    pet_record.agres = -1;
    pet_step(fun_0c911e14, 1);
    CHECK_INT(voice, 0x348);
    PET->submode = 0;
    pet_step(fun_0c912120, 1);
    CHECK_INT(voice, 0x38c);
}

/* the longest and shortest of each */
TEST(a_limit_stays_in_its_range)
{
    static const struct {
        pet_behavior *behave;
        int least, most;
    } moods[] = {
        {fun_0c911680, 200, 399},  {alife_hungry, 400, 799},
        {fun_0c911ac0, 200, 399},  {fun_0c911c38, 200, 399},
        {fun_0c911e14, 120, 219},  {fun_0c911f40, 300, 599},
        {fun_0c91221a, 600, 1199}, {fun_0c912600, 300, 2099},
    };
    int i;

    for (i = 0; i < 8; i++) {
        pet_begin();
        number = 0;
        pet_step(moods[i].behave, 1);
        CHECK_INT(pet.limit, moods[i].least);
        pet_begin();
        number = RAND_MAX;
        pet_step(moods[i].behave, 1);
        CHECK_INT(pet.limit, moods[i].most);
    }
}

TEST(the_ones_it_must_learn)
{
    static const struct {
        pet_behavior *behave;
        int kind;
    } tricks[] = {{fun_0c911d5e, 6}, {fun_0c9124c4, 7}, {fun_0c912600, 3}};
    int i;

    untaught = TRUE;
    for (i = 0; i < 3; i++) {
        pet_begin();
        pet_step(tricks[i].behave, 1);
        CHECK_INT(minimal_asked, tricks[i].kind);
        CHECK_INT(PET->mode, MODE_IDLE);
        CHECK_INT(voices, 0);
    }
}

TEST(a_motions_end_ends_a_trick)
{
    pet_begin();
    pet_step(fun_0c911d5e, 100);
    CHECK_INT(PET->mode, 21);
    CHECK_INT(voices, 1);
    CHECK_INT(pet.motion.id, 68);
    pet.motion.flags = MOTION_DONE;
    CHECK_INT(last(fun_0c911d5e), 1);
    CHECK_INT(pet.last_mode, 21);
}

TEST(its_eighth_step_speaks)
{
    pet_begin();
    pet_step(fun_0c912040, 8);
    CHECK_INT(voices, 0);
    pet_step(fun_0c912040, 1);
    CHECK_INT(voice, 0x37a);
    pet_step(fun_0c912040, 200);
    CHECK_INT(voices, 1);
    CHECK_INT(mouth_shown, 0);
}

TEST(a_jump_comes_at_step_twenty)
{
    pet_begin();
    pet_step(fun_0c9124c4, 20);
    CHECK_FLOAT(pet.speed.y, 0.0F);
    pet_step(fun_0c9124c4, 1);
    CHECK_FLOAT(pet.speed.y, 1.0F);
    pet_record.skills.fly = 1999;
    pet_step(fun_0c9124c4, 1);
    CHECK_FLOAT(pet.unk_0b4, 1.0F);
    pet_record.skills.fly = 4000;
    pet_step(fun_0c9124c4, 1);
    CHECK_FLOAT(pet.unk_0b4, 3.0F);
}

TEST(sleepy_yawns_twice)
{
    pet_begin();
    luck(0.5F);
    pet_step(alife_sleepy, 1);
    CHECK_INT(voice, 0x36c);
    CHECK_INT(look_x, 0x2000);
    pet.motion.flags = 0;
    pet_step(alife_sleepy, 250);
    CHECK_INT(PET->submode, 1);
    pet_step(alife_sleepy, 1);
    CHECK_INT(PET->submode, 2);
    CHECK_INT(pet.motion.id, 71);
    CHECK(pet.motion.flags & MOTION_NEW);
    pet_step(alife_sleepy, 50);
    CHECK_INT(PET->mode, 21);
    pet.motion.flags = MOTION_DONE;
    CHECK_INT(last(alife_sleepy), 1);
}

/* the first repeats at a motion's end past 80 of them, not steps */
TEST(a_cheer_counts_the_ends_of_its_motion)
{
    int steps;

    pet_begin();
    luck(0.6F);
    pet_step(fun_0c911680, 1);
    CHECK_INT(voice, 0x346);
    CHECK_INT(mouth_shown, 1);
    pet.motion.flags = 0;
    pet_step(fun_0c911680, 1000); /* no end, so it goes on past its limit */
    CHECK_INT(PET->mode, 21);
    PET->timer = 0;
    pet.motion.flags = MOTION_DONE;
    for (steps = 0; voices == 1; steps++) {
        CHECK(steps < 200);
        pet_step(fun_0c911680, 1);
    }
    CHECK_INT(steps, 82);
    CHECK_INT(voice, 0x384);
    pet_step(fun_0c911680, 1);
    CHECK_INT(PET->submode, 2);
    CHECK_INT(voices, 3);
    last(fun_0c911680);
}

/* each round draws a new limit */
TEST(a_mood_goes_round_until_its_limit)
{
    pet_begin();
    luck(0.0F);
    pet_step(fun_0c911ac0, 1);
    CHECK_INT(pet.limit, 200);
    pet_step(fun_0c911ac0, 61);
    CHECK_INT(voices, 0);
    pet_step(fun_0c911ac0, 1);
    CHECK_INT(voice, 0x347);
    luck(0.99F);
    pet.motion.flags = MOTION_DONE;
    pet_step(fun_0c911ac0, 2);
    CHECK_INT(PET->submode, 2);
    CHECK_INT(pet.limit, 397);
    pet.motion.flags = MOTION_DONE;
    last(fun_0c911ac0);
    CHECK(PET->timer <= 1);
}

TEST(hunger_speaks_seldom_after_two_seconds)
{
    pet_begin();
    luck(0.95F);
    pet_step(alife_hungry, 1);
    CHECK_INT(voices, 0); /* one in ten is silent */
    number = 0;
    pet_step(alife_hungry, 121);
    CHECK_INT(voices, 0);
    pet_step(alife_hungry, 1);
    CHECK_INT(voice, 0x360);
    pet_step(alife_hungry, 121);
    CHECK_INT(voices, 1);
    pet_step(alife_hungry, 1);
    CHECK_INT(voices, 2);
}

TEST(a_grumble_every_302_steps)
{
    pet_begin();
    luck(0.6F);
    pet_step(fun_0c91221a, 1);
    CHECK_INT(voice, 0x35f);
    pet_step(fun_0c91221a, 301);
    CHECK_INT(voices, 1);
    pet_step(fun_0c91221a, 1);
    CHECK_INT(voices, 2);
    pet_step(fun_0c91221a, 302);
    CHECK_INT(voices, 3);
}
