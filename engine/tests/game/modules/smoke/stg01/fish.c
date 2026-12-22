/* modules/stg01/fish.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/fish.c"

#include "src/smoke/smoke.h"

TEST(fish_bass_step_runs)
{
    fault_zeros = 1;
    smoke_run(fish_bass_step, 60);
}

TEST(fish_generator_step_runs)
{
    fault_zeros = 1;
    smoke_run(fish_generator_step, 60);
}
