/* modules/al_main/behavior.c: what a Chao does next */
#include "dice.h"

#include "check.h"

#define rand() dice()
#include "al_main/behavior.c"
#undef rand

#include "pet.h"

static int count;
static struct alife_entry places[6], *places_head, *courting, own;
static struct task place_tasks[6];
static struct task_work place_works[6];
static Bool answers[4];

int alife_get_chao_count(void)
{
    return count;
}

struct alife_entry *alife_get_place_list(void)
{
    return places_head;
}

struct alife_entry *alife_entry_touching(struct task_work *work,
                                         struct alife_chao *chao, int kind)
{
    CHECK_INT(kind, ALIFE_COURTING);
    return courting;
}

#define TRIES(name, index)                                                     \
    Bool name(struct task_work *work, struct alife_chao *chao)                 \
    {                                                                          \
        say("%d;", index);                                                     \
        return answers[index];                                                 \
    }
TRIES(fun_0c915b00, 0)
TRIES(alife_take_hit, 1)
TRIES(alife_try_take_animal, 2)
TRIES(alife_try_hold, 3)

static void begin(void)
{
    pet_begin();
    memset(&pet_record, 0, sizeof pet_record);
    pet_unit.task.extra = &own;
    pet_record.type = CHAO_STANDARD;
    pet_record.hp = pet_record.life = 100;
    PET->mode = MODE_IDLE;
    PET->submode = 2;
    PET->flags = CHAO_ON_GROUND;
    player_work[0] = PLAYER(0);
    alife_character = 0;
    count = 1;
    places_head = NULL;
    courting = NULL;
    pet.last_mode = 99;
    DICE(0.999);
}

/* place i on +x from the Chao */
static void put(int i, int kind, Float away)
{
    places[i].kind = kind;
    places[i].radius = 2.0F;
    places[i].task = &place_tasks[i];
    place_tasks[i].work = &place_works[i];
    place(&place_works[i].pos, 1.0F + away, 2.0F, 3.0F);
    places[i].next = places_head;
    places_head = &places[i];
}

TEST(each_mode_runs_its_behavior)
{
    static const char *const names[] = {NULL,
                                        "alife_go",
                                        NULL,
                                        "alife_sleep",
                                        "alife_hurt",
                                        "alife_take_animal",
                                        "alife_hold",
                                        "alife_evolve",
                                        "alife_reincarnate",
                                        "alife_go_to_player",
                                        "fun_0c917140",
                                        "fun_0c914380",
                                        "fun_0c9145a0",
                                        "fun_0c911680",
                                        "alife_hungry",
                                        "fun_0c911ac0",
                                        "fun_0c911c38",
                                        "fun_0c911d5e",
                                        "fun_0c911e14",
                                        "fun_0c911f40",
                                        "fun_0c912040",
                                        "fun_0c912120",
                                        "fun_0c91221a",
                                        "alife_sleepy",
                                        "fun_0c9124c4",
                                        "alife_trumpet",
                                        "fun_0c912600",
                                        "alife_drum",
                                        "alife_sing",
                                        "fun_0c913280",
                                        "fun_0c9170c0",
                                        "fun_0c917240",
                                        "alife_court",
                                        "alife_partner",
                                        "alife_breed",
                                        "alife_join_court",
                                        "fun_0c9134c0",
                                        "fun_0c9136e0",
                                        "alife_mark_favorite",
                                        "fun_0c912ba0",
                                        "fun_0c912ca8",
                                        "fun_0c912daa",
                                        "fun_0c9130c6"};
    int i;

    CHECK_INT(sizeof alife_behaviors / sizeof alife_behaviors[0], 43);
    for (i = 0; i < 43; i++) {
        if (names[i] != NULL) {
            begin();
            PET->mode = i;
            alife_behave(PET, &pet);
            CHECK_INT(stub_calls(names[i]), 1);
        }
    }
    CHECK_INT(stub_calls("alife_apply_speed"), 41);
}

TEST(it_knows_a_player_within_a_hundred)
{
    begin();
    place(&PLAYER(0)->pos, 1.0F, 2.0F, 102.0F);
    alife_behave(PET, &pet);
    CHECK_INT(pet.player_flags & CHAO_NEAR_PLAYER, CHAO_NEAR_PLAYER);
    PLAYER(0)->pos.z = 103.0F;
    alife_behave(PET, &pet);
    CHECK_INT(pet.player_flags & CHAO_NEAR_PLAYER, 0);
}

TEST(one_thing_interrupts_it_at_a_time)
{
    int i;

    begin();
    CHECK_INT(alife_interrupt(PET, &pet), FALSE);
    CHECK_LOG("0;1;2;3;");
    for (i = 0; i < 4; i++) {
        answers[0] = answers[1] = answers[2] = answers[3] = FALSE;
        answers[i] = TRUE;
        CHECK_INT(alife_interrupt(PET, &pet), TRUE);
    }
    CHECK_LOG("0;0;1;0;1;2;0;1;2;3;");
    PET->mode = MODE_GROW_UP;
    CHECK_INT(alife_interrupt(PET, &pet), FALSE);
    PET->mode = MODE_LIFE_OVER;
    CHECK_INT(alife_interrupt(PET, &pet), FALSE);
    CHECK_LOG("%s", "");
}

TEST(a_newborn_wakes_to_its_face)
{
    static const int agres[] = {51, 50, 1, 0, -49, -50};
    static const int mouths[] = {3, 2, 2, 5, 5, 6};
    static NJS_OBJECT eye;
    static NJS_MODEL model;
    static NJS_MATERIAL mat;
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        pet_record.agres = agres[i];
        eye.model = &model;
        model.mats = &mat;
        pet.shape.objects[NODE_EYE_0] = pet.shape.objects[NODE_EYE_1] = &eye;
        PET->mode = MODE_NEWBORN;
        PET->submode = 0;
        PET->timer = 0;
        world_log[0] = 0;
        pet_step(alife_newborn, 25);
        CHECK_INT(eyes_shown, -1);
        pet_step(alife_newborn, 1);
        CHECK_LOG("sound %d;", SE_HATCH);
        CHECK_INT(eyes_shown, 1);
        CHECK_INT(mouth_shown, mouths[i]);
    }
    CHECK_FLOAT(pet.scale_speed, 0.16F);
    pet_step(alife_newborn, 175);
    CHECK_INT(PET->submode, 1);
    pet_step(alife_newborn, 1);
    CHECK_INT(PET->submode, 2);
    CHECK_INT(mat.attr_texId, 2);
    pet.motion.flags = MOTION_ENDED;
    pet_step(alife_newborn, 1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(pet.last_mode, MODE_NEWBORN);
}

/* the first step of idling, by its draw */
static void idle_with(double chance)
{
    begin();
    PET->submode = 0;
    DICE(chance);
    alife_idle(PET, &pet);
}

TEST(idling_starts_with_a_motion_or_none)
{
    idle_with(0.09);
    CHECK_INT(pet.motion.id, 4);
    CHECK_INT(PET->submode, 1);
    idle_with(0.29);
    CHECK_INT(pet.motion.id, 115);
    CHECK_INT(pet.icon.kind, ICON_SYMBOL_3);
    CHECK_INT(PET->submode, 1);
    CHECK_INT(voice, SE_VOICE);
    begin();
    PET->submode = 0;
    DICE(0.2, 0.31);
    alife_idle(PET, &pet);
    CHECK_INT(voice, SE_VOICE_2);
    pet.motion.id = 0;
    idle_with(0.31);
    CHECK_INT(PET->submode, 2);
}

TEST(a_baby_idles_its_own_way)
{
    begin();
    PET->submode = 0;
    PET->timer = 0;
    pet_record.type = CHAO_CHILD;
    pet_record.growth = 0.17F;
    alife_idle(PET, &pet);
    CHECK_INT(pet.motion.id, 84);
    CHECK_INT(voice, SE_BABY);
    PET->timer = 120;
    alife_idle(PET, &pet);
    CHECK_INT(PET->submode, 1);
    PET->timer = 121;
    alife_idle(PET, &pet);
    CHECK_INT(PET->submode, 2);
    pet_record.growth = 0.18F;
    PET->submode = 0;
    alife_idle(PET, &pet);
    CHECK_INT(PET->submode, 2);
}

TEST(needs_come_first)
{
    begin();
    pet_record.hunger = 181;
    DICE(0.02);
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_HUNGRY);
    CHECK_INT(pet.last_mode, MODE_IDLE);
    begin();
    pet_record.hunger = 180;
    DICE(0.999, 0.999, 0.999);
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_NO_PLAY);
}

TEST(only_a_grown_one_on_the_ground_courts)
{
    begin();
    pet_record.breed = 196;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_COURT);
    begin();
    pet_record.breed = 196;
    count = 8;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_NO_PLAY);
    begin();
    pet_record.breed = 195;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_NO_PLAY);
    begin();
    pet_record.breed = 196;
    PET->flags = 0;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_NO_PLAY);
    begin();
    pet_record.breed = 196;
    pet_record.type = CHAO_CHAOS;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_NO_PLAY);
}

/* joining sets the mode alone: what it left stays what it was */
TEST(it_joins_one_that_calls)
{
    begin();
    put(0, ALIFE_GROUND, 40.0F);
    courting = &places[0];
    pet.mode_timer = 7;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_JOIN_COURT);
    CHECK_FLOAT(pet.target.x, 41.0F);
    CHECK_INT(pet.last_mode, 99);
    CHECK_INT(pet.mode_timer, 7);
    begin();
    courting = &places[0];
    pet_record.type = CHAO_CHILD;
    alife_idle(PET, &pet);
    CHECK(PET->mode != MODE_JOIN_COURT);
}

TEST(tired_it_yawns_and_worn_out_it_sleeps)
{
    begin();
    pet_record.sleep = 171;
    alife_idle(PET, &pet); /* 0.999 isn't above 1.025 */
    CHECK_INT(PET->mode, MODE_NO_PLAY);
    begin();
    pet_record.sleep = 180;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_SLEEPY);
    begin();
    pet_record.sleep = 195;
    DICE(0.0);
    alife_idle(PET, &pet);
    CHECK(PET->mode != MODE_SLEEPY && PET->mode != MODE_SLEEP);
    begin();
    pet_record.sleep = 196;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_SLEEP);
    CHECK_INT(pet.last_mode, MODE_SLEEPY); /* the need before it */
}

TEST(growing_up_and_dying_beat_all_else)
{
    begin();
    pet_record.type = CHAO_CHILD;
    pet_record.growth = 1.0F;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_NO_PLAY);
    begin();
    pet_record.type = CHAO_CHILD;
    pet_record.growth = 1.01F;
    pet_record.sleep = 200;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_GROW_UP);
    begin();
    pet_record.type = CHAO_CHILD;
    pet_record.growth = 1.01F;
    pet_record.life = 0;
    alife_idle(PET, &pet);
    CHECK_INT(PET->mode, MODE_LIFE_OVER);
    begin();
    pet_record.life = 0;
    PET->flags = 0;
    alife_idle(PET, &pet); /* old age waits for the ground */
    CHECK_INT(PET->mode, MODE_NO_PLAY);
    begin();
    pet_record.hp = 0;
    PET->flags = 0;
    alife_idle(PET, &pet); /* a death by hits doesn't */
    CHECK_INT(PET->mode, MODE_LIFE_OVER);
}

TEST(idling_on_the_ground_stops_it)
{
    begin();
    pet.speed.x = 1.0F;
    pet.accel.y = 5.0F;
    PET->submode = 1;
    PET->timer = 0;
    alife_idle(PET, &pet);
    CHECK_NEAR(pet.accel.x, -0.8F, 1e-6F);
    CHECK_FLOAT(pet.accel.y, 0.0F);
    PET->flags = 0;
    pet.accel.x = 5.0F;
    alife_idle(PET, &pet);
    CHECK_FLOAT(pet.accel.x, 5.0F);
}

static int play(int tedious)
{
    PET->mode = MODE_IDLE;
    pet_record.tedious = tedious;
    choose_play(PET, &pet);
    return PET->mode;
}

TEST(a_bored_one_plays_by_its_mood)
{
    begin();
    DICE(0.89, 0.0);
    CHECK_INT(play(200), 26);
    CHECK_INT(pet_record.tedious, 180);
    DICE(0.0, 0.999);
    CHECK_INT(play(21), 17); /* 12.89 of 13 */
    CHECK_INT(pet_record.tedious, 1);
    pet_record.sorrow = 51;
    pet_record.pleasure = 51;
    DICE(0.3, 0.999);
    CHECK_INT(play(100), MODE_HUNGRY); /* sorrow goes first */
    pet_record.sorrow = 50;
    DICE(0.3, 0.999);
    CHECK_INT(play(100), 15);
    DICE(0.91, 0.999);
    CHECK_INT(play(200), MODE_NO_PLAY);
    CHECK_INT(pet_record.tedious, 200);
    /* with 20 or less it never does */
    DICE(0.0, 0.0, 0.0);
    play(20);
    CHECK_INT(pet_record.tedious, 20);
}

static void beside(int like)
{
    begin();
    place(&PLAYER(0)->pos, 1.0F, 2.0F, 32.0F);
    pet_record.likes[0].like = like;
}

TEST(near_a_friend_it_shows_off)
{
    beside(41);
    DICE(0.0, 0.49, 0.49, 0.59, 0.999);
    CHECK_INT(play(200), MODE_GO_TO_PLAYER);
    DICE(0.0, 0.49, 0.49, 0.59, 0.0);
    CHECK_INT(play(200), 16);
    DICE(0.0, 0.49, 0.49, 0.61, 0.0);
    CHECK_INT(play(200), MODE_GO_TO_PLAYER);
    DICE(0.0, 0.5, 0.0);
    CHECK_INT(play(200), 26);
    PLAYER(0)->pos.z = 33.0F;
    DICE(0.0, 0.0);
    CHECK_INT(play(200), 26);
}

TEST(near_a_foe_it_sulks)
{
    beside(-41);
    DICE(0.0, 0.0, 0.51, 0.999);
    CHECK_INT(play(200), 20);
    pet_record.fear = 51;
    DICE(0.0, 0.0, 0.51, 0.999);
    CHECK_INT(play(200), 10);
    pet_record.anger = 51;
    DICE(0.0, 0.0, 0.51, 0.999);
    CHECK_INT(play(200), 36);
    pet_record.likes[0].like = -40;
    DICE(0.0, 0.0, 0.51, 0.0);
    CHECK_INT(play(200), 26);
}

TEST(a_runner_goes_places_more)
{
    begin();
    DICE(0.999, 0.61);
    CHECK_INT(play(0), MODE_NO_PLAY);
    put(0, ALIFE_GROUND, 1.0F);
    put(1, ALIFE_GROUND, 2.0F);
    put(2, ALIFE_GROUND, 3.0F);
    put(3, ALIFE_GROUND, 4.0F);
    pet_record.skills.run = 1000;
    DICE(0.999, 0.61, 0.0);
    CHECK_INT(play(0), MODE_GO);
}

/* it goes among the four nearest, out to the place's rim */
TEST(it_goes_to_one_of_the_nearest)
{
    int i;
    Bool seen[6] = {0};

    for (i = 0; i < 4; i++) {
        int j;

        begin();
        put(0, ALIFE_GROUND, 90.0F);
        put(1, ALIFE_GROUND, 10.0F);
        put(2, ALIFE_GROUND, 20.0F);
        put(3, ALIFE_GROUND, 80.0F);
        put(4, ALIFE_GROUND, 30.0F);
        put(5, ALIFE_GROUND, 40.0F);
        DICE(i * 0.26, 0.0);
        alife_go_to_place(PET, &pet);
        CHECK_INT(PET->mode, MODE_GO);
        CHECK_INT(pet.last_mode, MODE_IDLE);
        for (j = 0; j < 6; j++) {
            seen[j] |= pet.target.x == place_works[j].pos.x + 2.0F;
        }
    }
    CHECK(!seen[0] && seen[1] && seen[2] && !seen[3] && seen[4] && seen[5]);
}

TEST(with_fewer_places_it_may_stay)
{
    begin();
    put(0, ALIFE_GROUND, 10.0F);
    PET->mode = MODE_GO;
    DICE(0.0);
    alife_go_to_place(PET, &pet);
    CHECK_INT(PET->mode, MODE_GO);
    DICE(0.999);
    alife_go_to_place(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(pet.last_mode, MODE_GO);
}

/* a known @bug has it read a null place with fewer than four */
TEST(hungry_it_makes_for_food)
{
    begin();
    put(0, ALIFE_GROUND, 10.0F);
    put(1, ALIFE_GROUND, 20.0F);
    put(2, ALIFE_TREE, 30.0F);
    put(3, ALIFE_GROUND, 40.0F);
    pet_record.hunger = 151;
    DICE(0.0, 0.39, 0.0);
    alife_go_to_place(PET, &pet);
    CHECK_FLOAT(pet.target.x, 33.0F);
    CHECK_INT(pet.icon.kind, ICON_GLAD_1);
    CHECK_INT(pet.icon.timer, 60);
    pet.icon.timer = 0;
    DICE(0.0, 0.41, 0.0);
    alife_go_to_place(PET, &pet);
    CHECK_INT(pet.icon.timer, 0);
    pet_record.hunger = 150;
    DICE(0.0, 0.0);
    alife_go_to_place(PET, &pet);
    CHECK_INT(pet.icon.timer, 0);
}
