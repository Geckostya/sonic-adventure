/* modules/b_robo/tuning.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/tuning.c"

#include "src/smoke/smoke.h"

TEST(erobo_tuning_clear_runs)
{
    smoke_boot();
    erobo_tuning_clear();
    smoke_frames(60);
}

TEST(erobo_tuning_add_runs)
{
    smoke_boot();
    erobo_tuning_add((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(erobo_tuning_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_tuning_step();
    smoke_frames(60);
}
