/* modules/stg01/scenery.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/scenery.c"

#include "src/smoke/smoke.h"

TEST(beach_float_step_runs)
{
    smoke_run(beach_float_step, 60);
}

TEST(bungalow_step_runs)
{
    smoke_run(bungalow_step, 60);
}

TEST(beach_rock_step_runs)
{
    smoke_run(beach_rock_step, 60);
}

TEST(rock_pole_step_runs)
{
    smoke_run(rock_pole_step, 60);
}

TEST(stone_pillar_step_runs)
{
    smoke_run(stone_pillar_step, 60);
}

TEST(komomo_step_runs)
{
    smoke_run(komomo_step, 60);
}

TEST(beach_rock_2_step_runs)
{
    smoke_run(beach_rock_2_step, 60);
}

TEST(beach_splash_step_runs)
{
    smoke_run(beach_splash_step, 60);
}
