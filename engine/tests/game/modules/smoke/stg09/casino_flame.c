/* modules/stg09/casino_flame.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/casino_flame.c"

#include "src/smoke/smoke.h"

TEST(casino_flame_step_runs)
{
    smoke_run(casino_flame_step, 60);
}
