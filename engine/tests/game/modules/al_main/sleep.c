/* modules/al_main/sleep.c: a Chao sleeps its tiredness off */
#include <stdlib.h>

static int number;

#include "check.h"

#define rand() number
#include "al_main/sleep.c"
#undef rand

#include "pet.h"

static void begin(int tired)
{
    pet_begin();
    PET->mode = 12;
    pet_record.sleep = tired;
    pet.limit = 10000;
}

/* steps of the behavior and of the Chao's own step, which counts too */
static void step(int steps)
{
    while (steps--) {
        pet_step(alife_sleep, 1);
        PET->tick++;
    }
}

TEST(only_a_bold_or_curious_one_sprawls)
{
    begin(1);
    alife_sleep(PET, &pet);
    CHECK_INT(pet.motion.id, MOTION_LIE_DOWN_SHY);
    CHECK_INT(voice, SE_SNORE);
    begin(1);
    pet_record.curio = 1;
    pet_record.agres = -5;
    alife_sleep(PET, &pet);
    CHECK_INT(pet.motion.id, MOTION_LIE_DOWN);
    begin(1);
    pet_record.agres = 1;
    alife_sleep(PET, &pet);
    CHECK_INT(pet.motion.id, MOTION_LIE_DOWN);
}

TEST(a_point_goes_every_fifty_one_steps)
{
    begin(3);
    step(51);
    CHECK_INT(pet_record.sleep, 3);
    step(1);
    CHECK_INT(pet_record.sleep, 2);
    CHECK_INT(PET->tick, 1);
    step(50);
    CHECK_INT(pet_record.sleep, 2);
    step(1);
    CHECK_INT(pet_record.sleep, 1);
}

TEST(rested_it_gets_up)
{
    begin(0);
    alife_sleep(PET, &pet); /* lies down and gets up in one step */
    CHECK_INT(voices, 2);
    CHECK_INT(voice, SE_GET_UP);
    CHECK_INT(pet.motion.id, MOTION_GET_UP);
    alife_sleep(PET, &pet);
    CHECK_INT(PET->mode, 12);
    pet.motion.flags |= MOTION_DONE;
    alife_sleep(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(pet.last_mode, 12);
    CHECK_INT(pet.mode_timer, 0);
}

TEST(it_snores_now_and_then)
{
    begin(100);
    pet.limit = 5;
    number = 0x7fff;
    pet_step(alife_sleep, 6);
    CHECK_INT(voices, 1);
    pet_step(alife_sleep, 1);
    CHECK_INT(voices, 2);
    CHECK_INT(pet.limit, SNORE_WAIT + 39);
    CHECK_INT(PET->timer, 1);
    pet_step(alife_sleep, 139);
    CHECK_INT(voices, 2);
    pet_step(alife_sleep, 1);
    CHECK_INT(voices, 3);
}

TEST(it_slows_and_shuts_its_eyes)
{
    begin(1);
    pet.speed.x = 2.0F;
    pet.speed.z = -1.0F;
    alife_sleep(PET, &pet);
    CHECK_NEAR(pet.accel.x, -0.4F, 1e-6F);
    CHECK_NEAR(pet.accel.z, 0.2F, 1e-6F);
    CHECK_INT(eyes_shown, 4);
}
