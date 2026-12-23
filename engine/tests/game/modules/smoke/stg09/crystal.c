/* modules/stg09/crystal.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/crystal.c"

#include "src/smoke/smoke.h"

TEST(casino_crystal_step_runs)
{
    smoke_run(casino_crystal_step, 60);
}
