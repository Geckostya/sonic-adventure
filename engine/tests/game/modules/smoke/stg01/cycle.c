/* modules/stg01/cycle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/cycle.c"

#include "src/smoke/smoke.h"

TEST(beach_act0_sand_step_runs)
{
    smoke_run(beach_act0_sand_step, 60);
}

TEST(beach_act0_wave_step_runs)
{
    smoke_run(beach_act0_wave_step, 60);
}

TEST(beach_act1_wave_step_runs)
{
    smoke_run(beach_act1_wave_step, 60);
}

TEST(beach_act1_sand_step_runs)
{
    smoke_run(beach_act1_sand_step, 60);
}

TEST(beach_act1_water_step_runs)
{
    smoke_run(beach_act1_water_step, 60);
}

TEST(beach_act2_wave_step_runs)
{
    smoke_run(beach_act2_wave_step, 60);
}

TEST(beach_act2_sand_step_runs)
{
    smoke_run(beach_act2_sand_step, 60);
}

TEST(beach_act2_water_step_runs)
{
    smoke_run(beach_act2_water_step, 60);
}
