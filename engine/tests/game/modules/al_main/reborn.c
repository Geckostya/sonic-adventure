/* modules/al_main/reborn.c: the cocoon that ends a Chao's life */
#include "check.h"

#include "al_main/reborn.c"

#include "modules/al_main/pet.h"

static struct chao empty;
static Bool crowded, no_task;
static struct unit egg_unit;
static struct alife_chao egg_chao;
static struct chao *egg_record;
static int removed;

struct chao *chao_find_empty(void)
{
    return crowded ? NULL : &empty;
}

void chao_reborn(struct chao *chao)
{
    CHECK_PTR(chao, &pet_record);
    chao->type = CHAO_EGG;
    chao->generation++;
}

struct task *alife_chao_create(struct chao *record)
{
    egg_record = record;
    if (no_task) {
        return NULL;
    }
    unit_init(&egg_unit);
    egg_unit.task.motion = (struct task_motion *)&egg_chao;
    egg_unit.body.work.submode = 7;
    return &egg_unit.task;
}

void alife_chao_remove(struct task *task)
{
    CHECK_PTR(task, &pet_unit.task);
    removed++;
}

static int pass(int phase)
{
    int steps = 0;

    while (PET->submode == phase && !removed) {
        CHECK(steps++ < 5000);
        pet_step(alife_reincarnate, 1);
    }
    return steps;
}

static void begin(int like, int type, int hp)
{
    pet_begin();
    pet_record.type = type;
    pet_record.user_like = like;
    pet_record.hp = hp;
    pet_record.generation = 1;
    pet_record.reincarnations = 4;
    pet.flags = CHAO_SHAPE_SHOWN;
    empty.type = CHAO_NOTHING;
}

/* to the end of its days */
static void live_out(void)
{
    int phase;

    for (phase = 0; phase < 7; phase++) {
        pass(phase);
    }
    CHECK_INT(removed, 1);
    CHECK_INT(pet.flags & CHAO_SHAPE_SHOWN, 0);
    CHECK_INT(pet.record->reincarnations, 5);
}

TEST(its_time_in_the_cocoon)
{
    begin(61, CHAO_RUN, 1);
    CHECK_INT(pass(0), 1);
    CHECK_INT(pet.motion.id, 7);
    CHECK_INT(eyes_shown, 5);
    CHECK_INT(mouth_shown, 5);
    CHECK_INT(pass(1), 61);
    CHECK(pet.flags & CHAO_IN_COCOON);
    CHECK_INT(pet_record.reincarnations, 5);
    CHECK_INT(pet_shapes[0].levels, GUARD(3));
    CHECK_INT(pass(2), 21); /* 0.8 to the 21st is under 0.01 */
    CHECK_NEAR(pass(3), 960, 2);
    CHECK_INT(pass(4), 601);
    CHECK_NEAR(pass(5), 960, 2);
    CHECK_NEAR(pass(6), 11, 1);
}

/* the old record becomes the egg's, and the Chao fades with the empty one */
TEST(a_loved_chao_leaves_an_egg)
{
    begin(61, CHAO_RUN, 1);
    pass(0);
    pass(1);
    pass(2);
    pass(3);
    pass(4);
    CHECK_PTR(egg_record, &pet_record);
    CHECK_INT(pet_record.type, CHAO_EGG);
    CHECK_INT(pet_record.generation, 2);
    CHECK_PTR(pet.record, &empty);
    CHECK_INT(empty.type, CHAO_NOTHING);
    CHECK_INT(egg_chao.handling, HANDLING_REBORN);
    CHECK_INT(egg_unit.body.work.submode, 0);
    CHECK_INT(egg_chao.flags, 0x40);
    CHECK_VEC(egg_unit.body.work.pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_VEC(pet_record.pos, 1.0F, 2.0F, 3.0F, 0.0F);
    pass(5);
    CHECK_INT(egg_chao.flags, 0x40);
    pass(6);
    CHECK_INT(removed, 1);
    CHECK_INT(egg_chao.flags, 0); /* the egg is let go */
    CHECK_INT(egg_unit.body.work.submode, 1);
}

TEST(an_unloved_chao_leaves_nothing)
{
    begin(60, CHAO_RUN, 1);
    live_out();
    CHECK_PTR(egg_record, NULL);
    CHECK_PTR(pet.record, &pet_record);
}

TEST(a_chaos_chao_leaves_nothing)
{
    begin(100, CHAO_CHAOS, 1);
    live_out();
    CHECK_PTR(egg_record, NULL);
}

TEST(a_starved_chao_leaves_nothing)
{
    begin(100, CHAO_RUN, 0);
    live_out();
    CHECK_PTR(egg_record, NULL);
}

TEST(with_no_empty_record_it_leaves_nothing)
{
    crowded = TRUE;
    begin(100, CHAO_RUN, 1);
    live_out();
    CHECK_INT(pet_record.type, CHAO_RUN);
    CHECK_INT(pet_record.generation, 1);
}

/* the egg's record is made and waits for the garden's next visit */
TEST(an_egg_with_no_task_is_still_on_record)
{
    no_task = TRUE;
    begin(100, CHAO_RUN, 1);
    live_out();
    CHECK_INT(pet_record.type, CHAO_EGG);
    CHECK_PTR(pet.record, &empty);
}
