/* modules/al_main/follow.c: a Chao follows player 0 with a trick it learned */
#include <stdlib.h>

static int number;

#include "check.h"

#define rand() number
#include "al_main/follow.c"
#undef rand

#include "pet.h"

static Float far2; /* the square of the way to the player */

Angle alife_turn_to_target(struct task_work *work, struct alife_chao *chao)
{
    CHECK_INT(chao->turn_speed, 0x400);
    return 0;
}

Float alife_target_distance2(struct task_work *work, struct alife_chao *chao)
{
    CHECK_FLOAT(chao->target.x, 50.0F);
    return far2;
}

Bool status_require_minimal(struct alife_chao *chao, int kind)
{
    minimal_asked = kind;
    return !untaught;
}

static pet_behavior *const follows[] = {fun_0c913280, fun_0c9134c0,
                                        fun_0c9136e0};
static const int tricks[] = {8, 11, 1};
static const int motions[] = {142, 127, 132};
static const int least[] = {180, 180, 280};
static const Float reach2[] = {100.0F, 100.0F, 64.0F};

static void begin(void)
{
    pet_begin();
    PET->mode = 30;
    PET->submode = 0;
    PET->timer = 0;
    place(&PLAYER(0)->pos, 50.0F, 0.0F, 0.0F);
    player_work[0] = PLAYER(0);
    alife_character = 3;
    memset(&pet_record, 0, sizeof pet_record);
    pet_record.likes[3].like = FOND_LIKE;
    pet.sound_timer = 0;
    far2 = 25.0F;
    number = 0;
}

TEST(each_needs_its_trick)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        untaught = TRUE;
        pet.motion.id = 0;
        follows[i](PET, &pet);
        CHECK_INT(minimal_asked, tricks[i]);
        CHECK_INT(PET->submode, 0);
        CHECK_INT(pet.motion.id, 0);
        untaught = FALSE;
        follows[i](PET, &pet);
        CHECK_INT(PET->submode, 1);
        CHECK_INT(pet.motion.id, motions[i]);
        CHECK_INT(pet.limit, least[i]);
    }
}

/* one that isn't fond of him waits in the mode, trying again each step */
TEST(the_last_needs_fondness_too)
{
    begin();
    pet_record.likes[3].like = FOND_LIKE - 1;
    pet_step(fun_0c9136e0, 1000);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(PET->mode, 30);
}

TEST(it_ends_with_a_motion_past_its_limit)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        pet.motion.flags = MOTION_DONE;
        pet_step(follows[i], least[i] + 1);
        CHECK_INT(PET->mode, 30);
        pet.motion.flags = 0;
        pet_step(follows[i], 1);
        CHECK_INT(PET->mode, 30);
        pet.motion.flags = MOTION_DONE;
        pet_step(follows[i], 1);
        CHECK_INT(PET->mode, MODE_IDLE);
    }
}

TEST(a_player_who_walks_off_loses_it)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        far2 = reach2[i] + 1.0F;
        pet_step(follows[i], 121);
        CHECK_INT(PET->mode, 30);
        far2 = reach2[i];
        pet_step(follows[i], 1);
        CHECK_INT(PET->mode, 30);
        far2 = reach2[i] + 1.0F;
        pet_step(follows[i], 1);
        CHECK_INT(PET->mode, MODE_IDLE);
    }
}

TEST(it_chatters_in_two_voices_but_for_the_last)
{
    static const int waits[] = {32, 22};
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        pet_step(follows[i], waits[i] - 1);
        CHECK_INT(voices, 0);
        pet_step(follows[i], 1);
        CHECK_INT(voices, 1);
        CHECK_INT(voice, SE_CHATTER_2);
        number = 0x4001;
        pet_step(follows[i], waits[i]);
        CHECK_INT(voices, 2);
        CHECK_INT(voice, SE_CHATTER);
    }
    begin();
    pet_step(fun_0c9136e0, 200);
    CHECK_INT(voices, 0);
}

TEST(it_walks_the_way_it_faces_until_close)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        PET->ang.y = 0x4000;
        pet.speed.x = 0.1F;
        pet.speed.z = 0.0F;
        follows[i](PET, &pet);
        CHECK_NEAR(pet.accel.x, -0.01F, 1e-5F);
        CHECK_NEAR(pet.accel.z, -0.023F, 1e-5F);
        pet.accel.x = 9.0F;
        far2 = 3.0F;
        follows[i](PET, &pet);
        CHECK_FLOAT(pet.accel.x, 9.0F);
    }
}
