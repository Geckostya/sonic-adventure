/* modules/al_race/race.c: the Chao race's stage task */
#include "check.h"

#include "al_race/race.c"

#include "src/object/objects.h"

static struct race_game game;
static int steps, change, act;

struct race_game *race_game_create(void)
{
    return &game;
}

Bool race_game_step(struct race_game *of)
{
    CHECK_PTR(of, &game);
    steps++;
    return change;
}

void race_game_free(struct race_game *of)
{
    CHECK_PTR(of, &game);
    say("free;");
}

Uint16 stage_get_stage_act(void)
{
    return 0x2a00 + act;
}

void act_change(Sint16 by, int music)
{
    say("act %d %d;", by, music);
}

struct task *music_start_later(int music, int wait)
{
    say("music %d %d;", music, wait);
    return NULL;
}

void music_end(void)
{
    say("quiet;");
}

void player_fall(Uint8 player)
{
    say("fall %d;", player);
}

TEST(the_hall_and_the_course_change_places)
{
    world_begin();
    alife_race_step(SELF);
    CHECK_LOG("music %d 10;", MUSIC_CHAOHALL);
    CHECK_INT(steps, 0);
    alife_race_step(SELF);
    CHECK_INT(steps, 1);
    change = 1;
    alife_race_step(SELF);
    CHECK_INT(WORK->mode, RACE_END);
    alife_race_step(SELF);
    CHECK_LOG("act 1 %d;", MUSIC_CHAORACE);
    act = ACT_COURSE;
    alife_race_step(SELF); /* a step's wait */
    CHECK_INT(steps, 2);
    alife_race_step(SELF);
    CHECK_INT(steps, 3);
    alife_race_step(SELF);
    CHECK_LOG("act -1 -1;");
    SELF->destructor(SELF);
    CHECK_LOG("free;");
}

TEST(only_the_hall_has_a_pit)
{
    world_begin();
    alife_race_step(SELF);
    world_log[0] = 0;
    PLAYER(0)->pos.y = -600.0F;
    alife_race_step(SELF);
    CHECK_LOG("%s", "");
    PLAYER(0)->pos.y = -600.5F;
    alife_race_step(SELF);
    CHECK_LOG("quiet;fall 0;");
    act = ACT_COURSE;
    alife_race_step(SELF);
    CHECK_LOG("%s", "");
    act = ACT_HALL;
    player_work[0] = NULL;
    alife_race_step(SELF);
    CHECK_LOG("%s", "");
}
