/* modules/al_race/tune.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/tune.c"

#include "src/smoke/smoke.h"

TEST(tune_reset_runs)
{
    smoke_boot();
    tune_reset();
    smoke_frames(60);
}

TEST(tune_add_runs)
{
    smoke_boot();
    tune_add((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(tune_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    tune_step();
    smoke_frames(60);
}
