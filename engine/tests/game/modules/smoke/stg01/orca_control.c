/* modules/stg01/orca_control.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/orca_control.c"

#include "src/smoke/smoke.h"

TEST(orca_control_start_runs)
{
    smoke_boot();
    orca_control_start();
    smoke_frames(60);
}

TEST(orca_control_end_runs)
{
    smoke_boot();
    orca_control_end();
    smoke_frames(60);
}

TEST(orca_summon_held_runs)
{
    smoke_boot();
    orca_summon_held();
    smoke_frames(60);
}

TEST(orca_summon_runs)
{
    smoke_boot();
    orca_summon(1.0F, 1.0F, 1.0F, 0);
    smoke_frames(60);
}

TEST(orca_send_away_runs)
{
    smoke_boot();
    orca_send_away();
    smoke_frames(60);
}

TEST(orca_clear_task_runs)
{
    smoke_run(orca_clear_task, 60);
}

TEST(path_orca_summon_runs)
{
    smoke_boot();
    path_orca_summon();
    smoke_frames(60);
}

TEST(path_orca_clear_task_runs)
{
    smoke_run(path_orca_clear_task, 60);
}

TEST(beach_sea_ripple_runs)
{
    smoke_boot();
    beach_sea_ripple(1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(beach_sea_height_runs)
{
    smoke_boot();
    beach_sea_height(1.0F, 1.0F);
    smoke_frames(60);
}
