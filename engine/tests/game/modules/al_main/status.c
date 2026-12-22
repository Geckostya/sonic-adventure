/* modules/al_main/status.c: how time, fruit and animals change a Chao, over
 * the game's own lists of Chao */
#include <stdlib.h>

static int randoms[8];
static int random_next, random_count;

/* the scripted numbers in order, then the last again */
static int test_rand(void)
{
    int value = randoms[random_next];

    if (random_next < random_count - 1) {
        random_next++;
    }
    return value;
}

#include "check.h"

#define rand test_rand
#include "al_main/status.c"
#include "chao/chao.c"
#undef rand

#include "src/smoke/smoke.h"

Sint32 alife_garden;
Sint32 alife_character;
static struct alife_chao garden_chao;
static struct task garden_task;
static struct task_work garden_work;
static struct chao *chao; /* the Chao under test */
static int blends;

void alife_shape_blend(struct task_work *work, struct alife_chao *of)
{
    CHECK_PTR(of, &garden_chao);
    blends++;
}

static void draw_numbers(int count, const Float *numbers)
{
    int i;

    for (i = 0; i < count; i++) {
        randoms[i] = (int)(numbers[i] * RAND_MAX);
    }
    random_count = count;
    random_next = 0;
}

/* a Chao of a type in a garden, listed */
static struct chao *add(int type, int garden)
{
    struct chao *made = chao_find_empty();

    CHECK(made != NULL);
    made->type = type;
    made->garden = garden;
    chao_list_add(garden, made);
    return made;
}

/* one Chao, shown in the garden the player stands in */
static void begin(int type)
{
    static Bool booted;

    if (!booted) {
        smoke_boot();
        booted = TRUE;
    }
    memset(garden_lists, 0, sizeof garden_lists);
    chao_reset();
    chao = add(type, GARDEN_EGG_CARRIER);
    alife_garden = GARDEN_EGG_CARRIER;
    garden_chao.record = chao;
    garden_chao.task = &garden_task;
    garden_task.work = &garden_work;
    garden_task.motion = (struct task_motion *)&garden_chao;
}

/* the player elsewhere */
static void begin_away(int type)
{
    begin(type);
    alife_garden = GARDEN_MYSTIC_RUINS;
}

/* one step in which a timer ticks, and no other does */
static void tick(Uint16 *count, int limit)
{
    emotion_count = life_count = growth_count = age_count = old_count = 0;
    breed_count = sleep_count = hunger_count = tedious_count = 0;
    *count = limit + 1;
    status_step();
}

TEST(a_timer_ticks_for_one_step_in_its_limit_and_two)
{
    int steps, last = 0, ticks = 0;

    for (steps = 1; steps <= 5 * (EMOTION_LIMIT + 2); steps++) {
        status_timers_step();
        if (emotion_tick) {
            CHECK_INT(steps - last, EMOTION_LIMIT + 2);
            last = steps;
            ticks++;
        }
    }
    CHECK_INT(ticks, 5);
}

TEST(each_timer_keeps_its_own_time)
{
    static Uint16 *const ticks[] = {&emotion_tick, &life_tick,   &growth_tick,
                                    &age_tick,     &old_tick,    &breed_tick,
                                    &sleep_tick,   &hunger_tick, &tedious_tick};
    static const int limits[] = {300,  5400,  3000, 2700, 3600,
                                 7200, 12000, 540,  60};
    int counts[9] = {0};
    int steps, i;

    for (steps = 0; steps < 72000; steps++) {
        status_timers_step();
        for (i = 0; i < 9; i++) {
            counts[i] += *ticks[i];
        }
    }
    for (i = 0; i < 9; i++) {
        CHECK_INT(counts[i], 72000 / (limits[i] + 2));
    }
}

TEST(a_like_rises_and_falls_within_a_hundred)
{
    int i;

    begin(CHAO_STANDARD);
    alife_character = 2;
    for (i = 0; i < 40; i++) {
        status_raise_like(&garden_work, &garden_chao, 3);
    }
    CHECK_INT(chao->likes[2].like, 100);
    CHECK_INT(chao->user_like, 100);
    CHECK_INT(chao->likes[2].raised, 40);
    CHECK_INT(chao->like_changes, 40);
    CHECK_INT(chao->likes[1].like, 0);
    chao->life = 5;
    chao->pleasure = 90;
    status_hurt(&garden_work, &garden_chao, 10);
    CHECK_INT(chao->likes[2].like, 90);
    CHECK_INT(chao->user_like, 90);
    CHECK_INT(chao->life, 4);
    CHECK_INT(chao->pleasure, 0);
    for (i = 0; i < 40; i++) {
        status_hurt(&garden_work, &garden_chao, 10);
    }
    CHECK_INT(chao->likes[2].like, -100);
    CHECK_INT(chao->user_like, -100);
    CHECK_INT(chao->life, 0);
}

TEST(its_counts_of_likes_stop)
{
    begin(CHAO_STANDARD);
    chao->likes[0].raised = 199;
    chao->like_changes = 9998;
    status_raise_like(&garden_work, &garden_chao, 1);
    status_raise_like(&garden_work, &garden_chao, 1);
    CHECK_INT(chao->likes[0].raised, 200);
    CHECK_INT(chao->like_changes, 9999);
    status_hurt(&garden_work, &garden_chao, 1);
    CHECK_INT(chao->like_changes, 9999);
}

TEST(life_runs_down_faster_with_age)
{
    begin(CHAO_SWIM);
    chao->life = 100;
    chao->old = 0;
    tick(&life_count, LIFE_LIMIT);
    CHECK_INT(chao->life, 99);
    CHECK_INT(chao->old, 1);
    chao->old = 199;
    tick(&life_count, LIFE_LIMIT);
    CHECK_INT(chao->life, 98);
    tick(&life_count, LIFE_LIMIT);
    CHECK_INT(chao->life, 96);
    CHECK_INT(chao->old, 201);
}

TEST(a_child_and_a_chaos_chao_dont_age)
{
    static const int types[] = {CHAO_CHILD, CHAO_CHAOS, CHAO_EGG};
    int i;

    for (i = 0; i < 3; i++) {
        begin_away(types[i]);
        chao->life = 0;
        tick(&life_count, LIFE_LIMIT);
        CHECK_INT(chao->type, types[i]);
        CHECK_INT(chao->life, 0);
        CHECK_INT(chao->old, 0);
    }
}

TEST(in_its_garden_a_spent_chao_waits_for_the_garden)
{
    begin(CHAO_RUN);
    chao->life = 0;
    tick(&life_count, LIFE_LIMIT);
    CHECK_INT(chao->type, CHAO_RUN);
    CHECK_INT(chao->life, 0);
    CHECK_PTR(chao_get_list(GARDEN_EGG_CARRIER)->chao, chao);
}

TEST(away_from_the_player_an_unloved_chao_dies)
{
    begin_away(CHAO_RUN);
    chao->life = 1;
    chao->user_like = 80;
    tick(&life_count, LIFE_LIMIT);
    CHECK_INT(chao->type, CHAO_RUN); /* the last of its life */
    CHECK_INT(chao->life, 0);
    tick(&life_count, LIFE_LIMIT);
    CHECK_INT(chao->type, CHAO_NOTHING);
}

/* the stores after chao_reborn overwrite the new egg's life with 0 */
TEST(a_loved_chao_is_reborn_with_no_life)
{
    begin_away(CHAO_RUN);
    chao->life = 0;
    chao->old = 700;
    chao->user_like = 81;
    chao->generation = 1;
    tick(&life_count, LIFE_LIMIT);
    CHECK_INT(chao->type, CHAO_EGG);
    CHECK_INT(chao->generation, 2);
    CHECK_INT(chao->life, 0);
    CHECK_INT(chao->old, 1);
}

/* the list's remove clears the node's next, and the step goes on from it: a
 * death ends the step for every Chao after it in the garden's list */
TEST(a_death_skips_the_chao_listed_after)
{
    struct chao *second, *third, *other;

    begin_away(CHAO_RUN);
    chao->life = 50;
    second = add(CHAO_FLY, GARDEN_EGG_CARRIER);
    third = add(CHAO_FLY, GARDEN_EGG_CARRIER);
    other = add(CHAO_FLY, GARDEN_STATION_SQUARE);
    second->life = 0;
    third->life = other->life = 50;
    tick(&life_count, LIFE_LIMIT);
    CHECK_INT(second->type, CHAO_NOTHING);
    CHECK_INT(other->life, 49);
    CHECK_INT(third->life, 49); /* the last listed is the first */
    CHECK_INT(chao->life, 50);
}

TEST(feelings_fade_at_a_pace_its_nature_sets)
{
    begin(CHAO_CHILD);
    chao->pleasure = chao->anger = chao->sorrow = chao->fear = 100;
    chao->unk_6b = 3;
    tick(&emotion_count, EMOTION_LIMIT);
    CHECK_INT(chao->pleasure, 95);
    CHECK_INT(chao->anger, 97); /* 5 - 100 / 40 */
    CHECK_INT(chao->sorrow, 97);
    CHECK_INT(chao->fear, 97);
    CHECK_INT(chao->unk_6b, 0);
    /* the wildest never calms, nor the timid's fear nor the dull's sorrow */
    chao->agres = 100;
    chao->curio = -100;
    tick(&emotion_count, EMOTION_LIMIT);
    CHECK_INT(chao->anger, 97);
    CHECK_INT(chao->fear, 92);
    CHECK_INT(chao->sorrow, 97);
    chao->agres = -100;
    chao->curio = 100;
    tick(&emotion_count, EMOTION_LIMIT);
    CHECK_INT(chao->anger, 92);
    CHECK_INT(chao->fear, 92);
    CHECK_INT(chao->sorrow, 92);
}

TEST(no_feeling_falls_below_none)
{
    int i;

    begin(CHAO_CHILD);
    chao->pleasure = 7;
    chao->anger = chao->sorrow = chao->fear = 2;
    for (i = 0; i < 3; i++) {
        tick(&emotion_count, EMOTION_LIMIT);
    }
    CHECK_INT(chao->pleasure, 0);
    CHECK_INT(chao->anger, 0);
    CHECK_INT(chao->sorrow, 0);
    CHECK_INT(chao->fear, 0);
}

/* a count of 0 falls to 255 (a known @bug) */
TEST(a_character_it_never_liked_counts_255_times)
{
    begin(CHAO_CHILD);
    chao->likes[1].raised = 10;
    chao->likes[2].raised = 50;
    tick(&emotion_count, EMOTION_LIMIT);
    CHECK_INT(chao->likes[0].raised, 255);
    CHECK_INT(chao->likes[1].raised, 10);
    CHECK_INT(chao->likes[2].raised, 49);
}

TEST(a_child_away_grows_up_in_its_time)
{
    int ticks;

    begin_away(CHAO_CHILD);
    chao->h_pos = 1.0F;
    for (ticks = 0; chao->type == CHAO_CHILD; ticks++) {
        CHECK(ticks < 200);
        tick(&growth_count, GROWTH_LIMIT);
    }
    CHECK_NEAR(ticks, 126, 1); /* past 1 at 0.008 a tick */
    CHECK_INT(chao->type, CHAO_RUN);
    CHECK_NEAR(chao->growth, 0.1F, 1e-3F);
    CHECK_NEAR(chao->h_pos, 0.1F, 1e-6F);
    CHECK(chao->flags & CHAO_GROWTH_DUE);
    tick(&growth_count, GROWTH_LIMIT);
    CHECK_NEAR(chao->growth, 0.1048F, 1e-3F);
    chao->growth = 1.499F;
    tick(&growth_count, GROWTH_LIMIT);
    CHECK_FLOAT(chao->growth, 1.5F);
}

TEST(one_by_the_player_grows_as_the_garden_says)
{
    begin(CHAO_CHILD);
    chao->growth = 1.2F;
    tick(&growth_count, GROWTH_LIMIT);
    CHECK_FLOAT(chao->growth, 1.2F);
    CHECK_INT(chao->type, CHAO_CHILD);
    CHECK(chao->flags & CHAO_GROWTH_DUE);
}

TEST(sleep_and_age_go_on_anywhere_and_hunger_only_by_the_player)
{
    begin(CHAO_CHILD);
    tick(&age_count, AGE_LIMIT);
    tick(&sleep_count, SLEEP_LIMIT);
    tick(&hunger_count, HUNGER_LIMIT);
    tick(&tedious_count, TEDIOUS_LIMIT);
    CHECK_INT(chao->age, 1);
    CHECK_INT(chao->sleep, 5);
    CHECK_INT(chao->hunger, 1);
    CHECK_INT(chao->tedious, 1);
    alife_garden = GARDEN_MYSTIC_RUINS;
    tick(&age_count, AGE_LIMIT);
    tick(&sleep_count, SLEEP_LIMIT);
    tick(&hunger_count, HUNGER_LIMIT);
    tick(&tedious_count, TEDIOUS_LIMIT);
    CHECK_INT(chao->age, 2);
    CHECK_INT(chao->sleep, 10);
    CHECK_INT(chao->hunger, 1);
    CHECK_INT(chao->tedious, 1);
}

TEST(needs_stop_at_two_hundred)
{
    begin(CHAO_STANDARD);
    chao->hunger = chao->tedious = 200;
    chao->sleep = 199;
    chao->unk_64 = 200;
    tick(&sleep_count, SLEEP_LIMIT);
    tick(&hunger_count, HUNGER_LIMIT);
    tick(&tedious_count, TEDIOUS_LIMIT);
    CHECK_INT(chao->sleep, 200);
    CHECK_INT(chao->hunger, 200);
    CHECK_INT(chao->tedious, 200);
}

/* a garden of two to seven, away from the player, may find an egg. the
 * number of eggs its list gained */
static struct chao *egg;

static int eggs_after(int chao_in_garden, Float chance)
{
    int i;
    Float numbers[] = {0.0F, 0.0F};
    struct chao_node *head;

    begin_away(CHAO_STANDARD);
    for (i = 1; i < chao_in_garden; i++) {
        add(CHAO_CHILD, GARDEN_EGG_CARRIER);
    }
    numbers[0] = chance;
    draw_numbers(2, numbers);
    chao->breed = 199;
    head = chao_get_list(GARDEN_EGG_CARRIER);
    tick(&breed_count, BREED_LIMIT);
    CHECK_INT(chao->breed, 200);
    if (chao_get_list(GARDEN_EGG_CARRIER) == head) {
        return 0;
    }
    CHECK_PTR(chao_get_list(GARDEN_EGG_CARRIER)->next, head);
    egg = chao_get_list(GARDEN_EGG_CARRIER)->chao;
    CHECK_INT(egg->type, CHAO_EGG);
    return 1;
}

TEST(a_ready_chao_may_leave_an_egg_when_unseen)
{
    CHECK_INT(eggs_after(2, 0.05F), 1);
    CHECK_INT(eggs_after(7, 0.05F), 1);
    CHECK_INT(eggs_after(1, 0.05F), 0);
    CHECK_INT(eggs_after(8, 0.05F), 0);
    CHECK_INT(eggs_after(2, 0.15F), 0);
}

/* the egg joins the garden's list, but its record keeps the garden it had
 * while empty, here the first. the records, not the lists, are saved */
TEST(the_egg_s_record_doesn_t_know_its_garden)
{
    CHECK_INT(eggs_after(2, 0.05F), 1);
    CHECK_INT(egg->garden, GARDEN_STATION_SQUARE);
    CHECK_INT(chao_count(GARDEN_EGG_CARRIER), 2);
    CHECK_INT(chao_count(GARDEN_STATION_SQUARE), 1);
}

TEST(breeding_comes_on_by_six_a_tick)
{
    begin(CHAO_STANDARD);
    tick(&breed_count, BREED_LIMIT);
    CHECK_INT(chao->breed, 6);
    chao->unk_65 = 200;
    tick(&breed_count, BREED_LIMIT);
    CHECK_INT(chao->breed, 9);
    chao->type = CHAO_CHILD;
    tick(&breed_count, BREED_LIMIT);
    CHECK_INT(chao->breed, 9);
}

static int evolved(Float h_pos, Float v_pos)
{
    int type;

    chao->type = CHAO_CHILD;
    chao->growth = 1.0F;
    chao->h_pos = h_pos;
    chao->v_pos = v_pos;
    status_evolve_record(chao);
    type = chao->type;
    /* the garden's own does the same */
    chao->type = CHAO_CHILD;
    chao->growth = 1.0F;
    chao->h_pos = h_pos;
    chao->v_pos = v_pos;
    status_evolve(&garden_work, &garden_chao);
    CHECK_INT(chao->type, type);
    CHECK_FLOAT(garden_chao.h_pos, chao->h_pos);
    CHECK_FLOAT(garden_chao.v_pos, chao->v_pos);
    CHECK_FLOAT(garden_chao.growth, chao->growth);
    CHECK_FLOAT(chao->growth, 0.1F);
    CHECK_FLOAT(chao->h_pos, h_pos * 0.1F);
    return type;
}

TEST(the_way_it_leans_sets_its_type)
{
    begin(CHAO_CHILD);
    CHECK_INT(evolved(0.0F, 0.0F), CHAO_STANDARD);
    CHECK_INT(evolved(0.29F, -0.29F), CHAO_STANDARD);
    CHECK_INT(evolved(0.3F, 0.0F), CHAO_RUN);
    CHECK_INT(evolved(-0.3F, 0.0F), CHAO_POWER);
    CHECK_INT(evolved(0.0F, 0.3F), CHAO_FLY);
    CHECK_INT(evolved(0.0F, -0.3F), CHAO_SWIM);
    /* the diagonals */
    CHECK_INT(evolved(1.0F, 1.0F), CHAO_RUN);
    CHECK_INT(evolved(1.0F, -1.0F), CHAO_RUN);
    CHECK_INT(evolved(-1.0F, 1.0F), CHAO_FLY);
    CHECK_INT(evolved(-1.0F, -1.0F), CHAO_SWIM);
}

TEST(a_chaos_chao_takes_every_animal_love_and_two_lives)
{
    begin(CHAO_CHILD);
    chao->minimal = MINIMAL_ALL;
    chao->user_like = 91;
    chao->generation = 2;
    CHECK_INT(evolved(0.1F, 0.1F), CHAO_CHAOS);
    CHECK_INT(evolved(0.5F, 0.1F), CHAO_RUN);
    chao->user_like = 90;
    CHECK_INT(evolved(0.1F, 0.1F), CHAO_STANDARD);
    chao->user_like = 91;
    chao->generation = 1;
    CHECK_INT(evolved(0.1F, 0.1F), CHAO_STANDARD);
    chao->generation = 2;
    chao->minimal = MINIMAL_ALL & ~MINIMAL_BIT(ANIMAL_ZOU);
    CHECK_INT(evolved(0.1F, 0.1F), CHAO_STANDARD);
}

TEST(an_animals_bit_is_its_own)
{
    int kind, other;

    begin(CHAO_CHILD);
    for (kind = 0; kind < ANIMAL_KINDS; kind++) {
        chao->minimal = 0;
        status_add_minimal(&garden_work, &garden_chao, kind);
        for (other = 0; other < ANIMAL_KINDS; other++) {
            CHECK_INT(status_in_minimal(&garden_chao, other), other == kind);
        }
    }
    for (kind = 0; kind < ANIMAL_KINDS; kind++) {
        status_add_minimal(&garden_work, &garden_chao, kind);
    }
    CHECK_INT(chao->minimal, MINIMAL_ALL);
}

TEST(a_trick_it_never_learned_bores_it)
{
    begin(CHAO_CHILD);
    chao->minimal = MINIMAL_BIT(3);
    garden_work.mode = 9;
    garden_work.submode = 2;
    CHECK_INT(status_require_minimal(&garden_chao, 3), TRUE);
    CHECK_INT(garden_work.mode, 9);
    CHECK_INT(chao->tedious, 0);
    CHECK_INT(status_require_minimal(&garden_chao, 4), FALSE);
    CHECK_INT(garden_work.mode, MODE_IDLE);
    CHECK_INT(garden_work.submode, 0);
    CHECK_INT(chao->tedious, 20);
    chao->tedious = 190;
    status_require_minimal(&garden_chao, 4);
    CHECK_INT(chao->tedious, 200);
}

TEST(any_fruit_fills_pleases_and_grows_it)
{
    begin(CHAO_CHILD);
    chao->hunger = 120;
    status_eat_fruit(&garden_work, &garden_chao, 0);
    CHECK_INT(chao->hunger, 70);
    CHECK_INT(chao->sleep, 50);
    CHECK_INT(chao->pleasure, 40);
    CHECK_INT(chao->life, 5);
    CHECK_INT(chao->user_like, 3);
    CHECK_FLOAT(garden_chao.growth, 0.03F);
    CHECK_INT(blends, 1);
    chao->type = CHAO_FLY;
    chao->hunger = 50;
    chao->sleep = chao->pleasure = 199;
    status_eat_fruit(&garden_work, &garden_chao, 0);
    CHECK_INT(chao->hunger, 0);
    CHECK_INT(chao->sleep, 200);
    CHECK_INT(chao->pleasure, 200);
    CHECK_FLOAT(garden_chao.growth, 0.03F + 0.016F);
}

TEST(each_fruit_has_its_own_gift)
{
    begin(CHAO_CHILD);
    chao->hp = 100;
    chao->hp_max = 200;
    status_eat_fruit(&garden_work, &garden_chao, 1);
    CHECK_INT(chao->hp_max, 320);
    CHECK_INT(chao->hp, 320);
    CHECK_INT(chao->breed, 200);
    status_eat_fruit(&garden_work, &garden_chao, 2);
    CHECK_INT(chao->skills.power, 20);
    CHECK_INT(chao->hp_max, 360);
    CHECK_INT(chao->hp, 360); /* held to its most */
    status_eat_fruit(&garden_work, &garden_chao, 3);
    CHECK_INT(chao->skills.swim, 20);
    status_eat_fruit(&garden_work, &garden_chao, 4);
    CHECK_INT(chao->skills.run, 20);
    status_eat_fruit(&garden_work, &garden_chao, 5);
    CHECK_INT(chao->skills.fly, 20);
    CHECK_INT(chao->hp_max, 480);
    status_eat_fruit(&garden_work, &garden_chao, 6);
    CHECK_INT(chao->skills.swim, 40);
    CHECK_INT(chao->skills.fly, 40);
    CHECK_INT(chao->skills.run, 40);
    CHECK_INT(chao->skills.power, 40);
    CHECK_INT(chao->hp_max, 560);
    status_eat_fruit(&garden_work, &garden_chao, 7);
    CHECK_INT(garden_chao.unk_0e8, 3600);
    chao->agres = 90;
    status_eat_fruit(&garden_work, &garden_chao, 8);
    CHECK_INT(chao->agres, 100);
    CHECK_INT(chao->anger, 200);
    chao->sleep = 0;
    status_eat_fruit(&garden_work, &garden_chao, 9);
    CHECK_INT(chao->sleep, 150);
    CHECK_INT(chao->fear, 200);
    CHECK_INT(chao->sorrow, 200);
    chao->hp = 10;
    status_eat_fruit(&garden_work, &garden_chao, 10);
    CHECK_INT(chao->hp, 50);
    CHECK_INT(chao->hp_max, 600);
}

TEST(what_it_has_is_held_to_its_most)
{
    begin(CHAO_CHILD);
    chao->life = chao->skills.swim = chao->skills.fly = 10000;
    chao->skills.run = chao->skills.power = chao->hp_max = 10000;
    chao->hp = 12000;
    garden_chao.h_pos = 2.0F;
    garden_chao.v_pos = -2.0F;
    garden_chao.growth = -1.0F;
    status_clamp(&garden_work, &garden_chao);
    CHECK_INT(chao->life, 9999);
    CHECK_INT(chao->skills.swim, 9999);
    CHECK_INT(chao->skills.fly, 9999);
    CHECK_INT(chao->skills.run, 9999);
    CHECK_INT(chao->skills.power, 9999);
    CHECK_INT(chao->hp, 9999);
    CHECK_FLOAT(garden_chao.h_pos, 1.5F);
    CHECK_FLOAT(garden_chao.v_pos, -1.5F);
    CHECK_FLOAT(garden_chao.growth, 0.0F);
    garden_chao.h_pos = -2.0F;
    garden_chao.v_pos = garden_chao.growth = 2.0F;
    status_clamp(&garden_work, &garden_chao);
    CHECK_FLOAT(garden_chao.h_pos, -1.5F);
    CHECK_FLOAT(garden_chao.v_pos, 1.5F);
    CHECK_FLOAT(garden_chao.growth, 1.5F);
}

/* how an animal leans it, with its skill's points ahead of its level or not */
static void lean(int type, int kind, int points)
{
    begin(type);
    memset(&garden_chao, 0, offsetof(struct alife_chao, record));
    chao->points.swim = chao->points.fly = points;
    chao->points.run = chao->points.power = points;
    status_lean(&garden_work, &garden_chao, kind);
}

TEST(an_animal_leans_a_child_its_groups_way)
{
    static const Float ways[4][2] = {{0, -1}, {0, 1}, {1, 0}, {-1, 0}};
    static const int own[4] = {CHAO_SWIM, CHAO_FLY, CHAO_RUN, CHAO_POWER};
    int kind;

    for (kind = 0; kind < 4 * GROUP_KINDS; kind++) {
        const Float *way = ways[kind / GROUP_KINDS];

        lean(CHAO_CHILD, kind, 0);
        CHECK_NEAR(garden_chao.h_pos, way[0] * 0.03F, 1e-6F);
        CHECK_NEAR(garden_chao.v_pos, way[1] * 0.03F, 1e-6F);
        CHECK_FLOAT(garden_chao.growth, 0.015F);
        lean(CHAO_CHILD, kind, 1);
        CHECK_NEAR(garden_chao.h_pos, way[0] * 0.06F, 1e-6F);
        CHECK_NEAR(garden_chao.v_pos, way[1] * 0.06F, 1e-6F);
        CHECK_FLOAT(garden_chao.growth, 0.03F);
        /* a grown one half as far, and further along its own way */
        lean(CHAO_STANDARD, kind, 0);
        CHECK_NEAR(garden_chao.h_pos + garden_chao.v_pos,
                   (way[0] + way[1]) * 0.015F, 1e-6F);
        lean(own[kind / GROUP_KINDS], kind, 1);
        CHECK_NEAR(garden_chao.h_pos, way[0] * 0.045F, 1e-6F);
        CHECK_NEAR(garden_chao.v_pos, way[1] * 0.045F, 1e-6F);
        CHECK_FLOAT(garden_chao.growth, 0.016F);
    }
}

TEST(the_last_three_lean_it_any_way)
{
    static const struct {
        Float numbers[2], h, v;
    } ways[] = {{{0.9F, 0.9F}, 0.0F, 1.0F},
                {{0.9F, 0.1F}, 0.0F, -1.0F},
                {{0.1F, 0.9F}, 1.0F, 0.0F},
                {{0.1F, 0.1F}, -1.0F, 0.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(CHAO_CHILD);
        memset(&garden_chao, 0, offsetof(struct alife_chao, record));
        draw_numbers(2, ways[i].numbers);
        status_lean(&garden_work, &garden_chao, ANIMAL_KINDS - 1);
        CHECK_NEAR(garden_chao.h_pos, ways[i].h * 0.15F, 1e-6F);
        CHECK_NEAR(garden_chao.v_pos, ways[i].v * 0.15F, 1e-6F);
        chao->type = CHAO_SWIM;
        draw_numbers(2, ways[i].numbers);
        status_lean(&garden_work, &garden_chao, ANIMAL_KINDS - 1);
        CHECK_NEAR(garden_chao.h_pos, ways[i].h * 0.225F, 1e-6F);
        CHECK_NEAR(garden_chao.v_pos, ways[i].v * 0.225F, 1e-6F);
    }
}

TEST(an_animals_skills_count_double_for_its_type)
{
    begin(CHAO_RUN);
    animal_skill_bonuses[2][0] = 1;
    animal_skill_bonuses[2][1] = 2;
    animal_skill_bonuses[2][2] = 3;
    animal_skill_bonuses[2][3] = 4;
    status_give_skills(&garden_work, &garden_chao, 2);
    CHECK_INT(chao->skills.swim, 1);
    CHECK_INT(chao->skills.fly, 2);
    CHECK_INT(chao->skills.run, 6);
    CHECK_INT(chao->skills.power, 4);
    chao->type = CHAO_SWIM;
    status_give_skills(&garden_work, &garden_chao, 2);
    CHECK_INT(chao->skills.swim, 3);
    CHECK_INT(chao->skills.run, 9);
    chao->type = CHAO_FLY;
    status_give_skills(&garden_work, &garden_chao, 2);
    CHECK_INT(chao->skills.fly, 8);
    chao->type = CHAO_POWER;
    status_give_skills(&garden_work, &garden_chao, 2);
    CHECK_INT(chao->skills.power, 20);
}

/* the elephant's row lies past the table (a known @bug), and adds nothing */
TEST(the_elephant_teaches_nothing)
{
    begin(CHAO_RUN);
    status_give_skills(&garden_work, &garden_chao, ANIMAL_ZOU);
    CHECK_INT(chao->skills.swim + chao->skills.fly + chao->skills.run +
                  chao->skills.power,
              0);
}

TEST(the_last_three_teach_a_hundred_of_any)
{
    static const Float numbers[4][2] = {
        {0.9F, 0.9F}, {0.9F, 0.1F}, {0.1F, 0.9F}, {0.1F, 0.1F}};
    int i;

    begin(CHAO_RUN);
    for (i = 0; i < 4; i++) {
        draw_numbers(2, numbers[i]);
        status_give_skills(&garden_work, &garden_chao, ANIMAL_MOGU + (i % 3));
        CHECK_INT(chao->skills.swim, 100);
        CHECK_INT(chao->skills.fly, i >= 1 ? 100 : 0);
        CHECK_INT(chao->skills.run, i >= 2 ? 100 : 0);
        CHECK_INT(chao->skills.power, i >= 3 ? 100 : 0);
    }
}

/* the shape's nodes, and one animal's trees: slot i's own model, or its
 * child's */
static NJS_OBJECT nodes[41], trees[CHAO_PART_SLOTS], tips[CHAO_PART_SLOTS];
static NJS_MODEL models[CHAO_PART_SLOTS], worn;
static NJS_MATERIAL materials[CHAO_PART_SLOTS][2];

static void dress(NJS_OBJECT *(*objects)[CHAO_PART_SLOTS][2], int kind)
{
    int i;

    for (i = 0; i < 41; i++) {
        nodes[i].model = &worn;
        nodes[i].child = NULL;
        garden_chao.shape.objects[i] = &nodes[i];
    }
    for (i = 0; i < CHAO_PART_SLOTS; i++) {
        models[i].mats = materials[i];
        models[i].nbMat = 2;
        materials[i][1].diffuse.color = 0x80102030;
        trees[i].model = tips[i].model = &models[i];
        trees[i].child = &tips[i];
        objects[kind][i][1] = &trees[i];
    }
    for (i = 0; i < CHAO_PARTS; i++) {
        animal_part_chances[kind][i] = 0.5F;
        chao->parts[i] = 3;
    }
}

static void check_worn(int kind)
{
    int i;

    for (i = 0; i < CHAO_PARTS; i++) {
        CHECK_INT(chao->parts[i], kind);
    }
    for (i = 0; i < CHAO_PART_SLOTS; i++) {
        if (i < 3) {
            CHECK_PTR(nodes[slot_nodes[i]].model, &models[i]);
        } else {
            CHECK_PTR(nodes[slot_nodes[i]].child, &tips[i]);
        }
        CHECK_INT(materials[i][1].diffuse.color, 0x80ffffff);
    }
}

TEST(an_animals_parts_come_at_its_chance)
{
    static const Float luck[] = {0.4F, 0.6F};

    begin(CHAO_CHILD);
    dress(child_part_objects, 5);
    draw_numbers(1, &luck[1]);
    status_give_parts(&garden_work, &garden_chao, 5);
    CHECK_INT(chao->parts[0], 3);
    CHECK_PTR(nodes[slot_nodes[0]].model, &worn);
    CHECK_PTR(nodes[slot_nodes[4]].child, NULL);
    draw_numbers(1, &luck[0]);
    status_give_parts(&garden_work, &garden_chao, 5);
    check_worn(5);
}

TEST(a_grown_chao_wears_the_grown_parts)
{
    static const Float luck[] = {0.0F};

    begin(CHAO_FLY);
    dress(adult_part_objects, 9);
    draw_numbers(1, luck);
    status_give_parts(&garden_work, &garden_chao, 9);
    check_worn(9);
}

TEST(an_animal_without_a_part_may_take_the_old_one_off)
{
    static const Float luck[] = {0.3F, 0.5F};
    int i;

    begin(CHAO_CHILD);
    dress(adult_part_objects, 9); /* a child doesn't wear these */
    draw_numbers(1, &luck[1]);
    status_give_parts(&garden_work, &garden_chao, 9);
    CHECK_INT(chao->parts[CHAO_PART_TAIL], 3);
    CHECK_PTR(nodes[slot_nodes[1]].model, &worn);
    draw_numbers(1, luck);
    status_give_parts(&garden_work, &garden_chao, 9);
    for (i = 0; i < CHAO_PARTS; i++) {
        CHECK_INT(chao->parts[i], -1);
    }
    for (i = 0; i < CHAO_PART_SLOTS; i++) {
        if (i < 3) {
            CHECK_PTR(nodes[slot_nodes[i]].model, NULL);
        } else {
            CHECK_PTR(nodes[slot_nodes[i]].child, &nodes[slot_nodes[i] + 1]);
        }
    }
}
