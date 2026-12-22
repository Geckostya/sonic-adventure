/* modules/b_chaos7/chaos7.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/chaos7.c"

#include "src/smoke/smoke.h"

TEST(chaos7_music_stop_runs)
{
    smoke_boot();
    chaos7_music_stop();
    smoke_frames(60);
}

TEST(chaos7_restart_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_restart();
    smoke_frames(60);
}

TEST(chaos7_part_2_start_runs)
{
    smoke_boot();
    chaos7_part_2_start();
    smoke_frames(60);
}

TEST(chaos7_part_2_end_runs)
{
    smoke_boot();
    chaos7_part_2_end();
    smoke_frames(60);
}

TEST(chaos7_step_runs)
{
    smoke_run(chaos7_step, 60);
}

TEST(chaos7_sky_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_sky_step, 60);
}
