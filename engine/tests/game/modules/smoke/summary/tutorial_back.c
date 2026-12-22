/* modules/summary/tutorial_back.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "summary/tutorial_back.c"

#include "src/smoke/smoke.h"

TEST(tutorial_whiten_back_color_runs)
{
    smoke_boot();
    tutorial_whiten_back_color(0);
    smoke_frames(60);
}

TEST(tutorial_back_load_runs)
{
    smoke_boot();
    tutorial_back_load(0);
    smoke_frames(60);
}

TEST(tutorial_back_create_runs)
{
    smoke_boot();
    tutorial_back_create(0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(tutorial_back_set_mode_runs)
{
    smoke_boot();
    tutorial_back_set_mode(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(tutorial_back_turn_runs)
{
    smoke_run(tutorial_back_turn, 60);
}
