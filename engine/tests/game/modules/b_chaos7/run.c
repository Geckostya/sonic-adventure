/* modules/b_chaos7/run.c: how a run takes the player and lets him go */
#include "check.h"

#include "b_chaos7/run.c"

#include "modules/b_chaos0/children.h"

static struct task_work hero;
static struct path *ran;
static int act, runs, starts, ends, open;

Uint16 stage_get_stage_act(void)
{
    return (Uint16)act;
}

Bool chaos7_run_open(int place)
{
    return place == open;
}

void chaos7_run_start(void)
{
    starts++;
}

void chaos7_run_end(void)
{
    ends++;
}

void player_run_path(Uint8 player, struct path *path)
{
    CHECK_INT(player, 0);
    ran = path;
    hero.flags |= PLAYER_ON_PATH;
    runs++;
}

Float polygon_point_distance2(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = from->x - to->x;
    Float y = from->y - to->y;
    Float z = from->z - to->z;

    return (x * x) + (y * y) + (z * z);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static void begin(int place)
{
    static struct path *const paths[] = {&run_0_path, &run_1_path, &run_2_path};

    children_begin();
    memset(&hero, 0, sizeof hero);
    player_work[0] = &hero;
    act = STAGE_ACT(STAGE_CHAOS7, 0);
    runs = starts = ends = 0;
    open = place;
    paths[place]->points[0].pos.x = 1000.0F;
    paths[place]->points[0].pos.y = 20.0F;
    paths[place]->points[0].pos.z = 30.0F;
    task_create(TASK_WORK, 1, (void (*)(struct task *))paths[place]->step);
    PATH_VARS(CHILD(0))->path = paths[place];
    step(1);
}

TEST(each_run_takes_him_to_its_path)
{
    struct path *paths[3];
    int i;

    paths[0] = &run_0_path;
    paths[1] = &run_1_path;
    paths[2] = &run_2_path;
    for (i = 0; i < 3; i++) {
        begin(i);
        hero.pos.x = 701.0F;
        hero.pos.y = 20.0F;
        hero.pos.z = 30.0F;
        step(299);
        CHECK_INT(runs, 0);
        step(1);
        CHECK_INT(runs, 1);
        CHECK_PTR(ran, paths[i]);
        CHECK_INT(starts, 1);
        step(50);
        CHECK_INT(runs, 1);
        CHECK_INT(ends, 0);
    }
}

TEST(a_closed_run_does_not_count)
{
    begin(1);
    hero.pos.x = 1000.0F;
    open = 0;
    step(1000);
    CHECK_INT(runs, 0);
    open = 1;
    step(200);
    open = 2;
    step(50);
    open = 1;
    step(99);
    CHECK_INT(runs, 0);
    step(1);
    CHECK_INT(runs, 1);
}

TEST(it_waits_once_and_then_takes_him_as_he_comes)
{
    begin(0);
    hero.pos.x = 699.0F;
    hero.pos.y = 20.0F;
    hero.pos.z = 30.0F;
    step(400);
    CHECK_INT(runs, 0);
    CHECK_INT(PATH_VARS(CHILD(0))->wait[0], 300);
    hero.pos.x = 701.0F;
    step(1);
    CHECK_INT(runs, 1);
    hero.flags &= ~PLAYER_ON_PATH; /* he jumps off */
    step(1);
    CHECK_INT(ends, 1);
    CHECK_INT(runs, 1);
    step(1);
    CHECK_INT(runs, 2);
    CHECK_INT(starts, 2);
}

TEST(at_the_top_it_lets_him_go)
{
    begin(0);
    hero.pos.x = 1000.0F;
    step(300);
    CHECK_INT(runs, 1);
    open = 9; /* it holds him though it closes */
    hero.pos.y = 599.9F;
    step(5);
    CHECK_INT(ends, 0);
    hero.pos.y = 600.0F;
    step(1);
    CHECK_INT(ends, 1);
    CHECK_INT(hero.flags & PLAYER_ON_PATH, 0);
}

TEST(it_ends_outside_its_act_and_needs_a_player)
{
    begin(0);
    player_work[0] = NULL;
    step(5);
    CHECK_INT(PATH_VARS(CHILD(0))->wait[0], 0);
    act = STAGE_ACT(STAGE_CHAOS7, 1);
    step(1);
    CHECK_INT(killed, 1);
}
