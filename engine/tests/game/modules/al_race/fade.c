/* modules/al_race/fade.c: the race's gray fade */
#include "check.h"

#include "al_race/fade.c"

#include "src/object/objects.h"

static int polygons;

void njDrawPolygon2D(NJS_POINT2COL *polygon, Int count, Float depth,
                     Uint32 attr)
{
    CHECK_INT(count, 4);
    CHECK_INT(race_fade_colors[0].color, race_fade_colors[3].color);
    polygons++;
}

static struct task *begin(void)
{
    world_begin();
    race_fade_create();
    return &MADE(0)->task;
}

static void step(int count)
{
    while (count--) {
        race_fade_task->step(race_fade_task);
    }
}

TEST(there_is_one_fade_at_a_time)
{
    race_fade_in(5);
    race_fade_out(5);
    no_tasks = TRUE;
    race_fade_create();
    CHECK_PTR(race_fade_task, NULL);
    no_tasks = FALSE;
    begin();
    CHECK_INT(made, 2);
    race_fade_create();
    CHECK_INT(made, 2);
    race_fade_task->destructor(race_fade_task);
    race_fade_create();
    CHECK_INT(made, 3);
}

TEST(a_fade_covers_and_clears)
{
    struct task_work *work = begin()->work;

    step(2);
    CHECK_INT(polygons, 0);
    race_fade_out(4);
    step(3);
    CHECK_FLOAT(COVER(work), 0.75F);
    CHECK_INT(race_fade_colors[0].argb.a, 191);
    CHECK_INT(race_fade_colors[0].argb.r, 0xc0);
    step(1);
    CHECK_INT(work->mode, FADE_COVERED);
    CHECK_INT(race_fade_colors[0].argb.a, 255);
    step(2);
    CHECK_INT(polygons, 6);
    frame_step = 1;
    step(1);
    CHECK_INT(polygons, 6);
    frame_step = 0;
    race_fade_in(2);
    step(1);
    CHECK_FLOAT(COVER(work), 0.5F);
    step(1);
    CHECK_INT(work->mode, FADE_CLEAR);
    CHECK_INT(polygons, 7);
}

TEST(a_fade_may_turn_back_and_be_at_once)
{
    struct task_work *work = begin()->work;

    race_fade_out(4);
    step(2);
    race_fade_in(5);
    CHECK_NEAR(CHANGE(work), -0.1F, 1e-7F);
    step(1);
    race_fade_out(6);
    CHECK_NEAR(CHANGE(work), 0.1F, 1e-7F);
    race_fade_out(0);
    step(1);
    CHECK_INT(work->mode, FADE_COVERED);
    race_fade_in(0);
    step(1);
    CHECK_INT(work->mode, FADE_CLEAR);
    /* a fade in of nothing is over in a step */
    race_fade_in(100);
    step(1);
    CHECK_INT(work->mode, FADE_CLEAR);
}
