/* modules/al_race/race_rival.c: the rivals the Chao race makes */
#include <stdlib.h>

static unsigned seed = 1;

static int test_rand(void)
{
    seed = (seed * 1103515245) + 12345;
    return seed >> 16 & RAND_MAX;
}

#include "check.h"

#define rand test_rand
#include "al_race/race_rival.c"
#undef rand

#include "src/object/objects.h"

static int kind = -1;
static struct chao rival, source;
static int named_type, named_egg = -1, named_index;
static Bool no_room;

int race_get_kind(int *to)
{
    if (kind < 0) {
        return 0;
    }
    *to = kind;
    return 1;
}

void race_rival_name_by_type(Uint8 *name, int type, int index)
{
    named_type = type;
    named_index = index;
}

void race_rival_name_by_egg(Uint8 *name, int gold, int index)
{
    named_egg = gold;
    named_index = index;
}

int alife_chao_alloc(struct task *task, struct chao *record)
{
    CHECK_PTR(record, &rival);
    return !no_room;
}

static void set_source(int swim, int fly, int run, int power)
{
    source.type = CHAO_RUN;
    source.skills.swim = swim;
    source.skills.fly = fly;
    source.skills.run = run;
    source.skills.power = power;
    source.hp_max = 5000;
}

/* what holds for a rival of any mode */
static void check_rival(void)
{
    int i;

    CHECK_INT(rival.hp, rival.hp_max);
    CHECK(rival.h_pos >= -1.0F && rival.h_pos <= 1.0F);
    CHECK(rival.v_pos >= -1.0F && rival.v_pos <= 1.0F);
    CHECK(rival.growth >= 0.0F && rival.growth < 1.0F);
    CHECK_INT(rival.race_wins, 0);
    CHECK(rival.life > 0);
    CHECK(rival.kind >= -100 && rival.kind <= 100);
    CHECK(rival.charm < 200 && rival.breed < 200 && rival.hunger < 200);
    CHECK(rival.tedious < 200 && rival.sleep < 200);
    for (i = 0; i < CHAO_PARTS; i++) {
        CHECK(rival.parts[i] >= -1 && rival.parts[i] < 15);
    }
}

TEST(a_random_rival_is_middling)
{
    int i;

    for (i = 0; i < 2000; i++) {
        kind = i & 1 ? RACE_KIND_LAST : 0;
        race_rival_init(&rival, &source, RIVAL_RANDOM, 3);
        CHECK(rival.skills.swim >= (i & 1 ? 2000 : 1600));
        CHECK(rival.skills.swim < (i & 1 ? 2800 : 2400));
        CHECK(rival.skills.power >= (i & 1 ? 2000 : 1600));
        CHECK(rival.skills.power < (i & 1 ? 2800 : 2400));
        CHECK(rival.type != CHAO_CHILD && rival.type <= CHAO_POWER);
        CHECK_INT(named_type, rival.type);
        CHECK_INT(named_index, 3);
        CHECK(rival.hp < 10000);
        check_rival();
    }
}

TEST(with_no_source_any_mode_is_random)
{
    race_rival_init(&rival, NULL, RIVAL_GOLD_EGG, 0);
    CHECK(rival.skills.swim < 2400);
    CHECK_INT(rival.flags & CHAO_GOLD, 0);
    race_rival_init(&rival, NULL, RIVAL_RANDOM_2, 0);
    CHECK(rival.skills.swim < 2400);
}

TEST(a_varied_rival_is_within_a_hundredth)
{
    int i;

    set_source(1000, 5000, 9999, 0);
    for (i = 0; i < 2000; i++) {
        race_rival_init(&rival, &source, RIVAL_VARIED, 0);
        CHECK(rival.skills.swim >= 990 && rival.skills.swim <= 1010);
        CHECK(rival.skills.fly >= 4950 && rival.skills.fly <= 5050);
        CHECK(rival.skills.run >= 9900 && rival.skills.run <= 9999);
        CHECK_INT(rival.skills.power, 1); /* never none */
        CHECK(rival.hp >= 4950 && rival.hp <= 5050);
        CHECK_INT(rival.type, CHAO_RUN);
        check_rival();
    }
}

/* the type varied skills give */
static int type_of(int swim, int fly, int run, int power)
{
    set_source(swim, fly, run, power);
    race_rival_init(&rival, &source, RIVAL_VARIED, 0);
    CHECK_INT(named_type, rival.type);
    return rival.type;
}

TEST(a_rival_s_best_skill_makes_its_type)
{
    CHECK_INT(type_of(2000, 90, 90, 90), CHAO_SWIM);
    CHECK_INT(type_of(90, 2000, 90, 90), CHAO_FLY);
    CHECK_INT(type_of(90, 90, 2000, 90), CHAO_RUN);
    CHECK_INT(type_of(90, 90, 90, 2000), CHAO_POWER);
    CHECK_INT(type_of(90, 2000, 90, 1000), CHAO_FLY);
    /* none stands out, by 280 over the average */
    CHECK_INT(type_of(1350, 1000, 1000, 1000), CHAO_STANDARD);
    CHECK_INT(type_of(1500, 1000, 1000, 1000), CHAO_SWIM);
    /* and the weakest are children */
    CHECK_INT(type_of(90, 90, 600, 1), CHAO_CHILD);
    source.type = 0x80 | CHAO_CHILD; /* a child's rival is a child */
    source.skills.swim = 9000;
    race_rival_init(&rival, &source, RIVAL_VARIED, 0);
    CHECK_INT(rival.type, CHAO_CHILD);
}

TEST(an_egg_s_rivals_are_perfect)
{
    int mode, i;

    for (mode = RIVAL_BLACK_EGG; mode <= RIVAL_GOLD_EGG; mode++) {
        set_source(9000, 9000, 9000, 9000);
        source.type = CHAO_CHILD;
        race_rival_init(&rival, &source, mode, 5);
        CHECK_INT(rival.skills.swim, 9999);
        CHECK_INT(rival.skills.fly, 9999);
        CHECK_INT(rival.skills.run, 9999);
        CHECK_INT(rival.skills.power, 9999);
        for (i = 0; i < CHAO_PARTS; i++) {
            CHECK_INT(rival.parts[i], -1);
        }
        check_rival();
        if (mode == RIVAL_BLACK_EGG) {
            CHECK_INT(rival.flags, CHAO_BEGG);
            CHECK_INT(rival.type, CHAO_CHILD);
            CHECK_INT(rival.kind | rival.agres | rival.curio, 0);
            CHECK_INT(named_egg, -1);
            CHECK_STR((char *)rival.name, TEXT_1);
        } else {
            CHECK_INT(rival.flags,
                      CHAO_GROWTH_DUE |
                          (mode == RIVAL_GOLD_EGG ? CHAO_GOLD : CHAO_PAL));
            CHECK_INT(rival.type, CHAO_STANDARD);
            CHECK_INT(named_egg, mode == RIVAL_GOLD_EGG);
            CHECK_INT(named_index, 5);
        }
    }
    race_rival_init(&rival, &source, RIVAL_SILVER_EGG, 5);
    CHECK_INT(rival.sleep, 198);
    CHECK_INT(rival.unk_64, 198);
}

/* the seal comes twice as often as any other, for the cut to a whole number
 * takes the fractions on both sides of 0 to it */
TEST(half_its_parts_are_animals)
{
    int counts[16] = {0};
    int i, j;

    for (i = 0; i < 6000; i++) {
        race_rival_init(&rival, NULL, RIVAL_RANDOM, 0);
        for (j = 0; j < CHAO_PARTS; j++) {
            counts[rival.parts[j] + 1]++;
        }
    }
    CHECK_NEAR(counts[0], 42000 * 14 / 30, 600);
    CHECK_NEAR(counts[1], 42000 * 2 / 30, 250);
    CHECK_NEAR(counts[2], 42000 / 30, 200);
    CHECK_NEAR(counts[15], 42000 / 30, 200);
}

static void step(struct task *task)
{
}

TEST(a_race_s_chao_needs_a_task_and_room)
{
    world_begin();
    CHECK_PTR(race_create_chao(step, &rival), &MADE(0)->task);
    CHECK_PTR(MADE(0)->task.step, step);
    no_room = TRUE;
    CHECK_PTR(race_create_chao(step, &rival), NULL);
    /* the alloc freed it: the repair kills it no more */
    CHECK_LOG("");
    no_tasks = TRUE;
    CHECK_PTR(race_create_chao(step, &rival), NULL);
}
