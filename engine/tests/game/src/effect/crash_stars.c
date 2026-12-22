/* src/effect/crash_stars.c: the stars of a crash into a wall */
#include <stdlib.h>

static int randoms[6];
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % 6];
}

#include "check.h"

#define rand test_rand
#include "effect/crash_stars.c"
#undef rand

#include "fakes/xmtrx.h"

#define UNIT (RAND_MAX + 1)

static NJS_MATRIX stack[8];
static struct task burst, stars[8];
static struct task_work burst_work, works[8], player, camera;
static int made, room, kills, draws;
static Bool paused;
static NJS_OBJECT *drawn;
static NJS_POINT3 drawn_at;
static NJS_VECTOR drawn_x;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 5);
    if (made >= room) {
        return NULL;
    }
    memset(&stars[made], 0, sizeof stars[0]);
    memset(&works[made], 0, sizeof works[0]);
    stars[made].work = &works[made];
    stars[made].step = step;
    return &stars[made++];
}

void task_kill(struct task *task)
{
    kills++;
}

Bool stage_paused(void)
{
    return paused;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR ahead = {1.0F, 0.0F, 0.0F};

    drawn = object;
    njCalcPoint(NULL, &zero, &drawn_at);
    njCalcVector(NULL, &ahead, &drawn_x);
    draws++;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.001F);
    CHECK_NEAR(point->y, y, 0.001F);
    CHECK_NEAR(point->z, z, 0.001F);
}

static void setup(void)
{
    memset(&burst_work, 0, sizeof burst_work);
    memset(&player, 0, sizeof player);
    memset(&camera, 0, sizeof camera);
    memset(randoms, 0, sizeof randoms);
    burst.work = &burst_work;
    camera_work = &camera;
    player_work[0] = NULL;
    player_work[1] = &player;
    CRASH_STARS_VARS(&burst_work)->player = 1;
    made = kills = draws = random_next = 0;
    room = 8;
    paused = FALSE;
    njInitMatrix(stack, 8, 0);
}

TEST(six_stars_burst)
{
    int i;

    setup();
    player.pos.x = 10.0F;
    player.pos.y = 20.0F;
    player.pos.z = 30.0F;
    randoms[1] = UNIT / 2;
    randoms[2] = UNIT - 1;
    randoms[3] = UNIT / 64;
    randoms[4] = UNIT / 32;
    crash_stars_step(&burst);
    CHECK_INT(kills, 1);
    CHECK_INT(made, 6);
    CHECK_INT(random_next, 6);
    CHECK_INT(burst_work.mode, CRASH_STARS_PLACED);
    for (i = 0; i < 6; i++) {
        CHECK_PTR(stars[i].step, crash_star_step);
        check_point(&works[i].pos, 10.0F, 25.0F, 30.0F);
    }
    CHECK_INT(works[0].ang.y, 0);
    CHECK_INT(works[0].ang.x, 0x10000);
    CHECK_INT(works[0].tick, 0);
    CHECK_INT(works[1].ang.y, 0x8000);
    CHECK_INT(works[1].ang.x, 0x10000 - 6144);
    CHECK_INT(works[1].tick, 0);
    CHECK_INT(works[2].ang.y, 31 << 11);
    CHECK_INT(works[2].ang.x, 0x10000 - 12287);
    CHECK_INT(works[2].tick, 1);
    CHECK_INT(works[3].ang.y, 0);
    CHECK_INT(works[3].ang.x, 0x10000 - 192);
    CHECK_INT(works[3].tick, 1);
    CHECK_INT(works[4].ang.y, 1 << 11);
    CHECK_INT(works[4].tick, 0);
}

TEST(the_burst_leans_with_the_player)
{
    setup();
    player.ang.z = 0x4000;
    crash_stars_step(&burst);
    check_point(&burst_work.pos, -5.0F, 0.0F, 0.0F);
    setup();
    player.ang.x = 0x4000;
    crash_stars_step(&burst);
    check_point(&burst_work.pos, 0.0F, 0.0F, 5.0F);
    player.ang.z = 0x4000; /* about x and then z */
    player.ang.y = 0x1234;
    crash_stars_step(&burst);
    check_point(&burst_work.pos, 0.0F, 0.0F, 5.0F);
}

TEST(a_burst_without_its_player_or_room)
{
    setup();
    player_work[1] = NULL;
    burst_work.pos.x = 3.0F;
    room = 2;
    crash_stars_step(&burst);
    CHECK_INT(made, 2);
    CHECK_INT(random_next, 2);
    CHECK_INT(kills, 1);
    check_point(&works[1].pos, 3.0F, 0.0F, 0.0F);
}

TEST(a_star_flies)
{
    int i;

    setup();
    room = 1;
    crash_stars_step(&burst);
    kills = 0;
    works[0].pos.y = 7.0F;
    works[0].ang.x = 0;
    crash_star_step(&stars[0]);
    CHECK_INT(works[0].mode, STAR_FLY);
    CHECK_INT(draws, 0);
#ifdef SA_US
    CHECK_PTR(stars[0].draw, crash_star_draw);
#else
    CHECK_PTR(stars[0].draw, NULL);
#endif
    for (i = 0; i < 10; i++) {
        crash_star_step(&stars[0]);
        CHECK_INT(draws, i + 1);
        check_point(&drawn_at, 2.0F * (Float)i, 7.0F, 0.0F);
        CHECK_NEAR(drawn_x.x, njCos(i * 0x1000), 0.001F);
        CHECK_NEAR(drawn_x.y, njSin(i * 0x1000), 0.001F);
        CHECK_INT(works[0].ang.z, (i + 1) * 0x1000);
    }
    CHECK_PTR(drawn, &star_orange_object);
    crash_star_step(&stars[0]);
    CHECK_INT(draws, 10);
    CHECK_INT(works[0].mode, STAR_END);
    CHECK_INT(kills, 0);
    crash_star_step(&stars[0]);
    CHECK_INT(kills, 1);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_stars_heading)
{
    setup();
    camera.ang.y = 0x4000;
    works[0].tick = 1;
    works[0].ang.y = 0x4000;
    njPushMatrix(NULL);
    crash_star_fly(&works[0]);
    CHECK_INT(_stack_size_, 2);
    CHECK_PTR(drawn, &star_yellow_object);
    check_point(&drawn_x, 0.0F, 0.0F, -1.0F);
    check_point(&works[0].pos, 0.0F, 0.0F, -2.0F);
    works[0].ang.x = 0xc000; /* tips its heading up */
    works[0].tick = 2;
    crash_star_fly(&works[0]);
    CHECK_PTR(drawn, &star_orange_object);
    check_point(&works[0].pos, 0.0F, -2.0F, -2.0F);
}

#ifdef SA_US
TEST(a_star_waits_while_the_game_pauses)
{
    int i;

    setup();
    room = 1;
    crash_stars_step(&burst);
    crash_star_step(&stars[0]);
    paused = TRUE;
    for (i = 0; i < 30; i++) {
        stars[0].draw(&stars[0]);
    }
    CHECK_INT(draws, 30);
    CHECK_INT(TASK_TIMER(&works[0]), 0);
    CHECK_INT(works[0].mode, STAR_FLY);
    CHECK_INT(works[0].ang.z, 0);
    check_point(&works[0].pos, 0.0F, 5.0F, 0.0F);
}
#endif
