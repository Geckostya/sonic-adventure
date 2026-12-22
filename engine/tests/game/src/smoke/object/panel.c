/* src/object/panel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/panel.c"

#include "src/smoke/smoke.h"

TEST(panel_reset_runs)
{
    smoke_boot();
    panel_reset();
    smoke_frames(60);
}

TEST(panel_touched_runs)
{
    smoke_boot();
    panel_touched(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(panel_jump_ready_or_idle_runs)
{
    smoke_boot();
    panel_jump_ready_or_idle(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(panel_jump_runs)
{
    fault_zeros = 1;
    smoke_boot();
    panel_jump(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(panel_fly_runs)
{
    smoke_boot();
    panel_fly(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(panel_get_left_runs)
{
    smoke_boot();
    panel_get_left();
    smoke_frames(60);
}

TEST(panel_start_runs)
{
    smoke_run(panel_start, 60);
}
