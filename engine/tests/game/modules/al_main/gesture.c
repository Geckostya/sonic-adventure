/* modules/al_main/gesture.c: a Chao gestures over and over */
#include <stdlib.h>

static int numbers[8], drawn_numbers, last_number;

static int draw_number(void)
{
    int number = numbers[drawn_numbers];

    if (drawn_numbers < last_number) {
        drawn_numbers++;
    }
    return number;
}

#include "check.h"

#define rand() draw_number()
#include "al_main/gesture.c"
#undef rand

#include "pet.h"

Bool status_require_minimal(struct alife_chao *chao, int kind)
{
    minimal_asked = kind;
    return !untaught;
}

/* the fractions of its range each rand gives, the last again and again */
static void luck(int count, Float a, Float b, Float c, Float d)
{
    Float all[4] = {a, b, c, d};
    int i;

    for (i = 0; i < count; i++) {
        numbers[i] = (int)(all[i] * 32768.0F);
    }
    drawn_numbers = 0;
    last_number = count - 1;
}

static void begin(void)
{
    pet_begin();
    PET->mode = 25;
    PET->submode = 0;
    pet_record.curio = 0;
}

/* how many times the motion starts before it's done */
static int rounds(pet_behavior *behave)
{
    int count = 0;

    while (PET->mode != MODE_IDLE) {
        CHECK(count < 100);
        pet.motion.flags = 0;
        behave(PET, &pet);
        count += (pet.motion.flags & MOTION_NEW) != 0;
        pet.motion.flags = MOTION_ENDED;
        behave(PET, &pet);
    }
    return count;
}

TEST(each_needs_its_trick)
{
    begin();
    untaught = TRUE;
    fun_0c914380(PET, &pet);
    CHECK_INT(minimal_asked, 0);
    CHECK_INT(PET->submode, 0);
    fun_0c9145a0(PET, &pet);
    CHECK_INT(minimal_asked, 4);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(voices, 0);
}

TEST(it_repeats_as_the_draw_says)
{
    begin();
    luck(1, 0.0F, 0, 0, 0);
    CHECK_INT(rounds(fun_0c914380), 8);
    begin();
    luck(1, 0.99F, 0, 0, 0);
    CHECK_INT(rounds(fun_0c914380), 27);
    begin();
    CHECK_INT(rounds(fun_0c9145a0), 17);
    CHECK_INT(voices, 17);
}

TEST(four_gestures_with_one_voice)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        luck(2, 0.0F, i * 0.25F, 0, 0);
        fun_0c914380(PET, &pet);
        CHECK_INT(pet.motion.id, 32 + i);
        CHECK_INT(voice, SE_GESTURE);
        /* it waits for the motion's end */
        pet.motion.flags = 0;
        pet_step(fun_0c914380, 10);
        CHECK_INT(voices, 1);
    }
}

/* the last two always speak with the middle voice: a known @bug, whose
 * chance is never drawn */
TEST(the_other_four_have_voices_of_their_own)
{
    static const Float draws[4][2] = {
        {0.31F, 0.51F}, {0.31F, 0.5F}, {0.29F, 0.51F}, {0.29F, 0.5F}};
    static const int motions[] = {92, 94, 96, 97};
    static const int voices_of[] = {SE_CHATTER, SE_CHATTER_2, SE_VOICE_2,
                                    SE_VOICE_2};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        luck(3, 0.0F, draws[i][0], draws[i][1], 0);
        fun_0c9145a0(PET, &pet);
        CHECK_INT(pet.motion.id, motions[i]);
        CHECK_INT(voice, voices_of[i]);
    }
}

TEST(its_eyes_show_its_curiosity)
{
    begin();
    fun_0c914380(PET, &pet);
    CHECK_INT(eyes_shown, 0);
    pet_record.curio = 1;
    fun_0c914380(PET, &pet);
    CHECK_INT(eyes_shown, 2);
    begin();
    pet_record.curio = 1;
    fun_0c9145a0(PET, &pet);
    CHECK_INT(eyes_shown, 2);
    pet.speed.x = 1.0F;
    fun_0c9145a0(PET, &pet);
    CHECK_NEAR(pet.accel.x, -0.2F, 1e-6F);
}
