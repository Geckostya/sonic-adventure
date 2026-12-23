/* modules/al_race/cracker.c: crackers that fire confetti and streamers */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/cracker.c"
#undef rand

#include "things.h"

#define ROLL(n) ((n) / 32768.0)

static int kind, lines;
static NJS_POINT3 fired_at, aim_to;
static NJS_VECTOR fired_way;

int race_cracker_kind(void)
{
    return kind;
}

void confetti_create(NJS_POINT3 *pos, NJS_VECTOR *speed, int count)
{
    fired_at = *pos;
    fired_way = *speed;
    say("confetti %d;", count);
}

void streamer_create(NJS_POINT3 *pos, NJS_VECTOR *speed)
{
    fired_at = *pos;
    fired_way = *speed;
    say("streamer;");
}

void njDrawLine3D(NJS_POINT3COL *line, Int n, Uint32 attr)
{
    lines++;
    aim_to = line->p[1];
}

static void begin(void)
{
    world_begin();
    place(&WORK->scl, 2.0F, 30.9F, 0.0F);
    DICE(ROLL(0));
    cracker_init(SELF);
    kind = 2;
}

static void step(int count)
{
    while (count--) {
        cracker_step(SELF);
    }
}

TEST(a_cracker_waits_for_the_start)
{
    begin();
    CHECK_PTR(SELF->step, cracker_step);
    CHECK(!cracker_on());
    step(50);
    CHECK_LOG("%s", "");
    CHECK_INT(draws, 50);
    cracker_start();
    CHECK(cracker_on());
    step(2);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("streamer;confetti 30;");
    /* then every 92 steps at the least */
    step(91);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("streamer;confetti 30;");
    CHECK_POPPED();
}

TEST(a_cracker_s_waits_have_a_most)
{
    begin();
    step(1);
    cracker_start();
    DICE(ROLL(59), ROLL(29));
    step(61);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("streamer;confetti 30;");
    step(120);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("streamer;confetti 30;");
}

TEST(the_race_s_kind_picks_what_is_fired)
{
    begin();
    kind = CRACKER_CONFETTI;
    cracker_start();
    step(4);
    CHECK_LOG("confetti 30;");
    begin();
    kind = CRACKER_NONE;
    cracker_start();
    step(200);
    CHECK_LOG("%s", "");
}

TEST(a_stop_waits_for_a_new_start)
{
    begin();
    cracker_start();
    step(3);
    cracker_stop();
    step(100);
    CHECK_LOG("%s", "");
    cracker_start();
    step(3);
    CHECK_LOG("streamer;confetti 30;");
    cracker_destroy(SELF);
}

TEST(a_cracker_fires_from_its_mouth)
{
    begin();
    cracker_fire_confetti(SELF);
    CHECK_VEC(fired_at, 13.21F, 20.0F, 30.0F, 1e-5F);
    CHECK_VEC(fired_way, 2.0F, 0.0F, 0.0F, 1e-5F);
    WORK->ang.z = 0x4000;
    cracker_fire_streamers(SELF);
    CHECK_VEC(fired_at, 10.0F, 23.21F, 30.0F, 1e-5F);
    CHECK_VEC(fired_way, 0.0F, 2.0F, 0.0F, 1e-5F);
    WORK->ang.z = 0;
    WORK->ang.y = 0x4000;
    cracker_fire_confetti(SELF);
    CHECK_VEC(fired_way, 0.0F, 0.0F, -2.0F, 1e-5F);
    cracker_fire_streamers(SELF);
    CHECK_VEC(fired_at, 10.0F, 20.0F, 26.79F, 1e-5F);
}

TEST(the_editor_fires_once_a_second)
{
    world_begin();
    editing = TRUE;
    place(&WORK->scl, 2.0F, 3.0F, 0.0F);
    WORK->timer = 0;
    {
        int i;

        for (i = 0; i < 59; i++) {
            cracker_init(SELF);
        }
        CHECK(strstr(world_log, "confetti") == NULL);
        world_log[0] = 0;
        cracker_init(SELF);
        CHECK(strstr(world_log, "confetti 3;") != NULL);
        CHECK_INT(lines, 60);
        CHECK_VEC(aim_to, 23.21F, 20.0F, 30.0F, 1e-5F);
        world_log[0] = 0;
        frame_step = 1;
        cracker_init(SELF);
        CHECK_INT(lines, 60);
        CHECK_LOG("%s", "");
    }
}
