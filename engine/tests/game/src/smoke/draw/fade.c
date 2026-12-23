/* src/draw/fade.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/fade.c"

#include "src/smoke/smoke.h"

TEST(fade_start_runs)
{
    smoke_boot();
    fade_start();
    smoke_frames(60);
}

TEST(fade_stop_runs)
{
    smoke_boot();
    fade_stop();
    smoke_frames(60);
}

TEST(fade_in_start_runs)
{
    smoke_boot();
    fade_in_start();
    smoke_frames(60);
}

TEST(fade_in_step_runs)
{
    smoke_boot();
    fade_in_step();
    smoke_frames(60);
}

TEST(fade_out_start_runs)
{
    smoke_boot();
    fade_out_start();
    smoke_frames(60);
}

TEST(fade_out_step_runs)
{
    smoke_boot();
    fade_out_step();
    smoke_frames(60);
}

TEST(game_over_start_runs)
{
    smoke_boot();
    game_over_start();
    smoke_frames(60);
}

TEST(game_over_end_runs)
{
    smoke_boot();
    game_over_end();
    smoke_frames(60);
}

TEST(game_over_step_runs)
{
    smoke_boot();
    game_over_step(0);
    smoke_frames(60);
}

#ifndef SA_US
TEST(coming_soon_start_runs)
{
    smoke_boot();
    coming_soon_start();
    smoke_frames(60);
}
#endif

#ifndef SA_US
TEST(coming_soon_step_runs)
{
    smoke_boot();
    coming_soon_step();
    smoke_frames(60);
}
#endif

TEST(fade_task_black_and_back_runs)
{
    smoke_run(fade_task_black_and_back, 60);
}

TEST(fade_task_from_black_runs)
{
    smoke_run(fade_task_from_black, 60);
}

TEST(fade_set_cover_runs)
{
    smoke_boot();
    fade_set_cover((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fade_get_cover_runs)
{
    smoke_boot();
    fade_get_cover((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fade_draw_cover_runs)
{
    smoke_boot();
    fade_draw_cover();
    smoke_frames(60);
}
