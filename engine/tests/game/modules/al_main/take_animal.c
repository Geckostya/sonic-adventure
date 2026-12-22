/* modules/al_main/take_animal.c: a Chao takes an animal out of a player's
 * hands, and what the animal gives it */
#include <stdlib.h>

static int number;

#include "check.h"

#define rand() number
#include "al_main/take_animal.c"
#undef rand

#include "pet.h"

static struct alife_entry own, prey, other;
static struct task prey_task;
static struct task_work prey_work;
static struct task_motion prey_motion;
static Angle facing;

Angle alife_turn_to_target(struct task_work *work, struct alife_chao *chao)
{
    return facing;
}

void status_raise_like(struct task_work *work, struct alife_chao *chao,
                       int amount)
{
    say("like %d;", amount);
}

#define GIVES(name, what)                                                      \
    void name(struct task_work *work, struct alife_chao *chao, Uint8 kind)     \
    {                                                                          \
        say(what " %d;", kind);                                                \
    }
GIVES(status_give_parts, "parts")
GIVES(status_give_skills, "skills")
GIVES(status_add_minimal, "minimal")

void status_lean(struct task_work *work, struct alife_chao *chao, int kind)
{
    say("lean %d;", kind);
}

#define SPARKLES(name, what)                                                   \
    void name(NJS_POINT3 *pos)                                                 \
    {                                                                          \
        say(what " %.1f %.1f;", pos->x, pos->y);                               \
    }
SPARKLES(alife_sparkle_spiral_create, "spiral")
SPARKLES(alife_sparkle_gather_create, "gather")
SPARKLES(alife_sparkle_burst_create, "burst")

static void begin(void)
{
    pet_begin();
    pet_unit.task.extra = &own;
    prey_task.work = &prey_work;
    prey_task.motion = &prey_motion;
    prey_work.flags = CARRY_HELD;
    prey_work.tick = 5;
    prey.task = &prey_task;
    prey.kind = ALIFE_ANIMAL;
    own.flags = ENTRY_TOUCHING;
    own.hit_count = 1;
    own.hits[0] = &prey;
}

static void step(int steps)
{
    pet_step(alife_take_animal, steps);
}

static void taken(void)
{
    begin();
    CHECK_INT(alife_try_take_animal(PET, &pet), TRUE);
    step(2);
    CHECK_INT(PET->submode, TAKE_HOLD);
    world_log[0] = 0;
}

TEST(only_an_animal_in_a_player_s_hands_will_do)
{
    begin();
    prey_work.flags = 0;
    CHECK_INT(alife_try_take_animal(PET, &pet), FALSE);
    prey_work.flags = CARRY_HELD;
    prey.held = &other;
    CHECK_INT(alife_try_take_animal(PET, &pet), FALSE);
    prey.held = NULL;
    prey.kind = ALIFE_FRUIT;
    CHECK_INT(alife_try_take_animal(PET, &pet), FALSE);
    prey.kind = ALIFE_ANIMAL;
    prey_task.work = NULL;
    CHECK_INT(alife_try_take_animal(PET, &pet), FALSE);
    prey_task.work = &prey_work;
    own.hit_count = 0;
    CHECK_INT(alife_try_take_animal(PET, &pet), FALSE);
    own.hit_count = 1;
    CHECK_LOG("%s", "");
    CHECK_INT(alife_try_take_animal(PET, &pet), TRUE);
    CHECK_LOG("sound %d;like 2;", SE_GO_VOICE_A);
    CHECK_INT(PET->mode, MODE_TAKE_ANIMAL);
    CHECK_INT(alife_try_take_animal(PET, &pet), FALSE);
    PET->mode = MODE_IDLE;
    number = 0x4000;
    alife_try_take_animal(PET, &pet);
    CHECK_LOG("sound %d;like 2;", SE_GO_VOICE_B);
}

TEST(it_faces_the_animal_first)
{
    begin();
    alife_try_take_animal(PET, &pet);
    facing = TURN_SPEED;
    step(300);
    CHECK_INT(PET->submode, TAKE_GO);
    facing = TURN_SPEED - 1;
    /* past its wait it takes hold and is sent idle in the same step */
    step(1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_PTR(own.held, NULL);
    CHECK_PTR(prey.held, &own); /* and the animal stays taken */
}

TEST(what_it_goes_for_may_be_gone)
{
    begin();
    alife_try_take_animal(PET, &pet);
    step(1);
    prey.task = NULL;
    step(1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_PTR(own.held, NULL);
    begin();
    PET->mode = MODE_IDLE;
    PET->submode = 0;
    alife_try_take_animal(PET, &pet);
    step(1);
    own.flags = 0;
    step(1);
    CHECK_INT(PET->mode, MODE_IDLE);
}

TEST(it_holds_it_up_amid_sparkles)
{
    taken();
    PET->timer = 0;
    PET->ang.y = 0x8000;
    step(1);
    CHECK_VEC(prey_work.pos, -1.0F, 4.0F, 3.0F, 1e-5F);
    CHECK_INT(prey.flags & ENTRY_HELD, ENTRY_HELD);
    step(LOW_SPIRAL_STEP);
    CHECK_LOG("spiral 1.0 3.0;");
    step(HIGH_SPIRAL_STEP - LOW_SPIRAL_STEP);
    CHECK_LOG("spiral 1.5 5.0;");
    step(GATHER_STEP - HIGH_SPIRAL_STEP);
    CHECK_LOG("gather 1.0 5.0;sound %d;", SE_TAKE);
    CHECK_POPPED();
}

TEST(the_animal_gives_what_it_has)
{
    taken();
    pet_record.type = CHAO_STANDARD;
    PET->ang.y = 0x4000;
    PET->timer = TAKE_STEPS;
    step(1);
    CHECK_INT(PET->submode, TAKE_HOLD);
    step(1);
    CHECK_LOG("burst 1.0 5.0;sound %d;parts 5;skills 5;lean 5;minimal 5;",
              SE_CONFIRM);
    CHECK_VEC(prey_motion.speed, 0.0F, 0.7F, -0.3F, 1e-5F);
    CHECK_INT(prey.flags & ENTRY_HELD, 0);
    CHECK_PTR(own.held, NULL);
    CHECK_INT(pet.motion.id, MOTION_LET_GO);
    CHECK_POPPED();
    step(1);
    CHECK_INT(PET->submode, TAKE_LET_GO);
    pet.motion.flags = MOTION_ENDED;
    step(1);
    CHECK_LOG("sound %d;", SE_AFTER);
    CHECK_INT(pet.motion.id, MOTION_AFTER);
    pet.motion.flags = MOTION_ENDED;
    step(1);
    CHECK_INT(PET->mode, 13);
}

TEST(a_chaos_chao_takes_no_parts)
{
    taken();
    pet_record.type = CHAO_CHAOS;
    PET->timer = TAKE_STEPS + 1;
    step(1);
    CHECK_LOG("burst 1.0 5.0;sound %d;skills 5;lean 5;minimal 5;", SE_CONFIRM);
}

/* a known @bug, repaired in the port: the game gives kind 0x68 */
TEST(an_animal_gone_gives_nothing)
{
    taken();
    prey.task = NULL;
    PET->timer = TAKE_STEPS + 1;
    step(1);
    CHECK_LOG("burst 1.0 5.0;sound %d;", SE_CONFIRM);
}
