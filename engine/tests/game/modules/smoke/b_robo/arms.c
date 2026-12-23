/* modules/b_robo/arms.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/arms.c"

#include "src/smoke/smoke.h"

TEST(erobo_arms_set_mode_runs)
{
    smoke_boot();
    erobo_arms_set_mode(0);
    smoke_frames(60);
}

TEST(erobo_arms_get_mode_runs)
{
    smoke_boot();
    erobo_arms_get_mode();
    smoke_frames(60);
}

TEST(erobo_arms_start_runs)
{
    smoke_boot();
    erobo_arms_start();
    smoke_frames(60);
}

TEST(erobo_arms_end_runs)
{
    smoke_boot();
    erobo_arms_end();
    smoke_frames(60);
}

TEST(erobo_arms_step_runs)
{
    smoke_boot();
    erobo_arms_step();
    smoke_frames(60);
}

TEST(erobo_arms_draw_runs)
{
    smoke_boot();
    erobo_arms_draw();
    smoke_frames(60);
}
