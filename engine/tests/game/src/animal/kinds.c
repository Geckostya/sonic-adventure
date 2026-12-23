/* src/animal/kinds.c: each stage's animals */
#include <stdlib.h>

#include "check.h"

static int rolls[2], rolled;

static int test_rand(void)
{
    return rolls[rolled++ & 1];
}

#define rand test_rand
#include "animal/kinds.c"
#undef rand

static int stage_act;
static void (*created)(struct task *task);

Uint16 stage_get_stage_act(void)
{
    return (Uint16)stage_act;
}

struct task_work *animal_create(Float x, Float y, Float z,
                                void (*start)(struct task *task))
{
    CHECK_FLOAT(x, 1.0F);
    CHECK_FLOAT(y, 2.0F);
    CHECK_FLOAT(z, 3.0F);
    created = start;
    return NULL;
}

static void roll(int stage, int first, int second)
{
    stage_act = stage << 8 | 2;
    rolls[0] = first;
    rolls[1] = second;
    rolled = 0;
    created = NULL;
    animal_create_random(0, 1.0F, 2.0F, 3.0F);
}

TEST(a_tenth_of_the_rolls_are_rare)
{
    roll(STAGE_BEACH, 0, 0);
    CHECK(created == animal_start_koar);
    CHECK_INT(rolled, 1);
    roll(STAGE_BEACH, 3276, 0);
    CHECK(created == animal_start_koar);
    roll(STAGE_BEACH, 3277, 0);
    CHECK(created == animal_start_goma);
    CHECK_INT(rolled, 2);
}

TEST(the_rest_share_four_kinds)
{
    roll(STAGE_BEACH, 0x7fff, 0);
    CHECK(created == animal_start_goma);
    roll(STAGE_BEACH, 0x7fff, 8212);
    CHECK(created == animal_start_goma);
    roll(STAGE_BEACH, 0x7fff, 8213);
    CHECK(created == animal_start_pen);
    roll(STAGE_BEACH, 0x7fff, 16425);
    CHECK(created == animal_start_pen);
    roll(STAGE_BEACH, 0x7fff, 16426);
    CHECK(created == animal_start_rako);
    roll(STAGE_BEACH, 0x7fff, 24638);
    CHECK(created == animal_start_usa);
    /* never the rare one */
    roll(STAGE_BEACH, 0x7fff, 0x7fff);
    CHECK(created == animal_start_usa);
}

TEST(each_stage_has_its_own)
{
    static void (*const rare[STAGES])(struct task *task) = {
        animal_start_goma, animal_start_koar, animal_start_mogu,
        animal_start_koar, animal_start_koar, animal_start_mogu,
        animal_start_suka, animal_start_mogu, animal_start_mogu,
        animal_start_koar, animal_start_mogu, animal_start_goma,
        animal_start_suka};
    int stage;

    for (stage = 0; stage < STAGES; stage++) {
        stage_act = stage << 8 | 1;
        created = NULL;
        animal_create_rare(1.0F, 2.0F, 3.0F);
        CHECK(created == rare[stage]);
    }
}

TEST(every_kind_is_found_in_some_stage)
{
    int found[ANIMAL_KINDS] = {0};
    int stage, slot, kind;

    for (stage = 0; stage < STAGES; stage++) {
        for (slot = 0; slot < STAGE_KINDS; slot++) {
            kind = stage_kinds[stage][slot];
            CHECK(kind >= 0 && kind < ANIMAL_KINDS);
            found[kind]++;
        }
    }
    for (kind = 0; kind < ANIMAL_KINDS; kind++) {
        CHECK(found[kind] > 0);
    }
}
