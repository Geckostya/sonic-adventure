/* modules/stg09/sonic_statue.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/sonic_statue.c"

#include "src/smoke/smoke.h"

TEST(sonic_statue_set_level_runs)
{
    smoke_boot();
    sonic_statue_set_level(0);
    smoke_frames(60);
}

TEST(sonic_statue_step_runs)
{
    smoke_run(sonic_statue_step, 60);
}
