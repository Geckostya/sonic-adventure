/* modules/stg04/bell.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/bell.c"

#include "src/smoke/smoke.h"

TEST(bell_step_runs)
{
    smoke_run(bell_step, 60);
}
