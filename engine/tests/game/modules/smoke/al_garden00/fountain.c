/* modules/al_garden00/fountain.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_garden00/fountain.c"

#include "src/smoke/smoke.h"

TEST(fountain_init_runs)
{
    smoke_run(fountain_init, 60);
}

TEST(fun_0cb80744_runs)
{
    smoke_run(fun_0cb80744, 60);
}

TEST(fountain_step_runs)
{
    fault_zeros = 1;
    smoke_run(fountain_step, 60);
}
