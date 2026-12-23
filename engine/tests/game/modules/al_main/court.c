/* modules/al_main/court.c: a Chao courts, and two make an egg */
#include <stdlib.h>

static int number = 0x4000;

#include "check.h"

#define rand() number
#include "al_main/court.c"
#undef rand

#include "pet.h"

static struct alife_entry own, partner_entry, *touching;
static struct chao partner_record, child;
static struct alife_chao partner;
static struct task partner_task, egg;
static struct task_work egg_work;
static int count;
static Bool no_room;

struct alife_entry *alife_entry_touching(struct task_work *work,
                                         struct alife_chao *chao, int kind)
{
    CHECK_INT(kind, ALIFE_HATCHED);
    return touching;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    CHECK_FLOAT(y, 12.0F);
    return -7.0F;
}

int alife_get_chao_count(void)
{
    return count;
}

struct chao *chao_find_empty(void)
{
    return no_room ? NULL : &child;
}

void chao_breed(struct chao *first, struct chao *second, struct chao *to)
{
    say("breed %d %d;", first == &pet_record,
        second == &partner_record ? 1
        : second == &pet_record   ? 2
                                  : 0);
}

struct task *alife_chao_create(struct chao *record)
{
    CHECK_INT(record->type, CHAO_EGG);
    egg.work = &egg_work;
    return &egg;
}

void chao_list_add(int garden, struct chao *chao)
{
    say("list %d;", garden);
}

static void begin(void)
{
    pet_begin();
    pet_unit.task.extra = &own;
    PET->mode = MODE_COURT;
    PET->submode = 0;
    PET->timer = 0;
    partner.record = &partner_record;
    partner_record.type = CHAO_STANDARD;
    partner_record.charm = 200;
    pet_record.type = CHAO_STANDARD;
    pet_record.breed = 77;
    pet_record.life = 60;
    partner_task.motion = (struct task_motion *)&partner;
    partner_entry.task = &partner_task;
    alife_garden = 2;
}

static void step(int steps)
{
    pet_step(alife_court, steps);
}

/* nine flowers, a squeak with each, then the call */
TEST(it_scatters_nine_flowers_and_calls)
{
    int i;

    begin();
    number = 0x7fff;
    step(2);
    CHECK_INT(voices, 0);
    step(25);
    CHECK_INT(voices, 1);
    CHECK_INT(made, 2);
    CHECK_NEAR(MADE(0)->body.work.pos.x, 11.0F, 1e-3F);
    CHECK_FLOAT(MADE(0)->body.work.pos.y, -7.0F);
    CHECK_INT(MADE(0)->body.work.tick, FLOWER_PLAIN);
    /* a known @bug: the way a flower faces is a step or two of 65536 */
    CHECK(MADE(0)->body.work.ang.y <= 2);
    for (i = 0; i < 8; i++) {
        CHECK_INT(PET->submode, 1);
        step(26);
    }
    CHECK_INT(voices, 9);
    CHECK_INT(PET->submode, 2);
    CHECK_INT(made, 11);
    CHECK_PTR(MADE(9)->task.step, calling_init);
    CHECK_VEC(MADE(9)->body.work.pos, 1.0F, 2.0F, 3.0F, 0.0F);
}

TEST(half_the_flowers_are_white)
{
    begin();
    number = 0x4001; /* just past the half */
    flower_create(PET, &pet);
    number = 0x4000;
    flower_create(PET, &pet);
    CHECK_INT(MADE(0)->body.work.tick, FLOWER_PLAIN);
    CHECK_INT(MADE(1)->body.work.tick, FLOWER_WHITE);
    no_tasks = TRUE;
    flower_create(PET, &pet);
    calling_create(PET, &pet);
}

TEST(a_partner_s_touch_leads_to_breeding)
{
    begin();
    PET->submode = 2;
    step(COURT_STEPS);
    CHECK_INT(PET->mode, MODE_COURT);
    touching = &partner_entry;
    alife_court(PET, &pet);
    CHECK_INT(PET->mode, MODE_BREED);
    CHECK_INT(pet_record.breed, 77);
    /* it doesn't keep whom it touched: alife_breed goes by its own held */
    CHECK_PTR(own.held, NULL);
}

TEST(with_no_partner_the_urge_passes)
{
    begin();
    PET->submode = 2;
    step(COURT_STEPS + 2);
    CHECK_INT(PET->submode, 3);
    CHECK_INT(pet_record.breed, 0);
    step(10);
    CHECK_INT(PET->mode, MODE_COURT);
    pet.motion.flags |= MOTION_ENDED;
    step(1);
    CHECK_INT(PET->mode, MODE_IDLE);
}

TEST(a_flower_grows_stays_and_fades)
{
    struct task *flower;
    int i;

    begin();
    flower_create(PET, &pet);
    flower = &MADE(0)->task;
    flower_step(flower);
    CHECK_FLOAT(flower->work->scl.x, 0.0F);
    for (i = 0; flower->work->submode == 1; i++) {
        CHECK(i < 30);
        flower_step(flower);
    }
    CHECK_FLOAT(flower->work->scl.x, 1.0F);
    for (i = 0; i < 100; i++) {
        flower_step(flower);
    }
    PET->mode = MODE_BREED;
    flower_step(flower);
    CHECK_INT(flower->work->submode, 2);
    PET->mode = MODE_IDLE;
    flower_step(flower);
    CHECK_LOG("%s", "");
    for (i = 0; world_log[0] == 0; i++) {
        CHECK(i < 60);
        flower_step(flower);
    }
    CHECK(i == 50 || i == 51);
    CHECK_LOG("kill;");
    CHECK_POPPED();
}

TEST(a_flower_outstays_no_hour)
{
    struct task *flower;
    int i;

    begin();
    flower_create(PET, &pet);
    flower = &MADE(0)->task;
    flower->work->submode = 2;
    for (i = 0; i <= COURT_STEPS; i++) {
        flower_step(flower);
        CHECK_INT(flower->work->submode, 2);
    }
    flower_step(flower);
    CHECK_INT(flower->work->submode, 3);
}

TEST(the_call_ends_with_the_courting)
{
    struct task *call;

    begin();
    calling_create(PET, &pet);
    call = &MADE(0)->task;
    call->step(call);
    CHECK_INT(stub_calls("alife_entry_add"), 1);
    call->step(call);
    CHECK_LOG("%s", "");
    PET->mode = MODE_BREED;
    call->step(call);
    CHECK_LOG("kill;");
    PET->mode = MODE_COURT;
    call->work->timer = COURT_STEPS + 1;
    call->step(call);
    CHECK_LOG("kill;");
    call->destructor(call);
    CHECK_INT(stub_calls("alife_entry_remove"), 1);
}

static void breed(void)
{
    begin();
    PET->mode = MODE_BREED;
    own.held = &partner_entry;
    number = 0;
}

TEST(two_make_an_egg)
{
    breed();
    PET->ang.y = 0x4000;
    alife_breed(PET, &pet);
    CHECK_LOG("breed 1 1;list 2;");
    CHECK_VEC(egg_work.pos, 1.0F, 2.0F, 0.0F, 1e-5F);
    CHECK_VEC(child.pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_INT(child.garden, 2);
    CHECK_INT(pet_record.breed, 0);
    CHECK_INT(pet_record.life, 10);
    CHECK_INT(PET->mode, MODE_IDLE);
}

TEST(breeding_may_take_the_last_of_its_life)
{
    breed();
    pet_record.life = 49;
    alife_breed(PET, &pet);
    CHECK_INT(pet_record.life, 0);
}

/* a full store of records costs the life and gives no egg */
TEST(with_no_record_free_the_life_is_lost)
{
    breed();
    no_room = TRUE;
    alife_breed(PET, &pet);
    CHECK_LOG("%s", "");
    CHECK_INT(pet_record.life, 10);
}

TEST(a_full_garden_breeds_none)
{
    breed();
    count = ALIFE_CHAO_FULL;
    alife_breed(PET, &pet);
    CHECK_LOG("%s", "");
    CHECK_INT(pet_record.life, 60);
    CHECK_INT(PET->mode, MODE_IDLE);
}

TEST(charm_and_skill_are_chances)
{
    breed();
    partner_record.charm = 100;
    number = 0x4000;
    alife_breed(PET, &pet);
    CHECK_LOG("%s", "");
    partner_record.charm = 101;
    alife_breed(PET, &pet); /* its skills give half a chance at the least */
    CHECK_LOG("%s", "");
    number = 0x3f00;
    alife_breed(PET, &pet);
    CHECK_LOG("breed 1 1;list 2;");
    number = 0x7000;
    partner_record.charm = 200;
    partner_record.skills.swim = partner_record.skills.run = 9999;
    alife_breed(PET, &pet);
    CHECK_LOG("breed 1 1;list 2;");
}

/* a child partner ends the breeding, yet the step goes on to the egg */
TEST(a_child_partner_still_makes_an_egg)
{
    breed();
    partner_record.type = CHAO_CHILD;
    alife_breed(PET, &pet);
    CHECK_LOG("breed 1 1;list 2;");
    CHECK_PTR(own.held, NULL);
}

/* a courting Chao drops what it held as it calls, and so breeds alone */
TEST(with_none_held_it_breeds_with_itself)
{
    breed();
    own.held = NULL;
    pet_record.charm = 200;
    alife_breed(PET, &pet);
    CHECK_LOG("breed 1 2;list 2;");
}

TEST(a_partner_goes_back_to_idling)
{
    begin();
    alife_partner(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
}
