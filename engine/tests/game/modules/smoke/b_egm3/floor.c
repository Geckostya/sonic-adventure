/* modules/b_egm3/floor.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm3/floor.c"

#include "src/smoke/smoke.h"

TEST(floor_panel_step_runs)
{
    fault_zeros = 1;
    smoke_run(floor_panel_step, 60);
}

TEST(floor_standing_at_runs)
{
    smoke_boot();
    floor_standing_at(1.0F, 1.0F);
    smoke_frames(60);
}

TEST(floor_row_middle_runs)
{
    smoke_boot();
    floor_row_middle(1.0F);
    smoke_frames(60);
}

TEST(floor_panel_rise_runs)
{
    smoke_boot();
    floor_panel_rise(1.0F, 1.0F);
    smoke_frames(60);
}

TEST(floor_panel_break_runs)
{
    smoke_boot();
    floor_panel_break(1.0F, 1.0F);
    smoke_frames(60);
}
