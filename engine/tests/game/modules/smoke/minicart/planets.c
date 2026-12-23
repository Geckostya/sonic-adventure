/* modules/minicart/planets.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/planets.c"

#include "src/smoke/smoke.h"

TEST(planet_1_step_runs)
{
    smoke_run(planet_1_step, 60);
}

TEST(planet_2_step_runs)
{
    smoke_run(planet_2_step, 60);
}

TEST(planet_3_step_runs)
{
    smoke_run(planet_3_step, 60);
}

TEST(meteorite_1_step_runs)
{
    smoke_run(meteorite_1_step, 60);
}

TEST(meteorite_2_step_runs)
{
    smoke_run(meteorite_2_step, 60);
}

TEST(meteorite_3_step_runs)
{
    smoke_run(meteorite_3_step, 60);
}
