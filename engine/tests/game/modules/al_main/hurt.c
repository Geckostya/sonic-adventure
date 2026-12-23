/* modules/al_main/hurt.c: a Chao is hit, falls and gets up */
#include <stdlib.h>

static int number;

#include "check.h"

#define rand() number
#include "al_main/hurt.c"
#undef rand

#include "pet.h"

static struct alife_entry own, toy;
static struct collision_work hitter;
static struct task hitter_task;
static struct task_work hitter_work;

void status_hurt(struct task_work *work, struct alife_chao *chao, int amount)
{
    say("hurt %d;", amount);
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    return (Sint16)from > step ? from - step : to;
}

static void begin(void)
{
    pet_begin();
    pet_unit.task.extra = &own;
    pet_collision.hit = &hitter;
    hitter.owner = &hitter_task;
    hitter_task.work = &hitter_work;
    place(&hitter_work.pos, -2.0F, 9.0F, -1.0F); /* 3 and 4 off */
    pet.hit_wait = HIT_WAIT;
    PET->flags = COLLISION_DAMAGED;
    pet_record.hp = 500;
    releases = 0;
}

TEST(a_hit_knocks_it_away)
{
    begin();
    CHECK_INT(alife_take_hit(PET, &pet), TRUE);
    CHECK_LOG("hurt 10;");
    CHECK_VEC(pet.speed, 0.72F, 1.2F, 0.96F, 1e-5F);
    CHECK_INT(PET->mode, MODE_HURT);
    CHECK_INT(PET->submode, HURT_START);
    CHECK_INT(pet.last_mode, 21);
    CHECK_INT(pet_record.hp, 300);
    CHECK_INT(releases, 1);
    CHECK_INT(pet.hit_wait, 0);
}

/* a known @bug: along an axis it's thrown towards +x, and not up */
TEST(a_hit_along_an_axis_throws_it_anyhow)
{
    begin();
    hitter_work.pos.x = 10.0F;
    hitter_work.pos.z = 3.0F;
    number = 0x2000;
    alife_take_hit(PET, &pet);
    CHECK_VEC(pet.speed, 1.2F, 0.0F, 1.2F, 1e-3F);
}

/* a known @bug, kept in the port: the wait answers TRUE as well */
TEST(it_can_t_be_hit_again_at_once)
{
    int i;

    begin();
    alife_take_hit(PET, &pet);
    PET->mode = 21;
    for (i = 0; i < HIT_WAIT; i++) {
        CHECK_INT(alife_take_hit(PET, &pet), TRUE);
        CHECK_INT(PET->mode, 21);
    }
    CHECK_INT(alife_take_hit(PET, &pet), TRUE);
    CHECK_INT(PET->mode, MODE_HURT);
    CHECK_INT(pet_record.hp, 100);
}

TEST(only_a_blow_hurts)
{
    begin();
    PET->flags = 0;
    pet.hit_wait = HIT_WAIT_MAX;
    CHECK_INT(alife_take_hit(PET, &pet), FALSE);
    CHECK_INT(pet.hit_wait, HIT_WAIT_MAX);
    own.flags = ENTRY_HIT;
    CHECK_INT(alife_take_hit(PET, &pet), TRUE);
}

TEST(its_health_stops_at_nothing)
{
    begin();
    pet_record.hp = HIT_HEALTH;
    alife_take_hit(PET, &pet);
    CHECK_INT(pet_record.hp, 0);
    begin();
    pet_record.hp = HIT_HEALTH - 1;
    alife_take_hit(PET, &pet);
    CHECK_INT(pet_record.hp, 0);
}

TEST(what_it_feels_goes_by_its_nature)
{
    begin();
    pet_record.fear = 150;
    alife_take_hit(PET, &pet);
    CHECK_INT(pet_record.fear, FEELING_MAX);
    begin();
    pet_record.agres = 1;
    alife_take_hit(PET, &pet);
    CHECK_INT(pet_record.anger, 100);
    begin();
    pet_record.kind = 1;
    pet_record.sorrow = 101;
    alife_take_hit(PET, &pet);
    CHECK_INT(pet_record.sorrow, FEELING_MAX);
    CHECK_INT(pet_record.anger, 100);
}

TEST(it_drops_what_it_held)
{
    begin();
    own.held = &toy;
    toy.held = &own;
    alife_take_hit(PET, &pet);
    CHECK_PTR(own.held, NULL);
    CHECK_PTR(toy.held, NULL);
    begin();
    own.held = &toy;
    toy.held = &toy; /* another holds it by now */
    alife_take_hit(PET, &pet);
    CHECK_PTR(own.held, NULL);
    CHECK_PTR(toy.held, &toy);
}

TEST(it_spins_down_lies_and_gets_up)
{
    begin();
    alife_take_hit(PET, &pet);
    PET->flags = 0;
    pet.speed.x = 1.0F;
    pet.accel.x = 0.0F;
    world_log[0] = 0;
    pet_step(alife_hurt, 1);
    CHECK_LOG("sound %d;", SE_CRY);
    CHECK_INT(pet.icon.kind, ICON_HURT);
    pet_step(alife_hurt, 3);
    CHECK_INT(pet.spin, 3 * HURT_SPIN);
    CHECK_FLOAT(pet.accel.x, 0.0F);
    PET->flags = CHAO_ON_GROUND;
    pet_step(alife_hurt, 1);
    CHECK_LOG("sound %d;", SE_THUD);
    CHECK_INT(pet.spin, 4 * HURT_SPIN);
    CHECK_NEAR(pet.accel.x, -0.3F, 1e-6F);
    pet_step(alife_hurt, 4);
    CHECK_INT(pet.spin, 0);
    pet_step(alife_hurt, 192);
    CHECK_INT(PET->submode, HURT_LIE);
    pet_step(alife_hurt, 1);
    CHECK_INT(PET->submode, HURT_GET_UP);
    pet.motion.flags = 0;
    pet_step(alife_hurt, 5);
    CHECK_INT(PET->mode, MODE_HURT);
    pet.motion.flags = MOTION_ENDED;
    pet_step(alife_hurt, 1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(pet.last_mode, MODE_HURT);
}

TEST(a_bold_one_cries_otherwise)
{
    begin();
    pet_record.agres = 1;
    alife_hurt(PET, &pet);
    CHECK_LOG("sound %d;", SE_CRY_BOLD);
}
